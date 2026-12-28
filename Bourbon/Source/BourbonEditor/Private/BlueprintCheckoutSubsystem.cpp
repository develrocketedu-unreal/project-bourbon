#include "BlueprintCheckoutSubsystem.h"

#include "Editor.h"
#include "Engine/Blueprint.h"
#include "ISourceControlModule.h"
#include "ISourceControlProvider.h"
#include "ISourceControlState.h"
#include "Misc/MessageDialog.h"
#include "Misc/PackageName.h"
#include "SourceControlOperations.h"
#include "SourceControlProviders.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "TimerManager.h"
#include "UnsavedAssetsTrackerModule.h"

#define LOCTEXT_NAMESPACE "BourbonBlueprintCheckout"

namespace
{
	bool IsUsingPerforce()
	{
		ISourceControlModule& SourceControl = ISourceControlModule::Get();

		return SourceControl.IsEnabled() && SourceControl.GetProvider().GetName() == SourceControlProviders::GetPerforceProviderName();
	}

	FSourceControlStatePtr RefreshState(ISourceControlProvider& Provider, const FString& Filename)
	{
		if (Provider.Execute(ISourceControlOperation::Create<FUpdateStatus>(), Filename) != ECommandResult::Succeeded)
		{
			return nullptr;
		}

		return Provider.GetState(Filename, EStateCacheUsage::Use);
	}

	bool CanSkipPrompt(const FSourceControlStatePtr& State)
	{
		return State && (State->IsCheckedOut() || State->IsAdded() || !State->IsSourceControlled());
	}

	FText GetCheckoutWarning(const FSourceControlStatePtr& State, const FText& AssetName)
	{
		if (!State || State->IsUnknown())
		{
			return FText::Format(LOCTEXT("Unknown", "{0}의 체크아웃 상태를 확인할 수 없습니다. Perforce 연결을 확인하세요."), AssetName);
		}

		FString Owner;

		if (State->IsCheckedOutOther(&Owner))
		{
			return FText::Format(LOCTEXT("Locked", "{0}\n이미 체크아웃한 작업자가 있습니다. ({1})"), AssetName, FText::FromString(Owner));
		}

		if (!State->IsCurrent())
		{
			return FText::Format(LOCTEXT("OutOfDate", "{0}의 최신 버전을 받은 후 수정하세요."), AssetName);
		}

		return FText::Format(LOCTEXT("CheckoutFailed", "{0}\n체크아웃하지 못했습니다. Perforce 상태를 확인하세요."), AssetName);
	}

	bool ShouldKeepEditorOpen(const FString& Filename, const FText& AssetName)
	{
		ISourceControlProvider& Provider = ISourceControlModule::Get().GetProvider();
		FSourceControlStatePtr State = RefreshState(Provider, Filename);

		if (CanSkipPrompt(State))
		{
			return true;
		}

		if (State && State->CanCheckout() && !State->IsCheckedOutOther())
		{
			const EAppReturnType::Type Choice = FMessageDialog::Open(EAppMsgType::YesNoCancel, EAppReturnType::No,FText::Format(LOCTEXT("CheckoutPrompt", "{0}\n이 블루프린트를 체크아웃하시겠습니까?\n\n‘아니요’를 선택하면 수정할 때 자동으로 체크아웃을 시도합니다."), AssetName),
				LOCTEXT("CheckoutTitle", "블루프린트 체크아웃"));

			if (Choice != EAppReturnType::Yes)
			{
				return Choice == EAppReturnType::No;
			}

			if (Provider.Execute(ISourceControlOperation::Create<FCheckOut>(), Filename) == ECommandResult::Succeeded)
			{
				return true;
			}

			// Another workspace may have checked out the asset while the prompt was open.
			State = RefreshState(Provider, Filename);
		}

		return FMessageDialog::Open(EAppMsgCategory::Warning, EAppMsgType::OkCancel, FText::Format(LOCTEXT("Continue", "{0}\n\n수정 내용을 저장하지 못할 수 있습니다. 계속 열어 두시겠습니까?"), GetCheckoutWarning(State, AssetName)), LOCTEXT("WarningTitle", "블루프린트 체크아웃 경고")) == EAppReturnType::Ok;
	}
}

void UBlueprintCheckoutSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (IsRunningCommandlet())
	{
		return;
	}

	AssetEditors = Collection.InitializeDependency<UAssetEditorSubsystem>();
	AssetEditors->OnAssetOpenedInEditor().AddUObject(this, &UBlueprintCheckoutSubsystem::OnAssetOpened);

	FUnsavedAssetsTrackerModule::Get().PostUnsavedAssetAutoCheckoutFailure.AddUObject(this, &UBlueprintCheckoutSubsystem::OnAutoCheckoutFailed);
}

void UBlueprintCheckoutSubsystem::Deinitialize()
{
	if (AssetEditors.IsValid())
	{
		AssetEditors->OnAssetOpenedInEditor().RemoveAll(this);
		AssetEditors.Reset();
	}

	if (FUnsavedAssetsTrackerModule* Tracker = FModuleManager::GetModulePtr<FUnsavedAssetsTrackerModule>("UnsavedAssetsTracker"))
	{
		Tracker->PostUnsavedAssetAutoCheckoutFailure.RemoveAll(this);
	}

	Super::Deinitialize();
}

// ReSharper disable once CppMemberFunctionMayBeConst
void UBlueprintCheckoutSubsystem::OnAssetOpened(UObject* Asset, IAssetEditorInstance* Editor)
{
	if (!IsValid(Asset) || !Asset->IsA<UBlueprint>() || !Asset->IsAsset() || !Editor->IsPrimaryEditor() || !IsUsingPerforce())
	{
		return;
	}

	const FString PackageName = Asset->GetPackage()->GetName();
	FString Filename;

	if (!PackageName.StartsWith(TEXT("/Game/")) || !FPackageName::DoesPackageExist(PackageName, &Filename))
	{
		return;
	}

	// Closing the editor during its own initialization would invalidate the opening call stack.
	GEditor->GetTimerManager()->SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, WeakAsset = TWeakObjectPtr<UObject>(Asset), Editor, Filename]()
	{
		if (!WeakAsset.IsValid() || !AssetEditors.IsValid() || !IsUsingPerforce() || AssetEditors->FindEditorForAsset(WeakAsset.Get(), false) != Editor)
		{
			return;
		}

		if (!ShouldKeepEditorOpen(Filename, FText::FromName(WeakAsset->GetFName())) &&
			WeakAsset.IsValid() && AssetEditors.IsValid() && AssetEditors->FindEditorForAsset(WeakAsset.Get(), false) == Editor)
		{
			Editor->CloseWindow(EAssetEditorCloseReason::AssetEditorHostClosed);
		}
	}));
}

// ReSharper disable once CppMemberFunctionMayBeConst
void UBlueprintCheckoutSubsystem::OnAutoCheckoutFailed(const FString& Filename, const FSourceControlOperationRef&)
{
	FString PackageName;

	if (!IsUsingPerforce() || !FPackageName::TryConvertFilenameToLongPackageName(Filename, PackageName) || !PackageName.StartsWith(TEXT("/Game/")))
	{
		return;
	}

	const FString ObjectPath = PackageName + TEXT(".") + FPackageName::GetLongPackageAssetName(PackageName);
	TWeakObjectPtr<UBlueprint> Blueprint = FindObject<UBlueprint>(nullptr, *ObjectPath);

	if (!Blueprint.IsValid())
	{
		return;
	}

	// Leave the provider's completion callback before requesting fresh Perforce state.
	GEditor->GetTimerManager()->SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [Blueprint, Filename]()
	{
		if (!Blueprint.IsValid() || !Blueprint->GetPackage()->IsDirty() || !IsUsingPerforce())
		{
			return;
		}

		const FSourceControlStatePtr State = RefreshState(ISourceControlModule::Get().GetProvider(), Filename);

		if (CanSkipPrompt(State))
		{
			return;
		}

		FMessageDialog::Open(EAppMsgCategory::Warning, EAppMsgType::Ok,
			FText::Format(LOCTEXT("AutoFailed", "{0}\n\n수정 내용을 저장하지 못할 수 있습니다. 추가 수정을 중단하세요."), GetCheckoutWarning(State, FText::FromName(Blueprint->GetFName()))),
			LOCTEXT("AutoFailedTitle", "자동 체크아웃 실패"));
	}));
}

#undef LOCTEXT_NAMESPACE

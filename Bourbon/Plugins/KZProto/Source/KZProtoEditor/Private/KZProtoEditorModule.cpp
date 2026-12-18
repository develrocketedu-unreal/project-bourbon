#include "KZProtoEditorModule.h"

#include "Logging/LogMacros.h"
#include "KZProtoPanel.h"
#include "KZProtoTable.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "GameDelegates.h"
#include "ToolMenus.h"
#include "Editor.h"
#include "Dialog/SMessageDialog.h"
#include "Interfaces/IMainFrameModule.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/MessageDialog.h"
#include "Misc/Paths.h"
#include "Framework/Docking/TabManager.h"
#include "Widgets/Docking/SDockTab.h"

DEFINE_LOG_CATEGORY_STATIC(LogKZProtoEditor, Log, All);
static const FName KZProtoTabName(TEXT("KZProtoEditor"));

namespace
{
void AddProtoTablesToCook(TConstArrayView<const ITargetPlatform*>, TArray<FName>& PackagesToCook, TArray<FName>&)
{
	const FString ProtoPath = TEXT("/Game/Proto");
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	Registry.ScanPathsSynchronous({ ProtoPath });

	FARFilter Filter;
	Filter.PackagePaths.Add(FName(*ProtoPath));
	Filter.ClassPaths.Add(UKZProtoTable::StaticClass()->GetClassPathName());
	Filter.bRecursivePaths = true;
	Filter.bIncludeOnlyOnDiskAssets = true;

	TArray<FAssetData> Tables;
	Registry.GetAssets(Filter, Tables);
	for (const FAssetData& Table : Tables)
	{
		PackagesToCook.AddUnique(Table.PackageName);
	}
	UE_LOG(LogKZProtoEditor, Display, TEXT("Registered %d KZProto table(s) for cooking."), Tables.Num());
}

void ShowResult(const FString& Title, const FString& Message, bool bSuccess)
{
	if (bSuccess)
	{
		UE_LOG(LogKZProtoEditor, Display, TEXT("%s - %s"), *Title, *Message);
	}
	else
	{
		UE_LOG(LogKZProtoEditor, Error, TEXT("%s - %s"), *Title, *Message);
	}

	if (!FApp::IsUnattended())
	{
		FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Message), FText::FromString(Title));
	}
}

void BuildAndRestart()
{
#if PLATFORM_WINDOWS
	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("KZProto"));
	const FString Script = Plugin ? FPaths::ConvertRelativePathToFull(Plugin->GetBaseDir() / TEXT("Scripts/BuildAndRestart.ps1")) : FString();
	const FString Shell = FPlatformMisc::GetEnvironmentVariable(TEXT("SystemRoot")) / TEXT("System32/WindowsPowerShell/v1.0/powershell.exe");
	const FString Builder = FPaths::ConvertRelativePathToFull(FPaths::EngineDir() / TEXT("Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.exe"));
	const FString Project = FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath());
	const FString Editor = FPlatformProcess::ExecutablePath();

	for (const FString& Path : {Script, Shell, Builder, Project, Editor})
	{
		if (!FPaths::FileExists(Path))
		{
			ShowResult(TEXT("Import Proto"), FString::Printf(TEXT("A required build file is missing.\n%s"), *Path), false);
			return;
		}
	}

	const FString Token = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const FString Args = FString::Printf(TEXT("-NoProfile -NonInteractive -ExecutionPolicy RemoteSigned -File \"%s\" -EditorId %u -Builder \"%s\" -Project \"%s\" -Editor \"%s\" -Configuration %s -Token %s"), *Script, FPlatformProcess::GetCurrentProcessId(), *Builder, *Project, *Editor, LexToString(FApp::GetBuildConfiguration()), *Token);

	// Do not close the editor if local policy or an invalid argument prevents the helper from starting.
	int32 Status = -1;
	FString Output;
	FString Error;

	if (!FPlatformProcess::ExecProcess(*Shell, *FString::Printf(TEXT("%s -CheckOnly"), *Args), &Status, &Output, &Error) || Status != 0)
	{
		ShowResult(TEXT("Import Proto"), FString::Printf(TEXT("The build helper could not start. The editor will stay open.\n%s"), *Error.Left(512)), false);

		return;
	}

	// MainFrame broadcasts synchronously only after the normal save/cancel prompts succeed.
	const FDelegateHandle Handle = FEditorDelegates::OnShutdownPostPackagesSaved.AddLambda([Shell, Args, Token]()
	{
		GConfig->SetString(TEXT("KZProto"), TEXT("PendingImport"), *Token, GEditorPerProjectIni);
		GConfig->Flush(false, GEditorPerProjectIni);
		FProcHandle Worker = FPlatformProcess::CreateProc(*Shell, *Args, true, true, true, nullptr, 0, nullptr, nullptr);

		if (!Worker.IsValid())
		{
			GConfig->RemoveKey(TEXT("KZProto"), TEXT("PendingImport"), GEditorPerProjectIni);
			ShowResult(TEXT("Import Proto"), TEXT("Could not start the build helper. Build the Editor target manually, then run Import Proto again."), false);
			return;
		}

		FPlatformProcess::CloseProc(Worker);
	});

	FModuleManager::LoadModuleChecked<IMainFrameModule>(TEXT("MainFrame")).RequestCloseEditor();
	FEditorDelegates::OnShutdownPostPackagesSaved.Remove(Handle);

#else

	ShowResult(TEXT("Import Proto"), TEXT("Automatic builds are available only on Windows. Build the project manually, then run Import Proto again."), false);

#endif
}

void ExecuteProto(KZ::EAction Action)
{
	const FString Title = Action == KZ::EAction::Validate ? TEXT("Validate Proto") : TEXT("Import Proto");
	FString Message;
	const KZ::EResult Result = KZ::Run(KZ::FSettings::Load(), Action, Message);

	if (Result != KZ::EResult::BuildRequired)
	{
		ShowResult(Title, Message, Result == KZ::EResult::Complete);

		return;
	}

	using FButton = SMessageDialog::FButton;
	const TSharedRef<SMessageDialog> Dialog = SNew(SMessageDialog).Title(FText::FromString(Title)).Message(FText::FromString(Message)).UseRichText(false).Buttons({FButton(FText::FromString(TEXT("Build and Restart"))).SetPrimary(true), FButton(FText::FromString(TEXT("Later"))).SetButtonRole(SCustomDialog::EButtonRole::Cancel).SetFocus()});

	if (Dialog->ShowModal() == 0)
	{
		BuildAndRestart();
	}
}

void ResumeProto(double)
{
	FString Request;
	FString Pending;

	if (!FParse::Value(FCommandLine::Get(), TEXT("KZProtoImport="), Request) || Request.IsEmpty() || !GConfig->GetString(TEXT("KZProto"), TEXT("PendingImport"), Pending, GEditorPerProjectIni) || Request != Pending)
	{
		return;
	}

	// Consume before touching assets. A crash or another launch cannot replay this import.
	GConfig->RemoveKey(TEXT("KZProto"), TEXT("PendingImport"), GEditorPerProjectIni);
	GConfig->Flush(false, GEditorPerProjectIni);

	ExecuteProto(KZ::EAction::Resume);
}
}

void FKZProtoEditorModule::StartupModule()
{
	UE_LOG(LogKZProtoEditor, Log, TEXT("KZProtoEditor module started."));
	// Cooking also runs in commandlets, where the editor UI is skipped.
	ModifyCookHandle = FGameDelegates::Get().GetModifyCookDelegate().AddStatic(&AddProtoTablesToCook);

	if (IsRunningCommandlet())
	{
		return;
	}

	InitializedHandle = FEditorDelegates::OnEditorInitialized.AddStatic(&ResumeProto);

	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(KZProtoTabName, FOnSpawnTab::CreateLambda([](const FSpawnTabArgs&)
	{
		return SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SKZProtoPanel)];
	})).SetDisplayName(FText::FromString(TEXT("Open Proto Settings"))).SetMenuType(ETabSpawnerMenuType::Hidden);

	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FKZProtoEditorModule::RegisterMenus));
}

void FKZProtoEditorModule::RegisterMenus()
{
	FToolMenuOwnerScoped Owner(this);
	UToolMenu* MenuBar = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu");
	UToolMenu* ProtoMenu = MenuBar->AddSubMenu(this, NAME_None, "KZProto", FText::FromString(TEXT("KZProto")));
	FToolMenuSection& Section = ProtoMenu->FindOrAddSection(NAME_None);

	Section.AddMenuEntry("OpenProtoSettings", FText::FromString(TEXT("Open Proto Settings")), FText::FromString(TEXT("Choose the Excel folder, branch, and workbooks to import.")), FSlateIcon(), FUIAction(FExecuteAction::CreateLambda([]()
	{
		FGlobalTabmanager::Get()->TryInvokeTab(KZProtoTabName);
	})));

	Section.AddMenuEntry("ValidateProto", FText::FromString(TEXT("Validate Proto")), FText::FromString(TEXT("Validate the selected Excel workbooks.")), FSlateIcon(), FUIAction(FExecuteAction::CreateStatic(&ExecuteProto, KZ::EAction::Validate)));
	Section.AddMenuEntry("ImportProto", FText::FromString(TEXT("Import Proto")), FText::FromString(TEXT("Generate C++ code and update the table assets in /Game/Proto.")), FSlateIcon(), FUIAction(FExecuteAction::CreateStatic(&ExecuteProto, KZ::EAction::Import)));
}

void FKZProtoEditorModule::ShutdownModule()
{
	FGameDelegates::Get().GetModifyCookDelegate().Remove(ModifyCookHandle);

	if (!IsRunningCommandlet())
	{
		FEditorDelegates::OnEditorInitialized.Remove(InitializedHandle);
		UToolMenus::UnRegisterStartupCallback(this);
		UToolMenus::UnregisterOwner(this);
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(KZProtoTabName);
	}
}

IMPLEMENT_MODULE(FKZProtoEditorModule, KZProtoEditor)

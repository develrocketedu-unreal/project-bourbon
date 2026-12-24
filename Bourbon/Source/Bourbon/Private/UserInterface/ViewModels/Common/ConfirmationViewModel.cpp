#include "UserInterface/ViewModels/Common/ConfirmationViewModel.h"

#include "BBProtoSubsystem.h"
#include "Utilities/GameInstanceUtility.h"
#include "Utilities/KzLog.h"

bool UConfirmationViewModel::TryInitialize(FConfirmationResult::FDelegate ResultHandler, const EConfirmationType ConfirmationType)
{
	const FConfirmationProto* ConfirmationPrt = GetConfirmationProto(ConfirmationType);

	if (!ConfirmationPrt)
	{
		KzLog::LogError(TEXT("Missing or invalid confirmation row '%s'."), *UEnum::GetValueAsString(ConfirmationType));

		return false;
	}

	OnResultEvent.Clear();

	if (ResultHandler.IsBound())
	{
		OnResultEvent.Add(MoveTemp(ResultHandler));
	}

	UE_MVVM_SET_PROPERTY_VALUE(Message, ConfirmationPrt->GetQuestionText());
	UE_MVVM_SET_PROPERTY_VALUE(ConfirmLabel, ConfirmationPrt->GetConfirmText());
	UE_MVVM_SET_PROPERTY_VALUE(CancelLabel, ConfirmationPrt->GetCancelText());
	UE_MVVM_SET_PROPERTY_VALUE(CancelVisibility, CancelLabel.IsEmptyOrWhitespace() ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);

	return true;
}

void UConfirmationViewModel::Deinitialize(const UObject* Listener)
{
	OnResultEvent.RemoveAll(Listener);
}

void UConfirmationViewModel::SetResult(const bool Confirmed) const
{
	OnResultEvent.Broadcast(Confirmed);
}

const FConfirmationProto* UConfirmationViewModel::GetConfirmationProto(const EConfirmationType ConfirmationType) const
{
	const UBBProtoSubsystem* ProtoSubsystem = GameInstanceUtility::GetSubsystem<UBBProtoSubsystem>(GetWorld());

	if (ProtoSubsystem)
	{
		for (const FConfirmationProto* ConfirmationPrt : ProtoSubsystem->GetAll<FConfirmationProto>())
		{
			if (ConfirmationPrt->GetConfirmationType() == ConfirmationType)
			{
				return ConfirmationPrt;
			}
		}
	}

	return nullptr;
}

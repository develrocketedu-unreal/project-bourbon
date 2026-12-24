#pragma once

#include "CoreMinimal.h"
#include "Components/SlateWrapperTypes.h"
#include "Bourbon/Generated/Proto/ConfirmationProto.h"
#include "Bourbon/Generated/Proto/BBProtoEnums.h"
#include "UserInterface/ViewModels/Base/ViewModelBase.h"
#include "ConfirmationViewModel.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FConfirmationResult, bool);

UCLASS()
class BOURBON_API UConfirmationViewModel : public UViewModelBase
{
	GENERATED_BODY()

public:
	bool TryInitialize(FConfirmationResult::FDelegate ResultHandler, const EConfirmationType ConfirmationType);
	void Deinitialize(const UObject* Listener);

	const FText& GetMessage() const { return Message; }
	const FText& GetConfirmLabel() const { return ConfirmLabel; }
	const FText& GetCancelLabel() const { return CancelLabel; }

	void SetResult(const bool Confirmed) const;

private:
	const FConfirmationProto* GetConfirmationProto(const EConfirmationType ConfirmationType) const;

	UPROPERTY(BlueprintReadOnly, FieldNotify, meta=(AllowPrivateAccess="true"))
	FText Message;
	UPROPERTY(BlueprintReadOnly, FieldNotify, meta=(AllowPrivateAccess="true"))
	FText ConfirmLabel;
	UPROPERTY(BlueprintReadOnly, FieldNotify, meta=(AllowPrivateAccess="true"))
	FText CancelLabel;
	UPROPERTY(BlueprintReadOnly, FieldNotify, meta=(AllowPrivateAccess="true"))
	ESlateVisibility CancelVisibility = ESlateVisibility::Collapsed;

	FConfirmationResult OnResultEvent;
};

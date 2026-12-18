#pragma once

#include "AssetDefinitionDefault.h"
#include "KZProtoTableAssetDefinition.generated.h"

UCLASS()
class UKZProtoTableAssetDefinition final : public UAssetDefinitionDefault
{
	GENERATED_BODY()

public:
	virtual FText GetAssetDisplayName() const override { return NSLOCTEXT("KZProto", "TableAsset", "KZProto Table"); }
	virtual FLinearColor GetAssetColor() const override { return FLinearColor(FColor(47, 168, 172)); }
	virtual TSoftClassPtr<UObject> GetAssetClass() const override;
	virtual FAssetOpenSupport GetAssetOpenSupport(const FAssetOpenSupportArgs& Args) const override { return FAssetOpenSupport(Args.OpenMethod, true); }
	virtual EAssetCommandResult OpenAssets(const FAssetOpenArgs& Args) const override;
};

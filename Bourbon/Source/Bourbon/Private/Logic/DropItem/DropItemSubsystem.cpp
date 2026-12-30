#include "Logic/DropItem/DropItemSubsystem.h"

#include "Character/Hero/HeroCharacter.h"
#include "Combat/Attributes/HeroAttributeSet.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Data/DataAssets/Config/DropItemConfigDataAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Utilities/GameInstanceUtility.h"
#include "Utilities/KzLog.h"

bool UDropItemSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UDropItemSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UDropItemSubsystem, STATGROUP_Tickables);
}

void UDropItemSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	const UDropItemConfigDataAsset* DropItemConfig = GameInstanceUtility::GetDropItemConfigDataAsset(&InWorld);

	if (!DropItemConfig)
	{
		return;
	}

	const TSubclassOf<UInstancedStaticMeshComponent> ComponentClass = DropItemConfig->GetDropItemComponentClass();

	if (!ComponentClass)
	{
		KzLog::LogError(TEXT("DropItemComponentClass is not assigned on %s."), *DropItemConfig->GetName());

		return;
	}

	CheckInterval = DropItemConfig->GetCheckInterval();
	AttractionSpeed = DropItemConfig->GetAttractionSpeed();
	AttractionAcceleration = DropItemConfig->GetAttractionAcceleration();

	for (const auto& [ItemType, StaticMesh] : DropItemConfig->GetStaticMeshMap())
	{
		if (!StaticMesh)
		{
			KzLog::LogError(TEXT("Missing mesh for %s on %s."), *UEnum::GetValueAsString(ItemType), *DropItemConfig->GetName());

			continue;
		}

		UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(this, ComponentClass, NAME_None, RF_Transient);

		Component->SetStaticMesh(StaticMesh);
		Component->SetRemoveSwap();
		Component->RegisterComponentWithWorld(&InWorld);

		DropItemComponentMap.Add(ItemType, Component);
	}
}

void UDropItemSubsystem::Deinitialize()
{
	GetWorld()->GetTimerManager().ClearTimer(PickupCheckTimerEvent);

	WaitingPickupArray.Reset();
	AttractingPickupArray.Reset();

	for (const auto& [ItemType, Component] : DropItemComponentMap)
	{
		Component->DestroyComponent();
	}

	DropItemComponentMap.Reset();

	Super::Deinitialize();
}

void UDropItemSubsystem::DropItem(const FVector& Location, const EDropItemType ItemType, const int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}

	UInstancedStaticMeshComponent* Component = DropItemComponentMap.FindRef(ItemType);

	if (!Component)
	{
		KzLog::LogError(TEXT("Cannot drop %s. Check StaticMeshMap on the drop item config."), *UEnum::GetValueAsString(ItemType));

		return;
	}

	const FPrimitiveInstanceId InstanceId = Component->AddInstanceById(FTransform(Location), true);

	if (!InstanceId.IsValid())
	{
		KzLog::LogError(TEXT("Cannot drop %s at %s."), *UEnum::GetValueAsString(ItemType), *Location.ToString());

		return;
	}

	WaitingPickupArray.Add({ .ItemType = ItemType, .Component = Component, .InstanceId = InstanceId, .Location = Location, .Amount = Amount, .Speed = AttractionSpeed });

	if (WaitingPickupArray.Num() == 1)
	{
		GetWorld()->GetTimerManager().SetTimer(PickupCheckTimerEvent, this, &UDropItemSubsystem::CheckPickupRange, CheckInterval, true);
	}
}

void UDropItemSubsystem::CheckPickupRange()
{
	const AHeroCharacter* HeroCharacter = GameInstanceUtility::GetHeroCharacter(GetWorld());

	if (!HeroCharacter)
	{
		return;
	}

	const UHeroAttributeSet* AttributeSet = HeroCharacter->GetHeroAttributeSet();

	if (!AttributeSet)
	{
		KzLog::LogError(TEXT("Cannot check pickup range. HeroAttributeSet is missing on %s."), *HeroCharacter->GetName());

		return;
	}

	const FVector HeroLocation = HeroCharacter->GetActorLocation();
	const float RangeSquared = FMath::Square(AttributeSet->GetExperiencePickupRange());

	for (int32 Index = WaitingPickupArray.Num() - 1; Index >= 0; --Index)
	{
		const FDropItem& Pickup = WaitingPickupArray[Index];

		if (FVector::DistSquared2D(Pickup.Location, HeroLocation) <= RangeSquared)
		{
			AttractingPickupArray.Add(Pickup);
			WaitingPickupArray.RemoveAtSwap(Index, EAllowShrinking::No);
		}
	}

	if (WaitingPickupArray.IsEmpty())
	{
		GetWorld()->GetTimerManager().ClearTimer(PickupCheckTimerEvent);
	}
}

void UDropItemSubsystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	AHeroCharacter* HeroCharacter = GameInstanceUtility::GetHeroCharacter(GetWorld());

	if (!HeroCharacter)
	{
		return;
	}

	const FVector HeroLocation = HeroCharacter->GetActorLocation();
	int32 CollectedExperience = 0;
	TArray<UInstancedStaticMeshComponent*, TInlineAllocator<4>> UpdatedComponentArray;

	for (int32 Index = AttractingPickupArray.Num() - 1; Index >= 0; --Index)
	{
		auto& [ItemType, Component, InstanceId, Location, Amount, Speed] = AttractingPickupArray[Index];

		Speed += AttractionAcceleration * DeltaTime;
		Location = FMath::VInterpConstantTo(Location, HeroLocation, DeltaTime, Speed);

		if (Location.Equals(HeroLocation))
		{
			if (ItemType == EDropItemType::Experience)
			{
				CollectedExperience += Amount;
			}
			else
			{
				KzLog::NotSupportedLog(ItemType);
			}

			Component->RemoveInstanceById(InstanceId);
			AttractingPickupArray.RemoveAtSwap(Index, EAllowShrinking::No);

			continue;
		}

		Component->UpdateInstanceTransformById(InstanceId, FTransform(Location), true);
		UpdatedComponentArray.AddUnique(Component);
	}

	for (UInstancedStaticMeshComponent* Component : UpdatedComponentArray)
	{
		Component->MarkRenderStateDirty();
	}

	if (CollectedExperience > 0)
	{
		HeroCharacter->AddExperience(CollectedExperience);
	}
}

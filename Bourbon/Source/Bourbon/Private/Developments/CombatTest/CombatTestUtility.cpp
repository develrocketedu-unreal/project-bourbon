#include "Developments/CombatTest/CombatTestUtility.h"

#include "AbilitySystemComponent.h"
#include "Character/Hero/HeroCharacter.h"
#include "Combat/Attributes/HeroAttributeSet.h"
#include "Combat/CombatHitResult.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace CombatTestUtility
{
	void ConfigureShape(UStaticMeshComponent* Mesh, USceneComponent* Parent, UStaticMesh* Shape, FVector Location, FVector Scale)
	{
		static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		Mesh->SetupAttachment(Parent);
		Mesh->SetStaticMesh(Shape);
		Mesh->SetMaterial(0, Material.Object);
		Mesh->SetRelativeLocation(Location);
		Mesh->SetRelativeScale3D(Scale);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetGenerateOverlapEvents(false);
	}

	void ShowHitResult(const AHeroCharacter& HeroCharacter, const FCombatHitResult& Result, const TCHAR* Source)
	{
		const TCHAR* Label;
		FColor Color;
		switch (Result.GetHitType())
		{
		case ECombatHitType::Hit:          Label = TEXT("HIT");           Color = FColor::Red;    break;
		case ECombatHitType::Dodge:        Label = TEXT("DODGE");         Color = FColor::White;  break;
		case ECombatHitType::PerfectDodge: Label = TEXT("PERFECT DODGE"); Color = FColor::Yellow; break;
		case ECombatHitType::Parry:        Label = TEXT("PARRY");         Color = FColor::Cyan;   break;
		default: return;
		}

		const float Charge = HeroCharacter.GetAbilitySystemComponent()->GetNumericAttribute(UHeroAttributeSet::GetUltimateChargeAttribute());
		const FString Message = FString::Printf(TEXT("%s   |   Damage %.1f   |   Ultimate %.1f"), Label, Result.GetFinalDamage(), Charge);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(static_cast<uint64>(HeroCharacter.GetUniqueID()), 2.0f, Color, Message);
		}
		UE_LOG(LogTemp, Display, TEXT("%s: %s"), Source, *Message);
	}
}

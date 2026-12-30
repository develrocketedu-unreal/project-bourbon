#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MassActorPoolableInterface.h"
#include "Mass/EntityHandle.h"
#include "BBMassMonsterBody.generated.h"

class UCapsuleComponent;
class USkeletalMeshComponent;

UCLASS(Blueprintable)
class BOURBON_API ABBMassMonsterBody : public AActor, public IMassActorPoolableInterface
{
	GENERATED_BODY()

public:
	// 몬스터의 충돌 캡슐과 외형을 표시할 메시를 준비한다.
	ABBMassMonsterBody();

	// 표현이 할당된 동안에만 Mass의 현재 액터 매핑으로 엔티티를 조회한다.
	UFUNCTION(BlueprintPure, Category = "Monster|Mass")
	FMassEntityHandle GetEntityHandle() const;

protected:
	// 기본 객체의 캡슐 치수와 프로필을 보존하고 실제 표현에서는 충돌을 끈다.
	virtual void PreInitializeComponents() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Monster|Body")
	TObjectPtr<UCapsuleComponent> CollisionCapsule;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Monster|Body")
	TObjectPtr<USkeletalMeshComponent> MonsterMesh;
};

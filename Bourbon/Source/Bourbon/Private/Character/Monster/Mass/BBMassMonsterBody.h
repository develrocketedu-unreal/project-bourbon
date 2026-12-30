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

	// 표현 액터에 대응하는 MassEntity를 연결한다.
	void BindEntity(FMassEntityHandle _EntityHandle);

	// 액터를 반환하기 전에 엔티티 참조와 오버랩 이벤트를 해제한다.
	void UnbindEntity();

	// 현재 연결된 MassEntity의 핸들을 반환한다.
	FMassEntityHandle GetEntityHandle() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Monster|Body")
	TObjectPtr<UCapsuleComponent> CollisionCapsule;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Monster|Body")
	TObjectPtr<USkeletalMeshComponent> MonsterMesh;

private:
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Monster|Mass")
	FMassEntityHandle EntityHandle;
};

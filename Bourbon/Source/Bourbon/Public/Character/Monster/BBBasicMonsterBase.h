#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "BBBasicMonsterBase.generated.h"

class UBBMonsterMovementComponent;
class UCapsuleComponent;
class USkeletalMeshComponent;
struct FBBMonsterStatsProto;

UCLASS(Blueprintable)
class BOURBON_API ABBBasicMonsterBase : public APawn
{
	GENERATED_BODY()

public:
	// 일반 몬스터의 충돌체와 외형, 추적 이동 컴포넌트를 구성한다.
	ABBBasicMonsterBase();

	// Pawn의 이동 상태를 조회할 때 전용 이동 컴포넌트를 반환한다.
	virtual UPawnMovementComponent* GetMovementComponent() const override;

	// 스포너가 조회한 한 행에서 전투 능력치와 이동 설정을 함께 적용한다.
	bool TryApplySpawnData(const FBBMonsterStatsProto& Stats);

	// 체력이 소진된 몬스터가 공격 자리를 점유하지 않도록 생존 여부를 반환한다.
	bool IsAlive() const { return CurrentHealth > 0.0f; }

protected:
	// 배치된 몬스터와 스폰된 몬스터의 초기 전투 상태를 설정한다.
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Monster|Components")
	TObjectPtr<UCapsuleComponent> CollisionCapsule;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Monster|Components")
	TObjectPtr<USkeletalMeshComponent> MonsterMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Monster|Components")
	TObjectPtr<UBBMonsterMovementComponent> MonsterMovement;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Stats", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Stats", meta = (ClampMin = "0.0"))
	float AttackPower = 10.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Reward", meta = (ClampMin = "0"))
	int32 DropExperience = 1;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Monster|State")
	float CurrentHealth = 0.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Monster|State")
	bool bHasAttackTicket = false;
};

#pragma once

#include "CoreMinimal.h"
#include "Developments/LODDebugCamera/BBMonsterLODTarget.h"
#include "GameFramework/Pawn.h"
#include "BBBasicMonsterBase.generated.h"

class UBBMonsterMovementComponent;
class UCapsuleComponent;
class UMeshComponent;
class USkeletalMeshComponent;
struct FBBMonsterStatsProto;

UCLASS(Blueprintable)
class BOURBON_API ABBBasicMonsterBase : public APawn, public IBBMonsterLODTarget
{
	GENERATED_BODY()

public:
	// 일반 몬스터의 충돌체와 외형, 추적 이동 컴포넌트를 구성한다.
	ABBBasicMonsterBase();

	// Pawn의 이동 상태를 조회할 때 전용 이동 컴포넌트를 반환한다.
	virtual UPawnMovementComponent* GetMovementComponent() const override;

	// 카메라 시야 판정에 사용할 캡슐과 메시의 월드 경계를 반환한다.
	virtual FBox GetMonsterLODBounds() const override;

	// 화면 경계를 넘을 때 메시 표시와 시뮬레이션 주기를 함께 전환한다.
	virtual void ApplyCameraLOD(bool bOffscreen) override;

	// 스포너가 조회한 한 행에서 전투 능력치와 이동 설정을 함께 적용한다.
	bool TryApplySpawnData(const FBBMonsterStatsProto& Stats);

	// 풀에서 대기하는 동안 전투와 이동, 충돌을 멈춘다.
	bool TryEnterPool();

	// 새 스탯과 위치를 모두 적용한 개체만 다시 전투에 참여시킨다.
	bool TryLeavePool(const FBBMonsterStatsProto& Stats, const FTransform& SpawnTransform);

	// 체력이 소진된 몬스터가 공격 자리를 점유하지 않도록 생존 여부를 반환한다.
	bool IsAlive() const { return CurrentHealth > 0.0f; }

protected:
	// 배치된 몬스터와 스폰된 몬스터의 초기 전투 상태를 설정한다.
	virtual void BeginPlay() override;

	// 월드에서 제거될 때 메시의 표시와 틱 설정을 복원한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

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

private:
	// 화면 밖과 풀 대기 중에는 메시를 숨기고 복귀할 때 기존 표시와 틱을 복원한다.
	void SetMeshesSuspended(bool bSuspend);

	// LOD가 변경한 설정만 복원하고 제거된 메시의 수명을 연장하지 않는다.
	struct FBBMeshLODState
	{
		TWeakObjectPtr<UMeshComponent> Mesh;
		bool bRestoreVisibility;
		bool bRestoreTick;
	};

	bool bMeshesSuspended = false;
	TArray<FBBMeshLODState, TInlineAllocator<2>> MeshLODStates;

	// 블루프린트마다 다를 수 있는 틱 설정은 풀에서 꺼낼 때 복원한다.
	bool bInPool = false;
	bool bRestoreActorTick = false;
};

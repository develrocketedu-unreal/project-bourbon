#pragma once

#include "CoreMinimal.h"
#include "Character/Monster/Lagacy/BBBasicMonsterBase.h"
#include "BBMeleeMonster.generated.h"

class UPrimitiveComponent;

// 플레이어를 추적하다가 공격 요청을 받으면 돌진한다.
UCLASS(Blueprintable)
class BOURBON_API ABBMeleeMonster : public ABBBasicMonsterBase
{
	GENERATED_BODY()

public:
	// 현재 플레이어 방향으로 돌진하고 시작 시 이미 겹친 대상도 판정한다.
	UFUNCTION(BlueprintCallable, Category = "Monster|Attack", BlueprintAuthorityOnly)
	void Attack();

protected:
	// 이동 캡슐에 돌진 적중 판정을 연결한다.
	virtual void BeginPlay() override;

private:
	// 돌진 중 플레이어의 루트 충돌체에 처음 닿았을 때만 적중으로 처리한다.
	UFUNCTION()
	void OnCapsuleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// 이번 돌진의 적중을 기록하고 임시 피해 정보를 화면과 로그에 출력한다.
	void LogPlayerHit(const APawn& PlayerPawn);

	bool bHasHitPlayer = false;
};

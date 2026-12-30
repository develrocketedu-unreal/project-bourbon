#pragma once

#include "CoreMinimal.h"
#include "MassEntityQuery.h"
#include "MassProcessor.h"
#include "BBMassMonsterActorSyncProcessor.generated.h"

// Mass가 현재 표시 중인 일반 몬스터 액터를 엔티티의 캡슐 중심에 맞춘다.
UCLASS()
class UBBMassMonsterActorSyncProcessor final : public UMassProcessor
{
	GENERATED_BODY()

public:
	// 이동과 표현 선택이 끝난 뒤 게임 스레드에서 실행하도록 설정한다.
	UBBMassMonsterActorSyncProcessor();

protected:
	// 몬스터의 현재 표현과 액터 매핑을 확인하고 월드에 반영할 권한을 등록한다.
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;

	// 엔티티와 연결된 액터의 위치, 회전, 크기가 달라진 경우에만 갱신한다.
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;
};

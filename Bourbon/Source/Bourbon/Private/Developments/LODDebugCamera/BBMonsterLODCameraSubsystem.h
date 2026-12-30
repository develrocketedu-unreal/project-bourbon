#pragma once

#include "CoreMinimal.h"
#include "Developments/LODDebugCamera/BBMonsterLODView.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "Utilities/SubsystemGetter.h"
#include "BBMonsterLODCameraSubsystem.generated.h"

class FBBMonsterLODDebugCamera;

// 월드별 플레이 시야로 액터의 LOD를 판정하고 디버그 관찰 시 Mass와 같은 시야를 공유한다.
UCLASS()
class UBBMonsterLODCameraSubsystem final : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	SUBSYSTEM_GETTER()

	// 플레이어 카메라를 사용하는 게임 월드에만 생성한다.
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	// 플레이 카메라 갱신 후 실행할 시야 판정과 개발용 명령을 등록한다.
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// 월드가 종료되기 전에 액터 목록과 관찰용 뷰 및 콜백을 정리한다.
	virtual void Deinitialize() override;

	// 같은 월드의 활성 액터를 시야 판정 대상에 한 번만 등록한다.
	void RegisterActor(AActor* Actor);

	// 풀에 반환하거나 월드를 떠나는 액터를 시야 판정에서 제외한다.
	void UnregisterActor(AActor* Actor);

private:
	// 카메라 갱신이 끝난 뒤 원래 플레이 화면을 기준으로 액터의 LOD를 적용한다.
	void UpdateActorLOD(UWorld* TickedWorld, ELevelTick TickType, float DeltaSeconds);

	// 액터를 소유하지 않고 레벨 전환이나 파괴 후에도 같은 주소의 새 액터와 구분한다.
	TSet<TObjectKey<AActor>> ActiveActors;

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	// 소환 큐 처리 후 액터와 같은 플레이 시야로 Mass 몬스터를 관찰한다.
	void UpdateMassDebug(UWorld* TickedWorld, ELevelTick TickType, float DeltaSeconds);

	// 명령을 실행한 게임 월드의 관찰 상태와 배율을 변경한다.
	static void ConfigureCamera(const TArray<FString>& Args, UWorld* World);

	// 관찰용 투영과 틱, 화면 표시를 함께 해제한다.
	void DisableCamera();

	TSharedPtr<FBBMonsterLODDebugCamera> DebugCamera;
	TOptional<FBBMonsterLODView> DebugView;
	FDelegateHandle DebugDrawHandle;
#endif
};

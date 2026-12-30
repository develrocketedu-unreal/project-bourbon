#include "Developments/LODDebugCamera/BBMonsterLODCameraSubsystem.h"

#include "Developments/LODDebugCamera/BBMonsterLODTarget.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
#include "Developments/LODDebugCamera/BBMonsterLODDebugCamera.h"
#include "Debug/DebugDrawService.h"
#include "HAL/IConsoleManager.h"
#endif

// 플레이어 카메라를 사용하는 게임 월드에만 생성한다.
bool UBBMonsterLODCameraSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer)) return false;
	const UWorld* World = Cast<UWorld>(Outer);
	if (!World || !World->IsGameWorld()) return false;
	if (World->IsNetMode(NM_DedicatedServer)) return false;
	return true;
}

// 플레이 카메라 갱신 후 실행할 시야 판정과 개발용 명령을 등록한다.
void UBBMonsterLODCameraSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// 디버그 표시를 꺼도 이동 틱이 뜸한 액터의 화면 복귀는 매 프레임 판정한다.
	FWorldDelegates::OnWorldPostActorTick.AddUObject(this, &UBBMonsterLODCameraSubsystem::UpdateActorLOD);
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	// 여러 PIE 월드에서 같은 명령을 중복 등록하지 않는다.
	static FAutoConsoleCommandWithWorldAndArgs CameraCommand(TEXT("bb.MonsterLOD.Camera"), TEXT("Toggle the monster LOD view. 0 = off, 1 = on, 1.25 to 6 = view scale."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&UBBMonsterLODCameraSubsystem::ConfigureCamera));
#endif
}

// 월드가 종료되기 전에 액터 목록과 관찰용 뷰 및 콜백을 정리한다.
void UBBMonsterLODCameraSubsystem::Deinitialize()
{
	FWorldDelegates::OnWorldPostActorTick.RemoveAll(this);
	ActiveActors.Reset();
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	DisableCamera();
#endif
	Super::Deinitialize();
}

// 같은 월드의 활성 액터를 시야 판정 대상에 한 번만 등록한다.
void UBBMonsterLODCameraSubsystem::RegisterActor(AActor* Actor)
{
	if (!IsValid(Actor) || Actor->GetWorld() != GetWorld()) return;
	if (!Actor->HasAuthority() || !Cast<IBBMonsterLODTarget>(Actor))
		return;
	ActiveActors.Add(TObjectKey<AActor>(Actor));
}

// 풀에 반환하거나 월드를 떠나는 액터를 시야 판정에서 제외한다.
void UBBMonsterLODCameraSubsystem::UnregisterActor(AActor* Actor)
{
	if (!Actor) return;
	ActiveActors.Remove(TObjectKey<AActor>(Actor));
}

// 카메라 갱신이 끝난 뒤 원래 플레이 화면을 기준으로 액터의 LOD를 적용한다.
void UBBMonsterLODCameraSubsystem::UpdateActorLOD(UWorld* TickedWorld, ELevelTick TickType, float DeltaSeconds)
{
	if (TickedWorld != GetWorld() || TickedWorld->bIsTearingDown || TickedWorld->IsNetMode(NM_DedicatedServer))
		return;

	// Mass만 스폰하는 월드에서는 디버그 카메라를 켠 동안에만 시야가 필요하다.
	bool bNeedsView = !ActiveActors.IsEmpty();
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	if (DebugCamera)
	{
		bNeedsView = true;
		DebugCamera->ResetActorMarkers();
	}
#endif
	if (!bNeedsView) return;

	FBBMonsterLODView PlayView(*TickedWorld);
	for (auto It = ActiveActors.CreateIterator(); It; ++It)
	{
		// 제거 도중 등록 해제가 누락된 개체가 다음 프레임에 남지 않도록 정리한다.
		AActor* Actor = It->ResolveObjectPtr();
		IBBMonsterLODTarget* Target = Cast<IBBMonsterLODTarget>(Actor);
		if (!Target)
		{
			It.RemoveCurrent();
			continue;
		}

		// 시야를 구할 수 없으면 숨김과 이동 간격을 원상 복구한다.
		const bool bOffscreen = PlayView.HasViews() && PlayView.IsOffscreen(Target->GetMonsterLODBounds());
		Target->ApplyCameraLOD(bOffscreen);
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
		if (DebugCamera)
			DebugCamera->RecordMonster(*Actor, bOffscreen);
#endif
	}

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	// 동일한 틱의 Mass 관찰까지 플레이 시야를 유지해 중복 투영 계산을 피한다.
	if (DebugCamera)
		DebugView.Emplace(MoveTemp(PlayView));
#endif
}

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
// 소환 큐 처리 후 액터와 같은 플레이 시야로 Mass 몬스터를 관찰한다.
void UBBMonsterLODCameraSubsystem::UpdateMassDebug(UWorld* TickedWorld, ELevelTick TickType, float DeltaSeconds)
{
	if (TickedWorld != GetWorld() || TickedWorld->bIsTearingDown || !DebugCamera)
		return;
	// 일시정지나 틱 도중 카메라를 켠 경우에도 이전 프레임의 시야를 재사용하지 않는다.
	if (!DebugView)
		DebugView.Emplace(*TickedWorld);
	DebugCamera->RecordMassMonsters(*DebugView, DeltaSeconds);
	DebugView.Reset();
}

// 명령을 실행한 게임 월드의 관찰 상태와 배율을 변경한다.
void UBBMonsterLODCameraSubsystem::ConfigureCamera(const TArray<FString>& Args, UWorld* World)
{
	if (!World || World->bIsTearingDown || World->IsNetMode(NM_DedicatedServer))
		return;
	auto* Subsystem = World->GetSubsystem<UBBMonsterLODCameraSubsystem>();
	if (!Subsystem) return;

	// 인자가 없으면 전환하고 잘못된 입력은 기존 카메라에 반영하지 않는다.
	float Scale = Subsystem->DebugCamera ? 0.0f : 1.0f;
	if (!Args.IsEmpty() && (Args.Num() != 1 || !LexTryParseString(Scale, *Args[0]) || !FMath::IsFinite(Scale) || Scale < 0.0f))
		return;
	Subsystem->DisableCamera();
	if (Scale == 0.0f) return;

	// 실제 플레이 카메라를 유지한 채 명령을 받은 월드의 렌더 뷰만 넓힌다.
	Scale = Scale == 1.0f ? 3.0f : FMath::Clamp(Scale, 1.25f, 6.0f);
	const auto Camera = FSceneViewExtensions::NewExtension<FBBMonsterLODDebugCamera>(World, Scale);
	Subsystem->DebugCamera = Camera;
	Subsystem->DebugDrawHandle = UDebugDrawService::Register(TEXT("Game"), FDebugDrawDelegate::CreateSP(Camera, &FBBMonsterLODDebugCamera::DrawOverlay));

	// 관찰 중에만 소환 처리가 끝난 시점의 Mass 엔티티를 읽는다.
	FWorldDelegates::OnWorldTickEnd.AddUObject(Subsystem, &UBBMonsterLODCameraSubsystem::UpdateMassDebug);
}

// 관찰용 투영과 틱, 화면 표시를 함께 해제한다.
void UBBMonsterLODCameraSubsystem::DisableCamera()
{
	if (!DebugCamera) return;
	FWorldDelegates::OnWorldTickEnd.RemoveAll(this);
	DebugView.Reset();
	UDebugDrawService::Unregister(DebugDrawHandle);
	DebugDrawHandle.Reset();
	DebugCamera->Deactivate();
	DebugCamera.Reset();
}
#endif

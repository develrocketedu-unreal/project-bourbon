#include "Character/Monster/Lagacy/BBMeleeMonster.h"

#include "Character/Monster/Lagacy/BBMonsterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Utilities/KzLog.h"

// 이동 캡슐에 돌진 적중 판정을 연결한다.
void ABBMeleeMonster::BeginPlay()
{
	// 블루프린트의 BeginPlay에서 바로 공격하더라도 첫 오버랩을 놓치지 않게 한다.
	CollisionCapsule->OnComponentBeginOverlap.AddUniqueDynamic(this, &ABBMeleeMonster::OnCapsuleBeginOverlap);
	Super::BeginPlay();
}

// 현재 플레이어 방향으로 돌진하고 시작 시 이미 겹친 대상도 판정한다.
void ABBMeleeMonster::Attack()
{
	if (!HasAuthority() || !IsValid(MonsterMovement)) return;

	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!IsValid(PlayerPawn) || PlayerPawn == this) return;

	// 진행 중인 돌진에 공격 요청이 반복돼도 기존 적중 기록은 유지한다.
	if (!MonsterMovement->StartCharge(PlayerPawn->GetActorLocation()))
		return;

	bHasHitPlayer = false;

	// 이미 겹친 채로 공격을 시작하면 새 오버랩 이벤트가 발생하지 않는다.
	const UPrimitiveComponent* PlayerCollision = Cast<UPrimitiveComponent>(PlayerPawn->GetRootComponent());
	if (IsValid(PlayerCollision) && CollisionCapsule->IsOverlappingComponent(PlayerCollision))
		LogPlayerHit(*PlayerPawn);
}

// 돌진 중 플레이어의 루트 충돌체에 처음 닿았을 때만 적중으로 처리한다.
void ABBMeleeMonster::OnCapsuleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bHasHitPlayer || !IsValid(MonsterMovement) || !MonsterMovement->IsCharging())
		return;

	// 무기나 탐지 범위에 닿은 경우와 플레이어가 조종하지 않는 Pawn은 제외한다.
	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!IsValid(PlayerPawn) || OtherActor != PlayerPawn || OtherComp != PlayerPawn->GetRootComponent())
		return;

	LogPlayerHit(*PlayerPawn);
}

// 이번 돌진의 적중을 기록하고 임시 피해 정보를 화면과 로그에 출력한다.
void ABBMeleeMonster::LogPlayerHit(const APawn& PlayerPawn)
{
	// 돌진이 끝나기 전에 다시 접촉해도 피해 정보를 한 번만 출력한다.
	bHasHitPlayer = true;
	KzLog::ScreenLogInfo(FString::Printf(TEXT("Monster charge hit - Monster=%s, Player=%s, AttackPower=%.2f"), *GetName(), *PlayerPawn.GetName(), AttackPower));
}

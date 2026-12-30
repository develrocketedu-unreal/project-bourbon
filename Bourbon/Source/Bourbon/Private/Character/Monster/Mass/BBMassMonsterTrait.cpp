#include "Character/Monster/Mass/BBMassMonsterTrait.h"

#include "Character/Monster/Mass/BBMassMonsterFragment.h"
#include "Character/Monster/Mass/BBMassMonsterMoveFragment.h"
#include "Mass/EntityFragments.h"
#include "MassEntityTemplateRegistry.h"

// 일반 몬스터의 위치와 전투 및 이동 데이터를 등록한다.
void UBBMassMonsterTrait::BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const
{
	// 위치, 회전, 크기
	BuildContext.AddFragment<FTransformFragment>();
	// 전투 상태
	BuildContext.AddFragment<FBBMassMonsterFragment>();
	// 이동 상태
	BuildContext.AddFragment<FBBMassMonsterMoveFragment>();
}
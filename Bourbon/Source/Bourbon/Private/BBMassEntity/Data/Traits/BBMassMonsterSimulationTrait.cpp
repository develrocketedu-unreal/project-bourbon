#include "BBMassEntity/Data/Traits/BBMassMonsterSimulationTrait.h"

// 등록 시 검증한 공통 설정을 복사해 등급별 청크 갱신을 Mass에 맡긴다.
void UBBMassMonsterSimulationTrait::Configure(const FMassSimulationLODParameters& Settings, const FMassSimulationVariableTickParameters& Rates)
{
	bEnableVariableTicking = true;
	Params = Settings;
	VariableTickParams = Rates;
}

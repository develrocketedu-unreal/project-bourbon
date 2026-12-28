// Copyright Epic Games, Inc. All Rights Reserved.

#include "Bourbon.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CoreMisc.h"
#include "Modules/ModuleManager.h"

class FBourbonModule : public FDefaultGameModuleImpl
{
public:
#if UE_EDITOR
	virtual void StartupModule() override
	{
		FDefaultGameModuleImpl::StartupModule();

		// In -game, Python finds toolset startup scripts but their editor-only classes are unavailable.
		if (IsRunningGame() && !IsRunningCommandlet())
		{
			if (IConsoleVariable* AutoStartPython = IConsoleManager::Get().FindConsoleVariable(TEXT("Engine.Python.IsEnabledByDefault")))
			{
				AutoStartPython->Set(false, ECVF_SetByProjectSetting);
			}
		}
	}
#endif
};

IMPLEMENT_PRIMARY_GAME_MODULE(FBourbonModule, Bourbon, "Bourbon");

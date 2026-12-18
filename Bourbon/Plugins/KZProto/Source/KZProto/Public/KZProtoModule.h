#pragma once

#include "Modules/ModuleManager.h"

class FKZProtoModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};

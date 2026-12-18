#pragma once

#include "Modules/ModuleManager.h"

class FKZProtoEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterMenus();
	FDelegateHandle ModifyCookHandle;
	FDelegateHandle InitializedHandle;
};

#pragma once

#include "Modules/ModuleManager.h"

class FBBProtoEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterMenus();
	FDelegateHandle ModifyCookHandle;
	FDelegateHandle InitializedHandle;
};

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "ToolMenus.h"

class FBourbonEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		if (!IsRunningCommandlet())
		{
			UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FBourbonEditorModule::RegisterMenus));
		}
	}

	virtual void ShutdownModule() override
	{
		if (!IsRunningCommandlet())
		{
			UToolMenus::UnRegisterStartupCallback(this);
			UToolMenus::UnregisterOwner(this);
		}
	}

private:
	void RegisterMenus()
	{
		FToolMenuOwnerScoped Owner(this);
		UToolMenu* MenuBar = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu");
		MenuBar->AddSubMenu(this, NAME_None, "Bourbon", FText::FromString(TEXT("Bourbon")));
	}
};

IMPLEMENT_MODULE(FBourbonEditorModule, BourbonEditor)

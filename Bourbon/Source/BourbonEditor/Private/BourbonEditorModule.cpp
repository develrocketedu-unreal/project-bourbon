#include "CoreMinimal.h"
#include "Framework/Docking/TabManager.h"
#include "GameProfile/PlayerProfileEditor.h"
#include "Modules/ModuleManager.h"
#include "ResourceChangeTracker.h"
#include "ToolMenus.h"
#include "Widget/WidgetRegistryRefresher.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "BourbonEditor"

class FBourbonEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		ResourceChangeTracker.Start();

		if (!IsRunningCommandlet())
		{
			FGlobalTabmanager::Get()->RegisterNomadTabSpawner(TEXT("BourbonPlayerProfile"), FOnSpawnTab::CreateRaw(this, &FBourbonEditorModule::SpawnPlayerProfileTab)).SetDisplayName(LOCTEXT("PlayerProfileTab", "Player Profile")).SetMenuType(ETabSpawnerMenuType::Hidden);

			UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FBourbonEditorModule::RegisterMenus));
		}
	}

	virtual void ShutdownModule() override
	{
		ResourceChangeTracker.Stop();

		if (!IsRunningCommandlet())
		{
			UToolMenus::UnRegisterStartupCallback(this);
			UToolMenus::UnregisterOwner(this);
			FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(TEXT("BourbonPlayerProfile"));
		}
	}

private:
	FResourceChangeTracker ResourceChangeTracker;

	void RegisterMenus()
	{
		FToolMenuOwnerScoped Owner(this);
		UToolMenu* MenuBar = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu");
		FToolMenuSection& Section = MenuBar->FindOrAddSection(NAME_None);
		FToolMenuEntry& Entry = Section.AddSubMenu("Bourbon", LOCTEXT("BourbonMenu", "Bourbon"), LOCTEXT("BourbonMenuTooltip", "Bourbon project tools"), FNewToolMenuDelegate::CreateRaw(this, &FBourbonEditorModule::PopulateBourbonMenu));
		Entry.InsertPosition = FToolMenuInsert("Help", EToolMenuInsertType::Before);
	}

	void PopulateBourbonMenu(UToolMenu* Menu)
	{
		FToolMenuSection& WidgetSection = Menu->AddSection("BourbonWidgets", LOCTEXT("WidgetsSection", "Widgets"));
		WidgetSection.AddMenuEntry("RefreshWidgetRegistry", LOCTEXT("RefreshWidgetRegistry", "Refresh Widget Registry"), LOCTEXT("RefreshWidgetRegistryTooltip", "Update registered widget Blueprint paths from /Game/Blueprints/Widgets"), FSlateIcon(), FUIAction(FExecuteAction::CreateStatic(&BourbonEditorWidgetRegistry::Refresh)));

		FToolMenuSection& ProfileSection = Menu->AddSection("BourbonProfile", LOCTEXT("ProfileSection", "Profile"));
		ProfileSection.AddMenuEntry("OpenPlayerProfile", LOCTEXT("OpenPlayerProfile", "Open Player Profile"), LOCTEXT("OpenPlayerProfileTooltip", "Open the local player profile editor"), FSlateIcon(), FUIAction(FExecuteAction::CreateRaw(this, &FBourbonEditorModule::OpenPlayerProfile)));
	}

	// ReSharper disable once CppMemberFunctionMayBeStatic
	TSharedRef<SDockTab> SpawnPlayerProfileTab(const FSpawnTabArgs&)
	{
		return SNew(SDockTab).TabRole(NomadTab)
		[
			SNew(SPlayerProfileEditor)
		];
	}

	// ReSharper disable once CppMemberFunctionMayBeStatic
	void OpenPlayerProfile()
	{
		FGlobalTabmanager::Get()->TryInvokeTab(FName(TEXT("BourbonPlayerProfile")));
	}
};

IMPLEMENT_MODULE(FBourbonEditorModule, BourbonEditor)

#undef LOCTEXT_NAMESPACE

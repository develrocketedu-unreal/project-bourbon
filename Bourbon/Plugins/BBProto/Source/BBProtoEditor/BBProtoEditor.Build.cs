using UnrealBuildTool;

public class BBProtoEditor : ModuleRules
{
	public BBProtoEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "BBProto", "UnrealEd", "AssetRegistry", "ToolMenus", "Slate", "SlateCore", "DesktopPlatform", "Projects", "ToolWidgets", "MainFrame", "AssetDefinition", "PropertyEditor", "InputCore" });
		AddEngineThirdPartyPrivateStaticDependencies(Target, "libzip", "pugixml");
	}
}

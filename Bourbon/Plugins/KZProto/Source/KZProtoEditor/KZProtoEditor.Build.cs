using UnrealBuildTool;

public class KZProtoEditor : ModuleRules
{
	public KZProtoEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "KZProto", "UnrealEd", "AssetRegistry", "ToolMenus", "Slate", "SlateCore", "DesktopPlatform", "Projects", "ToolWidgets", "MainFrame", "AssetDefinition", "PropertyEditor", "InputCore" });
		AddEngineThirdPartyPrivateStaticDependencies(Target, "libzip", "pugixml");
	}
}

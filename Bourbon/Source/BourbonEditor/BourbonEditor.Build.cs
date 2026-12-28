using UnrealBuildTool;

public class BourbonEditor : ModuleRules
{
	public BourbonEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "Bourbon", "ToolMenus", "Slate", "SlateCore", "UMG", "UnrealEd", "AssetTools", "AssetRegistry" });
	}
}

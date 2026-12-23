using UnrealBuildTool;

public class BourbonEditor : ModuleRules
{
	public BourbonEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "ToolMenus", "Slate", "SlateCore" });
	}
}

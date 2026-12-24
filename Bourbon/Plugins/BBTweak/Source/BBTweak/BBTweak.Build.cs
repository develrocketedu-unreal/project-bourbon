using System.IO;
using UnrealBuildTool;

public class BBTweak : ModuleRules
{
	public BBTweak(ReadOnlyTargetRules Target) : base(Target)
	{
		PublicDependencyModuleNames.AddRange(["Core", "CoreUObject", "Engine"]);

		PCHUsage = PCHUsageMode.NoPCHs;
		bUseUnity = false;
		bEnableExceptions = true;
		bUseRTTI = true;
		IWYUSupport = IWYUSupport.None;

		// reflect-cpp v0.27.1 and yaml-cpp 0.9.0 are built only inside this module.
		var Vendor = Path.Combine(ModuleDirectory, "Private", "ThirdParty");
		PublicSystemIncludePaths.Add(Path.Combine(Vendor, "reflect-cpp", "include"));
		PublicSystemIncludePaths.Add(Path.Combine(Vendor, "reflect-cpp", "include", "rfl", "thirdparty"));
		PublicSystemIncludePaths.Add(Path.Combine(Vendor, "yaml-cpp", "include"));
		PrivateIncludePaths.Add(Path.Combine(Vendor, "yaml-cpp", "src"));
		if (Target.LinkType == TargetLinkType.Monolithic)
		{
			PublicDefinitions.Add("YAML_CPP_STATIC_DEFINE");
		}
		else
		{
			PrivateDefinitions.Add("yaml_cpp_EXPORTS");
			PublicDefinitions.Add("RFL_BUILD_SHARED");
			PrivateDefinitions.Add("reflectcpp_EXPORTS");
		}
	}
}

// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Bourbon : ModuleRules
{
	public Bourbon(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// reflect-cpp's YAML reader catches conversion errors in its templates.
		bEnableExceptions = true;

		PublicDependencyModuleNames.AddRange([
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "Niagara", "UMG",
			"GameplayAbilities", "GameplayTags", "GameplayTasks",
			"ModelViewViewModel",
			"BBProto", "BBTweak",
			// MassEntity
			"MassCore", "MassEntity", "MassSpawner",
		]);

		PrivateDependencyModuleNames.AddRange([
			"MoviePlayer", "Slate", "SlateCore", "NavigationSystem",
			// MassEntity
			"MassCommon", "MassMovement", "MassNavigation",
			"MassRepresentation", "MassActors", "MassLOD",
		]);
	}
}

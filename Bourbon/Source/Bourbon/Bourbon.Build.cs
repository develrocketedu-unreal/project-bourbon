// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Bourbon : ModuleRules
{
	public Bourbon(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange([
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "Niagara", "UMG",
			"GameplayAbilities", "GameplayTags", "GameplayTasks",
			"ModelViewViewModel",
			"BBProto",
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

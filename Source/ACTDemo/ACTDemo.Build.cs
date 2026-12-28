// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class ACTDemo : ModuleRules
{
	public ACTDemo(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PrivateIncludePaths.Add(ModuleDirectory);

        PublicDependencyModuleNames.AddRange(new string[] 
		{ 
			"Core", 
			"CoreUObject", 
			"Engine", 
			"InputCore", 
			"EnhancedInput",
            "GameplayAbilities",
            "GameplayTags",
			"GameplayTasks",
            "PoseSearch",
            "AIModule",
            "NavigationSystem",
            "UMG",
            "Niagara"
        });

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "AnimGraphRuntime" });
    }
}

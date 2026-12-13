// Copyright (c) 2026 Isrion Team. All Rights Reserved.

using UnrealBuildTool;

public class IsrionRagdoll : ModuleRules
{
	public IsrionRagdoll(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		SetupModulePhysicsSupport(Target);

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"PhysicsCore",
				"Chaos",
				"ChaosCore",
				"ClothingSystemRuntimeInterface"
			}
		);
	}
}

// Copyright (c) 2026 Isrion Team. All Rights Reserved.

using UnrealBuildTool;

public class IsrionRagdollEditor : ModuleRules
{
	public IsrionRagdollEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		SetupModulePhysicsSupport(Target);

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"InputCore",
				"IsrionRagdoll"
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Slate",
				"SlateCore",
				"AppFramework",
				"UnrealEd",
				"EditorFramework",
				"ToolMenus",
				"AssetTools",
				"AssetRegistry",
				"ContentBrowser",
				"PropertyEditor",
				"SkeletalMeshEditor",
				"PhysicsAssetEditor",
				"Persona",
				"Projects",
				"WorkspaceMenuStructure",
				"PhysicsCore",
				"Chaos",
				"ChaosCore",
				"EditorStyle"
			}
		);
	}
}

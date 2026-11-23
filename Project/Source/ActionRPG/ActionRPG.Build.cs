// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class ActionRPG : ModuleRules
{
	public ActionRPG(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "UMG", "Landscape" });

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "ApplicationCore", "Json", "ProceduralMeshComponent", "RHI", "PhysicsCore", "Niagara", "AnimGraphRuntime", "AnimationCore" });
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicSystemLibraries.Add("Comdlg32.lib");
		}
		RuntimeDependencies.Add("$(ProjectDir)/Content/Slate/Fonts/NanumGothic-Regular.ttf", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Content/Slate/Fonts/NanumGothic-Bold.ttf", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Content/Slate/Fonts/NanumGothic-OFL.txt", StagedFileType.UFS);

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}









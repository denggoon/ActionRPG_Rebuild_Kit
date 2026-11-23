using UnrealBuildTool;
using System.IO;

public class ActionRPGEditor : ModuleRules
{
	public ActionRPGEditor(ReadOnlyTargetRules target) : base(target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "../ActionRPG"));
        PrivateIncludePaths.Add(Path.Combine(EngineDirectory, "Plugins/FX/Niagara/Source/Niagara/Internal"));
        PrivateIncludePaths.Add(Path.Combine(EngineDirectory, "Plugins/FX/Niagara/Source/NiagaraShader/Internal"));
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "ActionRPG" });
		PrivateDependencyModuleNames.Add("StaticMeshDescription");
		PrivateDependencyModuleNames.Add("Json");
		PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "AnimationCore", "AnimGraph", "AnimGraphRuntime", "MeshDescription", "SkeletalMeshDescription", "BlueprintGraph", "Kismet", "AssetTools", "AssetRegistry", "UMG", "UMGEditor", "Slate", "SlateCore", "Landscape", "ProceduralMeshComponent", "Niagara", "NiagaraEditor", "NiagaraShader", "RenderCore", "RHI" });
	}
}



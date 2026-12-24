// Compiles authoring code. Only cooked Blueprint data ships.
using UnrealBuildTool;

public class FSD : ModuleRules
{
    // Use the existing Unreal editor's graph and widget compilers.
    public FSD(ReadOnlyTargetRules target) : base(target)
    {
        bUseUnity = false;
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "UnrealEd", "BlueprintGraph", "KismetCompiler",
            "UMG", "UMGEditor", "SlateCore", "AssetRegistry", "InputCore", "RenderCore", "RHI",
            "ProceduralMeshComponent", "Slate", "SlateRHIRenderer"
        });
    }
}

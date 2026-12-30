using UnrealBuildTool;
public class BornToEscape : ModuleRules
{
    public BornToEscape(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.NoPCHs;
        bUseUnity = false;
        CppStandard = CppStandardVersion.Cpp20;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "LevelSequence", "MovieScene",
            "MovieSceneTracks", "CinematicCamera", "ProceduralMeshComponent"
        });
    }
}

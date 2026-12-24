using UnrealBuildTool;

// This module definition belongs only to the isolated, standalone trial.
public class ElasticBandManV2 : ModuleRules
{
    public ElasticBandManV2(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.Add("ProceduralMeshComponent");
        PrivateDefinitions.Add("EBM_RAIL_TRIAL=1");
    }
}

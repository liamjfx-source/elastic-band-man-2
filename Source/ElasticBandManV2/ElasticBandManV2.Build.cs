using UnrealBuildTool;

public class ElasticBandManV2 : ModuleRules
{
    public ElasticBandManV2(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Json" });
        PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
        RuntimeDependencies.Add("$(ProjectDir)/Content/EBMMenu/ElasticAction.png", StagedFileType.UFS);
    }
}

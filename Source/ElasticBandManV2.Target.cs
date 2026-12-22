using UnrealBuildTool;

public class ElasticBandManV2Target : TargetRules
{
    public ElasticBandManV2Target(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        ExtraModuleNames.Add("ElasticBandManV2");
    }
}

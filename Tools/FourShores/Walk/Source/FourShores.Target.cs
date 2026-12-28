using UnrealBuildTool;

public class FourShoresTarget : TargetRules
{
    public FourShoresTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        ExtraModuleNames.Add("FourShores");
    }
}

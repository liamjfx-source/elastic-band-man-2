using UnrealBuildTool;
public class BornToEscapeTarget : TargetRules
{
    public BornToEscapeTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        ExtraModuleNames.Add("BornToEscape");
    }
}

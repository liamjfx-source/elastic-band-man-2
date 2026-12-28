using UnrealBuildTool;

public class FourShoresEditorTarget : TargetRules
{
    public FourShoresEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        ExtraModuleNames.Add("FourShores");
    }
}

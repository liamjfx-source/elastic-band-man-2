using UnrealBuildTool;
public class BornToEscapeEditorTarget : TargetRules
{
    public BornToEscapeEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        ExtraModuleNames.Add("BornToEscape");
    }
}

using UnrealBuildTool;
public class ElasticBandManV2EditorTarget : TargetRules { public ElasticBandManV2EditorTarget(TargetInfo Target) : base(Target) { Type = TargetType.Editor; DefaultBuildSettings = BuildSettingsVersion.V8; ExtraModuleNames.Add("ElasticBandManV2"); } }

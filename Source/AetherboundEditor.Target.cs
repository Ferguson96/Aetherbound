using UnrealBuildTool;

public class AetherboundEditorTarget : TargetRules
{
	public AetherboundEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Aetherbound");
	}
}

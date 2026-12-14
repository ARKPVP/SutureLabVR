using UnrealBuildTool;
using System.Collections.Generic;

public class SutureLabVREditorTarget : TargetRules
{
    public SutureLabVREditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("SutureLabVR");
    }
}

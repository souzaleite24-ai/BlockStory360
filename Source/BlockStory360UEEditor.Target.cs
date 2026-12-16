using UnrealBuildTool;
using System.Collections.Generic;

public class BlockStory360_UE_PrototypeEditorTarget : TargetRules
{
    public BlockStory360_UE_PrototypeEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V4;
        ExtraModuleNames.Add("BlockStory360UE");
    }
}

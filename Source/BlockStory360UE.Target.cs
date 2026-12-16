using UnrealBuildTool;
using System.Collections.Generic;

public class BlockStory360_UE_PrototypeTarget : TargetRules
{
    public BlockStory360_UE_PrototypeTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V4;
        ExtraModuleNames.Add("BlockStory360UE");
    }
}

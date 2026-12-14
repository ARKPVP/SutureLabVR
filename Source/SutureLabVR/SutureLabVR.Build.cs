using UnrealBuildTool;

public class SutureLabVR : ModuleRules
{
    public SutureLabVR(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core",
            "CoreUObject",
            "Engine"
        });

        PrivateDependencyModuleNames.AddRange(new[]
        {
            "EnhancedInput",
            "HeadMountedDisplay",
            "InputCore",
            "NavigationSystem",
            "Niagara",
            "Slate",
            "SlateCore",
            "UMG"
        });
    }
}

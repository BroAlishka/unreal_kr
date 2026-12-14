using UnrealBuildTool;

public class KR : ModuleRules
{
    public KR(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "AIModule", "NavigationSystem"
        });
    }
}

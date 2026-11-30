using UnrealBuildTool;
public class LoadingScreenProPreload : ModuleRules
{
    public LoadingScreenProPreload(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "Slate", "SlateCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "CoreUObject", "MoviePlayer", "ImageWrapper", "ImageCore", "InputCore" });
    }
}

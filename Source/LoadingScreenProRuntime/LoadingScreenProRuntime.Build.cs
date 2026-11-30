using UnrealBuildTool;
public class LoadingScreenProRuntime : ModuleRules
{
    public LoadingScreenProRuntime(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "DeveloperSettings", "LoadingScreenProPreload" });
        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "MediaAssets", "AudioMixer", "RenderCore", "InputCore", "MoviePlayer" });
    }
}


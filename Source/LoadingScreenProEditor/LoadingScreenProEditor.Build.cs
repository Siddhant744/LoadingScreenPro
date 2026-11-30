using UnrealBuildTool;
public class LoadingScreenProEditor : ModuleRules
{
    public LoadingScreenProEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "Slate", "SlateCore", "UnrealEd", "ToolMenus", "PropertyEditor", "BlueprintGraph", "KismetCompiler", "DesktopPlatform", "DeveloperToolSettings", "Projects", "ImageCore", "LoadingScreenProRuntime", "LoadingScreenProPreload" });
    }
}



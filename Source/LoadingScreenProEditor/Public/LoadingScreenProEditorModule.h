#pragma once
#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
class SDockTab;
class FSpawnTabArgs;
class FLoadingScreenProEditorModule : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;
private:
    void RegisterMenus();
    void OpenDashboard();
    TSharedRef<SDockTab> SpawnDashboard(const FSpawnTabArgs& Args);
};


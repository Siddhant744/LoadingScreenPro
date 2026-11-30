#pragma once
#include "Modules/ModuleManager.h"
#include "CoreMinimal.h"
class FLoadingScreenProMoviePresenter;
class FLoadingScreenProPreloadModule : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;
private:
    void OnPlaybackFinished();
    void OnEngineInitialized();
    TSharedPtr<FLoadingScreenProMoviePresenter> Presenter;
    FDelegateHandle FinishedHandle;
    FDelegateHandle EngineInitializedHandle;
};


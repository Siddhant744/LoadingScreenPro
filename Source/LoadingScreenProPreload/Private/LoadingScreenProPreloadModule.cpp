#include "LoadingScreenProPreloadModule.h"
#include "LoadingScreenProMoviePresenter.h"
#include "LoadingScreenProCore.h"
#include "MoviePlayer.h"
#include "Misc/App.h"
#include "Misc/CoreDelegates.h"
void FLoadingScreenProPreloadModule::StartupModule()
{
    if (GIsEditor || IsRunningCommandlet() || IsRunningDedicatedServer() || !FApp::CanEverRender()) { return; }
    FLoadingScreenProDisplay Display;
    if (!FLoadingScreenProPaths::ReadStartup(Display)) { return; }
    Presenter = MakeShared<FLoadingScreenProMoviePresenter>();
    if (Presenter->Prepare(Display))
    {
        EngineInitializedHandle = FCoreDelegates::GetOnPostEngineInit().AddRaw(this, &FLoadingScreenProPreloadModule::OnEngineInitialized);
        FinishedHandle = GetMoviePlayer()->OnMoviePlaybackFinished().AddRaw(this, &FLoadingScreenProPreloadModule::OnPlaybackFinished);
        UE_LOG(LogLoadingScreenPro, Log, TEXT("Startup screen prepared at PreLoadingScreen."));
    }
    else { Presenter.Reset(); UE_LOG(LogLoadingScreenPro, Warning, TEXT("Startup MoviePlayer unavailable; continuing engine startup.")); }
}
void FLoadingScreenProPreloadModule::OnEngineInitialized()
{
    FCoreDelegates::GetOnPostEngineInit().Remove(EngineInitializedHandle);
    EngineInitializedHandle.Reset();
    // The engine calls PlayMovie directly; recover a rejected codec before its final startup wait.
    if (Presenter && !Presenter->IsPlaying()) { Presenter->Play(); }
}
void FLoadingScreenProPreloadModule::OnPlaybackFinished()
{
    if (Presenter) { Presenter->Release(); Presenter.Reset(); }
    GetMoviePlayer()->OnMoviePlaybackFinished().Remove(FinishedHandle);
    FinishedHandle.Reset();
    UE_LOG(LogLoadingScreenPro, Log, TEXT("Startup screen completed."));
}
void FLoadingScreenProPreloadModule::ShutdownModule()
{
    FCoreDelegates::GetOnPostEngineInit().Remove(EngineInitializedHandle);
    EngineInitializedHandle.Reset();
    if (GetMoviePlayer() && FinishedHandle.IsValid()) { GetMoviePlayer()->OnMoviePlaybackFinished().Remove(FinishedHandle); }
    FinishedHandle.Reset();
    if (Presenter) { Presenter->Finish(); Presenter.Reset(); }
}
IMPLEMENT_MODULE(FLoadingScreenProPreloadModule, LoadingScreenProPreload)




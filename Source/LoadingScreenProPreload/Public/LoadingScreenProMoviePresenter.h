#pragma once
#include "CoreMinimal.h"
#include "LoadingScreenProCore.h"
class SLoadingScreenProWidget;
class UWorld;
/** Exclusive MoviePlayer ownership. No engine ticking during blocking loads. */
class LOADINGSCREENPROPRELOAD_API FLoadingScreenProMoviePresenter
{
public:
    ~FLoadingScreenProMoviePresenter();
    bool Prepare(const FLoadingScreenProDisplay& Display);
    bool Play();
    void Finish();
    void Release();
    bool IsPlaying() const;
private:
    void PlaybackStarted();
    void WorldLoaded(UWorld* World);
    void RequestSkip();
    void PlaybackTick(float DeltaTime);
    FDelegateHandle TickHandle;
    FDelegateHandle StartedHandle;
    FDelegateHandle WorldLoadedHandle;
    TSharedPtr<SLoadingScreenProWidget> Widget;
    FLoadingScreenProDisplay PreparedDisplay;
    bool bVideoRequested = false;
    bool bWorldLoaded = false;
    bool bSkipFocusSet = false;
    double StartedAt = 0;
    float Timeout = 0;
};



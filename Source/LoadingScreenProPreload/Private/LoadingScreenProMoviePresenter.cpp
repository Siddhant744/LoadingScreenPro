#include "LoadingScreenProMoviePresenter.h"
#include "SLoadingScreenProWidget.h"
#include "MoviePlayer.h"
#include "Misc/Paths.h"
#include "UObject/UObjectGlobals.h"
#include "Framework/Application/SlateApplication.h"

FLoadingScreenProMoviePresenter::~FLoadingScreenProMoviePresenter() { Release(); }

bool FLoadingScreenProMoviePresenter::Prepare(const FLoadingScreenProDisplay& Display)
{
    if (!IsMoviePlayerEnabled() || !GetMoviePlayer() || !FSlateApplication::IsInitialized() || GetMoviePlayer()->IsMovieCurrentlyPlaying())
    {
        return false;
    }
    Release();
    PreparedDisplay = Display;
    bVideoRequested = false;
    bWorldLoaded = false;
    bSkipFocusSet = false;
    FLoadingScreenAttributes Attributes;
    Attributes.MinimumLoadingScreenDisplayTime = Display.MinimumDisplayTime;
    Attributes.bAutoCompleteWhenLoadingCompletes = Display.bAutoComplete;
    Attributes.bMoviesAreSkippable = Display.bSkippable;
    // Gameplay cannot issue a Stop while startup blocks it. A non-auto loop must be bounded.
    Attributes.bWaitForManualStop = !Display.bAutoComplete;
    Attributes.bAllowInEarlyStartup = false;
    Attributes.bAllowEngineTick = false;
    Attributes.PlaybackType = Display.bLoop ? MT_Looped : MT_Normal;
    FString Absolute, Error, Relative;
    FLoadingScreenProDisplay EffectiveDisplay = Display;
    if (Display.MediaType == 2)
    {
        if (FLoadingScreenProPaths::Validate(Display.MediaPath, 2, Absolute, Error))
        {
            FLoadingScreenProPaths::Normalize(Display.MediaPath, Relative, Error);
            // UE 5.8 FVideoPlayer::OpenFile appends .mp4 after the streamer builds the directory.
            // Media Framework supports MOV at runtime, but this startup backend is MP4-only.
            if (FPaths::GetExtension(Relative).Equals(TEXT("mp4"), ESearchCase::IgnoreCase))
            {
                Attributes.MoviePaths.Add(FPaths::GetBaseFilename(Relative, false));
                bVideoRequested = true;
            }
            else
            {
                UE_LOG(LogLoadingScreenPro, Warning, TEXT("Windows MoviePlayer requires MP4 for blocking/startup video. MOV remains supported by runtime Media Framework; using fallback."));
                EffectiveDisplay.BackgroundColor = FLinearColor::Black;
                EffectiveDisplay.LoadingText = NSLOCTEXT("LoadingScreenPro", "Loading", "Loading...");
            }
        }
        else
        {
            UE_LOG(LogLoadingScreenPro, Warning, TEXT("%s Using fallback."), *Error);
            EffectiveDisplay.BackgroundColor = FLinearColor::Black;
            EffectiveDisplay.LoadingText = NSLOCTEXT("LoadingScreenPro", "Loading", "Loading...");
        }
    }
    Widget = SNew(SLoadingScreenProWidget).Display(EffectiveDisplay).MovieOverlay(!Attributes.MoviePaths.IsEmpty());
    Widget->SetVisibility(Display.bSkippable ? EVisibility::Visible : EVisibility::HitTestInvisible);
    Widget->SetSkipAction(FSimpleDelegate::CreateRaw(this, &FLoadingScreenProMoviePresenter::RequestSkip));
    Attributes.WidgetLoadingScreen = Widget;
    Timeout = Display.MaximumDisplayTime > 0 ? FMath::Max(Display.MaximumDisplayTime, Display.MinimumDisplayTime)
        : (!Display.bAutoComplete ? FMath::Max(60.f, Display.MinimumDisplayTime) : 0.f);
    // UE 5.8 only broadcasts OnMoviePlaybackTick from BlockingTick, not WaitForMovieToFinish.
    // Slate's game-thread pre-tick also runs inside WaitForMovieToFinish, making the safety timeout reliable.
    WorldLoadedHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddRaw(this, &FLoadingScreenProMoviePresenter::WorldLoaded);
    TickHandle = FSlateApplication::Get().OnPreTick().AddRaw(this, &FLoadingScreenProMoviePresenter::PlaybackTick);
    StartedHandle = GetMoviePlayer()->OnMoviePlaybackStarted().AddRaw(this, &FLoadingScreenProMoviePresenter::PlaybackStarted);
    GetMoviePlayer()->SetupLoadingScreen(Attributes);
    return true;
}

void FLoadingScreenProMoviePresenter::PlaybackStarted() { StartedAt = FPlatformTime::Seconds(); }
bool FLoadingScreenProMoviePresenter::Play()
{
    if (!GetMoviePlayer()) { return false; }
    if (GetMoviePlayer()->PlayMovie()) { return true; }
    if (!bVideoRequested) { return false; }
    // A supported container can still fail decoder initialization. Keep a Slate-only fallback.
    UE_LOG(LogLoadingScreenPro, Warning, TEXT("Movie decoder initialization failed; using the fallback loading screen."));
    FLoadingScreenProDisplay Fallback = PreparedDisplay;
    Fallback.MediaType = 0;
    Fallback.BackgroundColor = FLinearColor::Black;
    Fallback.LoadingText = NSLOCTEXT("LoadingScreenPro", "Loading", "Loading...");
    return Prepare(Fallback) && GetMoviePlayer()->PlayMovie();
}

void FLoadingScreenProMoviePresenter::WorldLoaded(UWorld* World) { bWorldLoaded = true; }
void FLoadingScreenProMoviePresenter::RequestSkip()
{
    if (IsInGameThread() && bWorldLoaded && StartedAt > 0 && GetMoviePlayer()
        && FPlatformTime::Seconds() - StartedAt >= PreparedDisplay.MinimumDisplayTime)
    {
        GetMoviePlayer()->StopMovie();
    }
}
void FLoadingScreenProMoviePresenter::PlaybackTick(float DeltaTime)
{
    if (IsInGameThread() && bWorldLoaded && PreparedDisplay.bSkippable && !bSkipFocusSet && Widget)
    {
        FSlateApplication::Get().SetKeyboardFocus(Widget);
        bSkipFocusSet = true;
    }
    if (IsInGameThread() && StartedAt > 0 && Timeout > 0 && GetMoviePlayer()
        && bWorldLoaded && FPlatformTime::Seconds() - StartedAt >= Timeout)
    {
        GetMoviePlayer()->StopMovie();
    }
}

void FLoadingScreenProMoviePresenter::Finish()
{
    if (GetMoviePlayer() && Widget.IsValid() && IsPlaying())
    {
        // StopMovie clears UE's timing origin, so automatic completion must wait directly.
        if (!PreparedDisplay.bAutoComplete) { GetMoviePlayer()->StopMovie(); }
        GetMoviePlayer()->WaitForMovieToFinish();
    }
    Release();
}

void FLoadingScreenProMoviePresenter::Release()
{
    FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(WorldLoadedHandle);
    WorldLoadedHandle.Reset();
    if (FSlateApplication::IsInitialized() && TickHandle.IsValid())
    {
        FSlateApplication::Get().OnPreTick().Remove(TickHandle);
    }
    if (GetMoviePlayer() && StartedHandle.IsValid())
    {
        GetMoviePlayer()->OnMoviePlaybackStarted().Remove(StartedHandle);
        if (Widget && !GetMoviePlayer()->IsMovieCurrentlyPlaying())
        {
            GetMoviePlayer()->SetupLoadingScreen(FLoadingScreenAttributes());
        }
    }
    TickHandle.Reset();
    StartedHandle.Reset();
    if (Widget) { Widget->SetSkipAction(FSimpleDelegate()); }
    Widget.Reset();
    StartedAt = 0;
}

bool FLoadingScreenProMoviePresenter::IsPlaying() const
{
    return Widget.IsValid() && GetMoviePlayer() && GetMoviePlayer()->IsMovieCurrentlyPlaying();
}






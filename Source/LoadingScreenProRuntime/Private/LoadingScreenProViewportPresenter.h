#pragma once
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/WeakObjectPtr.h"
#include "LoadingScreenProCore.h"
class UGameViewportClient;
class UMediaPlayer;
class UMediaSoundComponent;
class APlayerController;
class UMediaTexture;
class UFileMediaSource;
class FDeferredCleanupSlateBrush;
class SLoadingScreenProWidget;
class SWidget;
class FLoadingScreenProViewportPresenter
{
public:
    FLoadingScreenProViewportPresenter();
    ~FLoadingScreenProViewportPresenter();
    bool Show(UGameViewportClient* Viewport, const FLoadingScreenProDisplay& Display);
    void Hide();
    void Update();
    void SetSkipAction(FSimpleDelegate Action);
    bool HasDecodedMedia() const;
    void SetText(const FText& Text);
    void SetProgress(float Progress);
private:
    void CloseMedia();
    double VideoOpenedAt = 0;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TWeakPtr<SWidget> PreviousFocus;
    TSharedPtr<SLoadingScreenProWidget> Widget;
    TSharedPtr<FDeferredCleanupSlateBrush> MediaBrush;
    TStrongObjectPtr<UMediaPlayer> MediaPlayer;
    TStrongObjectPtr<UMediaTexture> MediaTexture;
    TStrongObjectPtr<UFileMediaSource> MediaSource;
    TStrongObjectPtr<UMediaSoundComponent> MediaSound;
    TWeakObjectPtr<APlayerController> InputController;
    bool bPreviousCursor = false;
    bool bReportedMediaError = false;
};




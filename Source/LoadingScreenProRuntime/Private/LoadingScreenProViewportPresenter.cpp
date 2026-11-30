#include "LoadingScreenProViewportPresenter.h"
#include "SLoadingScreenProWidget.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "MediaSoundComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "FileMediaSource.h"
#include "Slate/DeferredCleanupSlateBrush.h"
FLoadingScreenProViewportPresenter::FLoadingScreenProViewportPresenter() = default;
FLoadingScreenProViewportPresenter::~FLoadingScreenProViewportPresenter() { Hide(); }
bool FLoadingScreenProViewportPresenter::Show(UGameViewportClient* InViewport, const FLoadingScreenProDisplay& D)
{
    if (!InViewport || !InViewport->GetWorld() || !FSlateApplication::IsInitialized()) { return false; }
    Viewport = InViewport;
    Widget = SNew(SLoadingScreenProWidget).Display(D).MovieOverlay(false);
    if (D.MediaType == 2)
    {
        FString Absolute, Error;
        if (FLoadingScreenProPaths::Validate(D.MediaPath, 2, Absolute, Error))
        {
            MediaPlayer.Reset(NewObject<UMediaPlayer>());
            MediaTexture.Reset(NewObject<UMediaTexture>());
            MediaSource.Reset(NewObject<UFileMediaSource>());
            MediaTexture->SetMediaPlayer(MediaPlayer.Get());
            MediaTexture->UpdateResource();
            MediaPlayer->PlayOnOpen = true;
            MediaPlayer->SetLooping(D.bLoop);
            MediaSource->SetFilePath(Absolute);
            VideoOpenedAt = FPlatformTime::Seconds();
            const bool bOpened = MediaPlayer->OpenSource(MediaSource.Get());
            MediaBrush = FDeferredCleanupSlateBrush::CreateBrush(MediaTexture.Get());
            MediaSound.Reset(NewObject<UMediaSoundComponent>(InViewport->GetWorld()));
            MediaSound->SetMediaPlayer(MediaPlayer.Get());
            MediaSound->RegisterComponentWithWorld(InViewport->GetWorld());
            MediaSound->Start();
            if (!bOpened) { UE_LOG(LogLoadingScreenPro, Warning, TEXT("Video open failed: %s"), *D.MediaPath); Widget->UseFallback(); CloseMedia(); }
        }
        else { UE_LOG(LogLoadingScreenPro, Warning, TEXT("%s Using fallback."), *Error); Widget->UseFallback(); }
    }
    Widget->SetVisibility((D.bBlockInput || D.bSkippable) ? EVisibility::Visible : EVisibility::HitTestInvisible);
    InViewport->AddViewportWidgetContent(Widget.ToSharedRef(), 10000);
    if (D.bBlockInput)
    {
        InputController = InViewport->GetWorld()->GetFirstPlayerController();
        if (InputController.IsValid())
        {
            bPreviousCursor = InputController->bShowMouseCursor;
            InputController->bShowMouseCursor = false;
            InputController->SetIgnoreMoveInput(true);
            InputController->SetIgnoreLookInput(true);
        }
    }
    if (D.bBlockInput || D.bSkippable)
    {
        PreviousFocus = FSlateApplication::Get().GetKeyboardFocusedWidget();
        FSlateApplication::Get().SetKeyboardFocus(Widget);
    }
    return true;
}
void FLoadingScreenProViewportPresenter::Update()
{
    if (!Widget || !MediaPlayer) { return; }
    if ((MediaPlayer->HasError() || (!MediaPlayer->IsReady() && FPlatformTime::Seconds() - VideoOpenedAt > 10.0)) && !bReportedMediaError)
    {
        bReportedMediaError = true;
        Widget->UseFallback();
        CloseMedia();
        UE_LOG(LogLoadingScreenPro, Warning, TEXT("Runtime video decoder failed; retaining fallback screen."));
    }
    else if (MediaPlayer->IsReady() && MediaBrush)
    {
        const FIntPoint Size = MediaPlayer->GetVideoTrackDimensions(INDEX_NONE, INDEX_NONE);
        if (Size.X > 0 && Size.Y > 0) { Widget->SetMediaBrush(MediaBrush->GetSlateBrush(), FVector2D(Size)); }
    }
    Widget->Invalidate(EInvalidateWidgetReason::Paint);
}
void FLoadingScreenProViewportPresenter::Hide()
{
    if (Viewport.IsValid() && Widget) { Viewport->RemoveViewportWidgetContent(Widget.ToSharedRef()); }
    if (FSlateApplication::IsInitialized() && Widget && FSlateApplication::Get().GetKeyboardFocusedWidget() == Widget)
    {
        if (PreviousFocus.IsValid()) { FSlateApplication::Get().SetKeyboardFocus(PreviousFocus.Pin()); }
        else { FSlateApplication::Get().ClearKeyboardFocus(); }
    }
    if (Widget) { Widget->SetMediaBrush(nullptr, FVector2D::ZeroVector); }
    if (InputController.IsValid())
    {
        InputController->bShowMouseCursor = bPreviousCursor;
        InputController->SetIgnoreMoveInput(false);
        InputController->SetIgnoreLookInput(false);
        InputController.Reset();
    }
    CloseMedia();
    Widget.Reset(); MediaBrush.Reset(); MediaTexture.Reset(); MediaSource.Reset(); MediaPlayer.Reset();
    Viewport.Reset(); PreviousFocus.Reset();
}
void FLoadingScreenProViewportPresenter::SetText(const FText& Text) { if (Widget) { Widget->SetText(Text); } }
void FLoadingScreenProViewportPresenter::SetProgress(float Progress) { if (Widget) { Widget->SetProgress(Progress); } }


void FLoadingScreenProViewportPresenter::SetSkipAction(FSimpleDelegate Action) { if (Widget) { Widget->SetSkipAction(MoveTemp(Action)); } }
bool FLoadingScreenProViewportPresenter::HasDecodedMedia() const { return Widget && Widget->HasDecodedMedia(); }

void FLoadingScreenProViewportPresenter::CloseMedia()
{
    if (MediaSound) { MediaSound->Stop(); MediaSound->SetMediaPlayer(nullptr); MediaSound->DestroyComponent(); MediaSound.Reset(); }
    if (MediaPlayer) { MediaPlayer->Close(); }
    MediaBrush.Reset();
    MediaTexture.Reset();
    MediaSource.Reset();
    MediaPlayer.Reset();
}

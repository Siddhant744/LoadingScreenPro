#pragma once
#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"
#include "LoadingScreenProCore.h"
struct FSlateDynamicImageBrush;
class LOADINGSCREENPROPRELOAD_API SLoadingScreenProWidget : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SLoadingScreenProWidget) {}
        SLATE_ARGUMENT(FLoadingScreenProDisplay, Display)
        SLATE_ARGUMENT(bool, MovieOverlay)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args);
    void SetSkipAction(FSimpleDelegate Action);
    bool HasDecodedMedia() const;
    void UseFallback();
    void SetText(const FText& Text);
    void SetProgress(float Progress);
    void SetMediaBrush(const FSlateBrush* Brush, FVector2D Size);
    virtual FVector2D ComputeDesiredSize(float Scale) const override;
    virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect, FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
    virtual bool SupportsKeyboardFocus() const override;
    virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply OnAnalogValueChanged(const FGeometry& Geometry, const FAnalogInputEvent& Event) override;
private:
    bool LoadImage();
    FReply HandleInput();
    FSimpleDelegate SkipAction;
    FLoadingScreenProDisplay Display;
    TSharedPtr<FSlateDynamicImageBrush> ImageBrush;
    const FSlateBrush* MediaBrush = nullptr;
    FVector2D MediaSize = FVector2D(1920, 1080);
    float UserProgress = -1.f;
    bool bMovieOverlay = false;
};




#include "SLoadingScreenProWidget.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "IImageWrapperModule.h"
#include "IImageWrapper.h"
#include "ImageCore.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Misc/Guid.h"
#include "Modules/ModuleManager.h"
void SLoadingScreenProWidget::Construct(const FArguments& Args)
{
    Display = Args._Display;
    bMovieOverlay = Args._MovieOverlay;
    SetClipping(EWidgetClipping::ClipToBounds);
    ForceVolatile(true);
    if (Display.LoadingText.IsEmpty()) { Display.LoadingText = NSLOCTEXT("LoadingScreenPro", "Loading", "Loading..."); }
    if (Display.MediaType == 1 && !LoadImage())
    {
        Display.BackgroundColor = FLinearColor::Black;
        Display.LoadingText = NSLOCTEXT("LoadingScreenPro", "Loading", "Loading...");
    }
}
bool SLoadingScreenProWidget::LoadImage()
{
    FString Absolute, Error;
    if (!FLoadingScreenProPaths::Validate(Display.MediaPath, 1, Absolute, Error))
    {
        UE_LOG(LogLoadingScreenPro, Warning, TEXT("%s Using fallback."), *Error); return false;
    }
    if (IFileManager::Get().FileSize(*Absolute) > 64 * 1024 * 1024)
    {
        UE_LOG(LogLoadingScreenPro, Warning, TEXT("Image exceeds 64 MiB compressed limit. Using fallback.")); return false;
    }
    TArray<uint8> Bytes;
    FImage Image;
    IImageWrapperModule& Decoder = FModuleManager::LoadModuleChecked<IImageWrapperModule>("ImageWrapper");
    if (!FFileHelper::LoadFileToArray(Bytes, *Absolute)) { return false; }
    const EImageFormat Format = Decoder.DetectImageFormat(Bytes.GetData(), Bytes.Num());
    TSharedPtr<IImageWrapper> Wrapper = Format == EImageFormat::Invalid ? nullptr : Decoder.CreateImageWrapper(Format);
    if (!Wrapper || !Wrapper->SetCompressed(Bytes.GetData(), Bytes.Num()) || Wrapper->GetWidth() <= 0 || Wrapper->GetHeight() <= 0 || Wrapper->GetWidth() > 8192 || Wrapper->GetHeight() > 8192 || !Decoder.DecompressImage(Bytes.GetData(), Bytes.Num(), Image))
    {
        UE_LOG(LogLoadingScreenPro, Warning, TEXT("Could not decode %s. Using fallback."), *Display.MediaPath); return false;
    }
    if (Image.SizeX > 8192 || Image.SizeY > 8192 || Image.SizeX <= 0 || Image.SizeY <= 0 || Image.NumSlices != 1)
    {
        UE_LOG(LogLoadingScreenPro, Warning, TEXT("Image dimensions outside 1..8192. Using fallback.")); return false;
    }
    Image.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    TArray<uint8> Pixels;
    Pixels.Append(Image.RawData.GetData(), static_cast<int32>(Image.RawData.Num()));
    ImageBrush = FSlateDynamicImageBrush::CreateWithImageData(FName(*FGuid::NewGuid().ToString()), FVector2D(Image.SizeX, Image.SizeY), Pixels);
    return ImageBrush.IsValid();
}
FVector2D SLoadingScreenProWidget::ComputeDesiredSize(float Scale) const { return FVector2D(640, 360); }
void SLoadingScreenProWidget::SetText(const FText& Text) { Display.LoadingText = Text; Invalidate(EInvalidateWidgetReason::Paint); }
void SLoadingScreenProWidget::SetProgress(float Progress) { UserProgress = FMath::IsFinite(Progress) ? FMath::Clamp(Progress, 0.f, 1.f) : -1.f; Invalidate(EInvalidateWidgetReason::Paint); }
void SLoadingScreenProWidget::SetMediaBrush(const FSlateBrush* Brush, FVector2D Size) { MediaBrush = Brush; MediaSize = Size; Invalidate(EInvalidateWidgetReason::Paint); }
int32 SLoadingScreenProWidget::OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& CullingRect, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const
{
    const FVector2D Size = G.GetLocalSize();
    const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
    if (!bMovieOverlay) { FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(), White, ESlateDrawEffect::None, Display.BackgroundColor); }
    const FSlateBrush* Brush = ImageBrush.IsValid() ? ImageBrush.Get() : MediaBrush;
    if (Brush)
    {
        const FVector2D Source = ImageBrush.IsValid() ? FVector2D(ImageBrush->ImageSize) : MediaSize;
        FVector2D DrawSize = Source;
        if (Source.X > 0 && Source.Y > 0)
        {
            if (Display.ImageFit == 0) { DrawSize *= FMath::Min(Size.X / Source.X, Size.Y / Source.Y); }
            else if (Display.ImageFit == 1) { DrawSize *= FMath::Max(Size.X / Source.X, Size.Y / Source.Y); }
            else if (Display.ImageFit == 2) { DrawSize = Size; }
        }
        FVector2D Offset = (Size - DrawSize) * .5;
        if (Display.Alignment == 1) { Offset.Y = 0; }
        else if (Display.Alignment == 2) { Offset.Y = Size.Y - DrawSize.Y; }
        FSlateDrawElement::MakeBox(Out, Layer + 1, G.ToPaintGeometry(FVector2f(DrawSize), FSlateLayoutTransform(FVector2f(Offset))), Brush);
    }
    FSlateDrawElement::MakeText(Out, Layer + 2, G.ToPaintGeometry(FVector2f(Size), FSlateLayoutTransform(FVector2f(32, Size.Y - 70))), Display.LoadingText, FCoreStyle::GetDefaultFontStyle("Regular", 18), ESlateDrawEffect::None, FLinearColor::White);
    const double Time = FPlatformTime::Seconds();
    if (UserProgress >= 0 || Display.Indicator == 3)
    {
        const float Width = FMath::Clamp(static_cast<float>(Size.X) - 64.f, 0.f, 320.f);
        const float X = UserProgress >= 0 ? 32.f : 32.f + static_cast<float>((FMath::Sin(Time * 2) + 1) * .5) * (Width - 50.f);
        const float W = UserProgress >= 0 ? Width * UserProgress : 50.f;
        FSlateDrawElement::MakeBox(Out, Layer + 2, G.ToPaintGeometry(FVector2f(W, 4), FSlateLayoutTransform(FVector2f(X, Size.Y - 30))), White, ESlateDrawEffect::None, FLinearColor::White);
    }
    else if (Display.Indicator == 1 || Display.Indicator == 2)
    {
        const int32 Count = Display.Indicator == 1 ? 8 : 3;
        for (int32 I = 0; I < Count; ++I)
        {
            const double Angle = I * UE_DOUBLE_TWO_PI / Count;
            const FVector2f P = Display.Indicator == 1 ? FVector2f(Size.X - 48 + FMath::Cos(Angle) * 12, Size.Y - 48 + FMath::Sin(Angle) * 12) : FVector2f(Size.X - 80 + I * 16, Size.Y - 48);
            const float Alpha = .25f + .75f * static_cast<float>((FMath::Sin(Time * 5 - I) + 1) * .5);
            FSlateDrawElement::MakeBox(Out, Layer + 2, G.ToPaintGeometry(FVector2f(5, 5), FSlateLayoutTransform(P)), White, ESlateDrawEffect::None, FLinearColor(1, 1, 1, Alpha));
        }
    }
    return Layer + 2;
}
bool SLoadingScreenProWidget::SupportsKeyboardFocus() const { return Display.bBlockInput || Display.bSkippable; }
FReply SLoadingScreenProWidget::OnKeyDown(const FGeometry& G, const FKeyEvent& E) { return HandleInput(); }
FReply SLoadingScreenProWidget::OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E) { return HandleInput(); }
FReply SLoadingScreenProWidget::OnMouseButtonUp(const FGeometry& G, const FPointerEvent& E) { return HandleInput(); }
FReply SLoadingScreenProWidget::OnMouseWheel(const FGeometry& G, const FPointerEvent& E) { return HandleInput(); }
FReply SLoadingScreenProWidget::OnAnalogValueChanged(const FGeometry& G, const FAnalogInputEvent& E) { return Display.bBlockInput ? FReply::Handled() : FReply::Unhandled(); }



void SLoadingScreenProWidget::SetSkipAction(FSimpleDelegate Action) { SkipAction = MoveTemp(Action); }
bool SLoadingScreenProWidget::HasDecodedMedia() const { return ImageBrush.IsValid() || MediaBrush != nullptr; }
FReply SLoadingScreenProWidget::HandleInput()
{
    if (Display.bSkippable) { SkipAction.ExecuteIfBound(); }
    return Display.bBlockInput ? FReply::Handled() : FReply::Unhandled();
}

void SLoadingScreenProWidget::UseFallback()
{
    Display.BackgroundColor = FLinearColor::Black;
    Display.LoadingText = NSLOCTEXT("LoadingScreenPro", "Loading", "Loading...");
    MediaBrush = nullptr;
    Invalidate(EInvalidateWidgetReason::Paint);
}

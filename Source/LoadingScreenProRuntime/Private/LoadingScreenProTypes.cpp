#include "LoadingScreenProTypes.h"
FLoadingScreenProDisplay FLoadingScreenRequest::ToDisplay() const
{
    FLoadingScreenProDisplay D;
    D.MediaType = static_cast<int32>(MediaType);
    D.MediaPath = MediaPath;
    D.MinimumDisplayTime = FMath::IsFinite(MinimumDisplayTime) ? FMath::Clamp(MinimumDisplayTime, 0.f, 300.f) : 2.f;
    D.MaximumDisplayTime = FMath::IsFinite(MaximumDisplayTime) ? FMath::Max(0.f, MaximumDisplayTime) : 0.f;
    D.bLoop = bLoop; D.bSkippable = bSkippable; D.bBlockInput = bBlockInput;
    D.bWaitUntilLoadingCompletes = bWaitUntilLoadingCompletes;
    D.bAutoComplete = bAutoCompleteWhenLoadingCompletes;
    D.ImageFit = static_cast<int32>(ImageFitMode);
    D.Alignment = static_cast<int32>(Alignment);
    D.Indicator = static_cast<int32>(Indicator);
    D.BackgroundColor = BackgroundColor;
    D.LoadingText = LoadingText.IsEmpty() ? NSLOCTEXT("LoadingScreenPro", "Loading", "Loading...") : LoadingText;
    return D;
}

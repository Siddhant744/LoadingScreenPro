#pragma once
#include "CoreMinimal.h"
#include "LoadingScreenProCore.h"
#include "LoadingScreenProTypes.generated.h"
UENUM(BlueprintType)
enum class ELoadingScreenProMediaType : uint8 { None, Image, Video };
UENUM(BlueprintType)
enum class ELoadingScreenProImageFit : uint8 { Fit, Fill, Stretch, OriginalSize };
UENUM(BlueprintType)
enum class ELoadingScreenProAlignment : uint8 { Center, Top, Bottom };
UENUM(BlueprintType)
enum class ELoadingScreenProIndicator : uint8 { None, Spinner, ThreeDots, ProgressAnimation };
UENUM(BlueprintType)
enum class ELoadingScreenProState : uint8 { Idle, Preparing, Showing, Loading, WaitingForMinimumTime, Completing, Hiding };
/** Paths are relative to Content/Movies. Progress is supplied by the caller, never inferred. */
USTRUCT(BlueprintType)
struct LOADINGSCREENPRORUNTIME_API FLoadingScreenRequest
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Media")
    ELoadingScreenProMediaType MediaType = ELoadingScreenProMediaType::None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Media", meta=(ToolTip="Portable path relative to Content/Movies, including extension."))
    FString MediaPath;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Display", meta=(ClampMin="0", ClampMax="300", Units="s"))
    float MinimumDisplayTime = 2.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Display", meta=(ClampMin="0", Units="s", ToolTip="Zero disables timeout. Never interrupts an unsafe map load."))
    float MaximumDisplayTime = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Playback", meta=(DisplayName="Loop Video"))
    bool bLoop = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Playback")
    bool bSkippable = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Playback")
    bool bWaitUntilLoadingCompletes = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Playback")
    bool bAutoCompleteWhenLoadingCompletes = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Display")
    bool bBlockInput = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Display")
    ELoadingScreenProImageFit ImageFitMode = ELoadingScreenProImageFit::Fit;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Display")
    ELoadingScreenProAlignment Alignment = ELoadingScreenProAlignment::Center;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Display")
    ELoadingScreenProIndicator Indicator = ELoadingScreenProIndicator::Spinner;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Display")
    FLinearColor BackgroundColor = FLinearColor::Black;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Display")
    FText LoadingText;
    FLoadingScreenProDisplay ToDisplay() const;
};

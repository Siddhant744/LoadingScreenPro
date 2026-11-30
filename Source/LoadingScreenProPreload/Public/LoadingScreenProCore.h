#pragma once
#include "CoreMinimal.h"
LOADINGSCREENPROPRELOAD_API DECLARE_LOG_CATEGORY_EXTERN(LogLoadingScreenPro, Log, All);
/** Plain data for startup: no UObject construction. */
struct LOADINGSCREENPROPRELOAD_API FLoadingScreenProDisplay
{
    int32 MediaType = 0;
    FString MediaPath;
    float MinimumDisplayTime = 2.f;
    float MaximumDisplayTime = 0.f;
    bool bLoop = true;
    bool bSkippable = false;
    bool bWaitUntilLoadingCompletes = true;
    bool bAutoComplete = true;
    bool bBlockInput = true;
    int32 ImageFit = 0;
    int32 Alignment = 0;
    int32 Indicator = 1;
    FLinearColor BackgroundColor = FLinearColor::Black;
    FText LoadingText;
};
class FConfigFile;
class LOADINGSCREENPROPRELOAD_API FLoadingScreenProPaths
{
public:
    static FString MoviesDirectory();
    static bool Normalize(const FString& Input, FString& Relative, FString& Error);
    static bool Validate(const FString& Input, int32 MediaType, FString& Absolute, FString& Error);
    static bool IsSupported(const FString& Path, int32 MediaType);
    static bool ReadStartup(FLoadingScreenProDisplay& Out);
    static bool ReadStartupFromConfig(const FConfigFile& Config, FLoadingScreenProDisplay& Out);
private:
    static TMap<FString, FString> ParseRequestFields(const FString& Request);
    static int32 ParseEnum(const FString& Value, const TArray<FString>& Names, int32 DefaultValue);
};



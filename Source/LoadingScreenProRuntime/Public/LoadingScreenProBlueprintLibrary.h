#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Engine/LatentActionManager.h"
#include "LoadingScreenProTypes.h"
#include "LoadingScreenProBlueprintLibrary.generated.h"
class ULoadingScreenProSubsystem;
UCLASS()
class LOADINGSCREENPRORUNTIME_API ULoadingScreenProBlueprintLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    /** Shows a runtime overlay. Returns false if another screen is active or rendering is unavailable. */
    UFUNCTION(BlueprintCallable, Category="Loading Screen Pro", meta=(AutoCreateRefTerm="LoadingScreen", WorldContext="WorldContextObject"))
    static bool ShowLoadingScreen(const UObject* WorldContextObject, const FLoadingScreenRequest& LoadingScreen);
    /** Requests closure after minimum display time. An active loading operation retains ownership until safe. */
    UFUNCTION(BlueprintCallable, Category="Loading Screen Pro", meta=(WorldContext="WorldContextObject"))
    static void HideLoadingScreen(const UObject* WorldContextObject);
    UFUNCTION(BlueprintPure, Category="Loading Screen Pro", meta=(WorldContext="WorldContextObject", ToolTip="Whether this game instance owns an active loading screen."))
    static bool IsLoadingScreenVisible(const UObject* WorldContextObject);
    /** One-shot override consumed by this game instance's next map transition. */
    UFUNCTION(BlueprintCallable, Category="Loading Screen Pro", meta=(AutoCreateRefTerm="LoadingScreen", WorldContext="WorldContextObject"))
    static void SetNextLoadingScreen(const UObject* WorldContextObject, const FLoadingScreenRequest& LoadingScreen);
    /** Caller-supplied progress for nonblocking operations; does not measure OpenLevel progress. */
    UFUNCTION(BlueprintCallable, Category="Loading Screen Pro", meta=(WorldContext="WorldContextObject"))
    static void SetLoadingScreenProgress(const UObject* WorldContextObject, float Progress);
    /** Updates a nonblocking overlay; frozen during blocking MoviePlayer playback. */
    UFUNCTION(BlueprintCallable, Category="Loading Screen Pro", meta=(AutoCreateRefTerm="LoadingText", WorldContext="WorldContextObject"))
    static void SetLoadingScreenText(const UObject* WorldContextObject, const FText& LoadingText);
    /** Opens an existing /Game/... map. Include destination maps in the cook. Returns whether travel was requested. */
    UFUNCTION(BlueprintCallable, Category="Loading Screen Pro", meta=(AutoCreateRefTerm="LoadingScreen", WorldContext="WorldContextObject", AdvancedDisplay="bAbsolute,Options"))
    static bool OpenLevelWithLoadingScreen(const UObject* WorldContextObject, FName LevelName, const FLoadingScreenRequest& LoadingScreen, bool bAbsolute = true, const FString& Options = TEXT(""));
    /** Loads or unloads a sublevel already configured in the world. Completed fires after the screen closes. */
    UFUNCTION(BlueprintCallable, Category="Loading Screen Pro", meta=(AutoCreateRefTerm="LoadingScreen", WorldContext="WorldContextObject", Latent, LatentInfo="LatentInfo", AdvancedDisplay="bBlockOnLoad"))
    static void StreamLevelWithLoadingScreen(const UObject* WorldContextObject, FName LevelName, bool bShouldLoad, bool bMakeVisibleAfterLoad, bool bBlockOnLoad, const FLoadingScreenRequest& LoadingScreen, FLatentActionInfo LatentInfo, bool& Success);
    /** Runs a batch of sublevel requests. Duplicate or missing levels fail before any mutation. */
    UFUNCTION(BlueprintCallable, Category="Loading Screen Pro", meta=(AutoCreateRefTerm="LevelsToLoad,LevelsToUnload,LoadingScreen", WorldContext="WorldContextObject", Latent, LatentInfo="LatentInfo"))
    static void StreamLevelsWithLoadingScreen(const UObject* WorldContextObject, const TArray<FName>& LevelsToLoad, const TArray<FName>& LevelsToUnload, bool bMakeLoadedLevelsVisible, const FLoadingScreenRequest& LoadingScreen, FLatentActionInfo LatentInfo, bool& Success);
private:
    static void StartStreaming(const UObject* Context, const TArray<FName>& Load, const TArray<FName>& Unload, bool bVisible, bool bBlock, const FLoadingScreenRequest& Request, const FLatentActionInfo& Info, bool& Success);
    static ULoadingScreenProSubsystem* Resolve(const UObject* WorldContextObject);
};



#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "Engine/EngineBaseTypes.h"
#include "LoadingScreenProTypes.h"
#include "LoadingScreenProSubsystem.generated.h"
struct FWorldContext;
class FLoadingScreenProViewportPresenter;
class FLoadingScreenProMoviePresenter;
class FLoadingScreenProStreamingAction;
UCLASS()
class LOADINGSCREENPRORUNTIME_API ULoadingScreenProSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    bool OpenLevel(FName LevelName, const FLoadingScreenRequest& Request, bool bAbsolute, const FString& Options);
    bool Show(const FLoadingScreenRequest& Request);
    void Hide();
    uint64 BeginStreaming(const FLoadingScreenRequest& Request, bool bBlock);
    void EndStreaming(uint64 Lease);
    void AdoptStreamingCleanup(TSharedPtr<FLoadingScreenProStreamingAction> Cleanup);
    uint64 GetScreenGeneration() const;
    void SetNext(const FLoadingScreenRequest& Request);
    bool IsVisible() const;
    bool HasDecodedMedia() const;
    void SetProgress(float Progress);
    void SetText(const FText& Text);
    ELoadingScreenProState GetState() const;
private:
    void PreLoadMap(const FWorldContext& Context, const FString& MapName);
    void PostLoadMap(UWorld* World);
    void TravelFailed(UWorld* World, ETravelFailure::Type Type, const FString& Error);
    bool TickScreen(float DeltaTime);
    void Close();
    void WorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources);
    UPROPERTY(Transient)
    FLoadingScreenRequest ActiveRequest;
    ELoadingScreenProState State = ELoadingScreenProState::Idle;
    TSharedPtr<FLoadingScreenProViewportPresenter> Presenter;
    FTSTicker::FDelegateHandle TickerHandle;
    double StartedAt = 0;
    uint64 Generation = 0;
    TOptional<FLoadingScreenRequest> NextRequest;
    TSharedPtr<FLoadingScreenProMoviePresenter> MoviePresenter;
    FDelegateHandle PreMapHandle;
    FDelegateHandle PostMapHandle;
    FDelegateHandle TravelFailureHandle;
    FDelegateHandle WorldCleanupHandle;
    TWeakObjectPtr<UWorld> PresentationWorld;
    TSharedPtr<FLoadingScreenProStreamingAction> StreamingCleanup;
};





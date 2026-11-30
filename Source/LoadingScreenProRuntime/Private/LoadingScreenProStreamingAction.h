#pragma once
#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "LatentActions.h"
#include "Engine/LatentActionManager.h"
#include "LoadingScreenProTypes.h"
class ULevelStreaming;
class ULoadingScreenProSubsystem;
enum class ELoadingScreenProStreamPhase : uint8 { Pending, Restoring, WaitingForScreen };
struct FLoadingScreenProStreamTarget
{
    TWeakObjectPtr<ULevelStreaming> Level;
    bool bLoad = true;
    bool bVisible = true;
    bool bOriginalLoad = false;
    bool bOriginalVisible = false;
};
class FLoadingScreenProStreamingAction : public FPendingLatentAction
{
public:
    FLoadingScreenProStreamingAction(UWorld* World, ULoadingScreenProSubsystem* Subsystem, const TArray<FName>& Load, const TArray<FName>& Unload, bool bVisible, bool bBlock, const FLoadingScreenRequest& Request, const FLatentActionInfo& Info, bool& Success);
    virtual void UpdateOperation(FLatentResponse& Response) override;
    virtual void NotifyObjectDestroyed() override;
    virtual void NotifyActionAborted() override;
    bool TickCleanup();
private:
    void Complete(bool bSuccess);
    void RestoreOriginalRequests();
    TArray<FLoadingScreenProStreamTarget> Targets;
    TWeakObjectPtr<ULoadingScreenProSubsystem> Subsystem;
    TWeakObjectPtr<UWorld> World;
    FWeakObjectPtr Callback;
    FName ExecutionFunction;
    int32 OutputLink = 0;
    bool* SuccessOutput = nullptr;
    ELoadingScreenProStreamPhase Phase = ELoadingScreenProStreamPhase::Pending;
    bool bResult = false;
    uint64 Lease = 0;
    double StartedAt = 0;
    float Timeout = 0;
};

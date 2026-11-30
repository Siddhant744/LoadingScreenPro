#include "LoadingScreenProStreamingAction.h"
#include "LoadingScreenProSubsystem.h"
#include "Engine/World.h"
#include "Engine/LevelStreaming.h"
#include "Kismet/GameplayStatics.h"

FLoadingScreenProStreamingAction::FLoadingScreenProStreamingAction(UWorld* InWorld, ULoadingScreenProSubsystem* InSubsystem, const TArray<FName>& Load, const TArray<FName>& Unload, bool bVisible, bool bBlock, const FLoadingScreenRequest& Request, const FLatentActionInfo& Info, bool& Success)
    : Subsystem(InSubsystem), World(InWorld), Callback(Info.CallbackTarget), ExecutionFunction(Info.ExecutionFunction), OutputLink(Info.Linkage), SuccessOutput(&Success)
{
    Success = false;
    StartedAt = FPlatformTime::Seconds();
    Timeout = Request.ToDisplay().MaximumDisplayTime;
    TSet<ULevelStreaming*> SeenLevels;
    for (int32 Pass = 0; Pass < 2; ++Pass)
    {
        for (const FName Name : Pass == 0 ? Load : Unload)
        {
            ULevelStreaming* Level = Name.IsNone() ? nullptr : UGameplayStatics::GetStreamingLevel(InWorld, Name);
            if (!Level || SeenLevels.Contains(Level))
            {
                UE_LOG(LogLoadingScreenPro, Warning, TEXT("Streaming request rejected: missing or duplicate sublevel %s"), *Name.ToString());
                Phase = ELoadingScreenProStreamPhase::WaitingForScreen;
                return;
            }
            if (Level->IsStreamingStatePending())
            {
                UE_LOG(LogLoadingScreenPro, Warning, TEXT("Streaming request rejected: sublevel %s already has an unfinished operation."), *Name.ToString());
                Phase = ELoadingScreenProStreamPhase::WaitingForScreen;
                return;
            }
            SeenLevels.Add(Level);
            FLoadingScreenProStreamTarget& Target = Targets.AddDefaulted_GetRef();
            Target.Level = Level;
            Target.bLoad = Pass == 0;
            Target.bVisible = bVisible;
            Target.bOriginalLoad = Level->ShouldBeLoaded();
            Target.bOriginalVisible = Level->GetShouldBeVisibleFlag();
        }
    }
    if (Targets.IsEmpty())
    {
        bResult = true;
        Phase = ELoadingScreenProStreamPhase::WaitingForScreen;
        return;
    }
    Lease = InSubsystem->BeginStreaming(Request, bBlock);
    if (Lease == 0) { Phase = ELoadingScreenProStreamPhase::WaitingForScreen; return; }
    for (const FLoadingScreenProStreamTarget& Target : Targets)
    {
        Target.Level->SetShouldBeLoaded(Target.bLoad);
        Target.Level->SetShouldBeVisible(Target.bLoad && Target.bVisible);
    }
    if (bBlock)
    {
        InWorld->FlushLevelStreaming(EFlushLevelStreamingType::Full);
        bool bReady = true;
        for (const FLoadingScreenProStreamTarget& Target : Targets)
        {
            bReady &= Target.bLoad ? Target.Level->IsLevelLoaded() && Target.Level->IsLevelVisible() == Target.bVisible : !Target.Level->IsLevelLoaded();
        }
        if (!bReady)
        {
            RestoreOriginalRequests();
            InWorld->FlushLevelStreaming(EFlushLevelStreamingType::Full);
        }
        // MoviePlayer cannot remain active across an ordinary engine tick. Finish this blocking
        // presentation here; the latent continuation still resumes on the following world tick.
        Complete(bReady);
    }
}

void FLoadingScreenProStreamingAction::Complete(bool bSuccess)
{
    Phase = ELoadingScreenProStreamPhase::WaitingForScreen;
    bResult = bSuccess;
    if (Subsystem.IsValid() && Lease != 0) { Subsystem->EndStreaming(Lease); }
}

void FLoadingScreenProStreamingAction::RestoreOriginalRequests()
{
    Phase = ELoadingScreenProStreamPhase::Restoring;
    for (FLoadingScreenProStreamTarget& Target : Targets)
    {
        if (Target.Level.IsValid())
        {
            Target.bLoad = Target.bOriginalLoad;
            Target.bVisible = Target.bOriginalVisible;
            Target.Level->SetShouldBeLoaded(Target.bLoad);
            Target.Level->SetShouldBeVisible(Target.bVisible);
        }
    }
}

bool FLoadingScreenProStreamingAction::TickCleanup()
{
    if (Phase != ELoadingScreenProStreamPhase::WaitingForScreen)
    {
        if (!World.IsValid() || !Subsystem.IsValid() || Subsystem->GetWorld() != World.Get()
            || Subsystem->GetScreenGeneration() != Lease)
        {
            Complete(false);
        }
        else
        {
            if (Phase == ELoadingScreenProStreamPhase::Pending && Timeout > 0 && FPlatformTime::Seconds() - StartedAt >= Timeout)
            {
                UE_LOG(LogLoadingScreenPro, Warning, TEXT("Streaming timeout: restoring the previous level state before revealing the world."));
                RestoreOriginalRequests();
            }
            bool bFinished = true;
            for (const FLoadingScreenProStreamTarget& Target : Targets)
            {
                if (!Target.Level.IsValid()) { Complete(false); bFinished = false; break; }
                if (Target.Level->GetLevelStreamingState() == ELevelStreamingState::FailedToLoad && Target.bLoad)
                {
                    if (Phase == ELoadingScreenProStreamPhase::Pending) { RestoreOriginalRequests(); }
                    else { Complete(false); }
                    bFinished = false;
                    break;
                }
                const bool bReady = Target.bLoad
                    ? Target.Level->IsLevelLoaded() && Target.Level->IsLevelVisible() == Target.bVisible
                    : !Target.Level->IsLevelLoaded();
                bFinished &= bReady;
            }
            if (bFinished) { Complete(Phase == ELoadingScreenProStreamPhase::Pending); }
        }
    }
    const bool bClosed = Lease == 0 || !Subsystem.IsValid() || Subsystem->GetScreenGeneration() != Lease || !Subsystem->IsVisible();
    const bool bDone = Phase == ELoadingScreenProStreamPhase::WaitingForScreen && bClosed;
    return bDone;
}

void FLoadingScreenProStreamingAction::UpdateOperation(FLatentResponse& Response)
{
    const bool bDone = TickCleanup();
    if (bDone && Callback.IsValid() && SuccessOutput) { *SuccessOutput = bResult; }
    Response.FinishAndTriggerIf(bDone, ExecutionFunction, OutputLink, Callback);
}

void FLoadingScreenProStreamingAction::NotifyObjectDestroyed()
{
    SuccessOutput = nullptr;
    if (Lease != 0 && Phase != ELoadingScreenProStreamPhase::WaitingForScreen
        && World.IsValid() && !World->bIsTearingDown && !World->IsBeingCleanedUp()
        && Subsystem.IsValid() && Subsystem->GetWorld() == World.Get() && Subsystem->GetScreenGeneration() == Lease)
    {
        // The latent manager deletes this action immediately after notification. Transfer only
        // rollback tracking to the active screen's ticker; never retain the destroyed BP output.
        TSharedPtr<FLoadingScreenProStreamingAction> Cleanup(new FLoadingScreenProStreamingAction(*this));
        Cleanup->Callback.Reset();
        if (Cleanup->Phase == ELoadingScreenProStreamPhase::Pending) { Cleanup->RestoreOriginalRequests(); }
        Subsystem->AdoptStreamingCleanup(Cleanup);
    }
    else { Complete(false); }
}

void FLoadingScreenProStreamingAction::NotifyActionAborted() { NotifyObjectDestroyed(); }



#include "LoadingScreenProAuditTests.h"
#include "Tests/LoadingScreenProAuditCommand.h"
#include "LoadingScreenProBlueprintLibrary.h"
#include "LoadingScreenProSubsystem.h"
#include "LoadingScreenProSettings.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Engine/LevelStreaming.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/GarbageCollection.h"
#include "UObject/UObjectIterator.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "FileMediaSource.h"
#include "RenderingThread.h"
#include <limits>
#if WITH_DEV_AUTOMATION_TESTS
bool FLoadingScreenProAuditTest::RunTest(const FString& Parameters)
{
    AddCommand(new FLoadingScreenProAuditCommand(this));
    return true;
}
FLoadingScreenProAuditCommand::FLoadingScreenProAuditCommand(FAutomationTestBase* InTest)
    : Test(InTest), StartedAt(FPlatformTime::Seconds()) {}

TArray<UObject*> FLoadingScreenProAuditCommand::FindMediaObjects()
{
    TArray<UObject*> Objects;
    for (TObjectIterator<UMediaPlayer> It; It; ++It) { Objects.Add(*It); }
    for (TObjectIterator<UMediaTexture> It; It; ++It) { Objects.Add(*It); }
    for (TObjectIterator<UFileMediaSource> It; It; ++It) { Objects.Add(*It); }
    return Objects;
}

bool FLoadingScreenProAuditCommand::Update()
{
    UWorld* World = nullptr;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        if (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE) { World = Context.World(); break; }
    }
    if (!World || !World->GetGameInstance()) { Test->AddError(TEXT("Audit needs a running validation map.")); return true; }
    ULoadingScreenProSubsystem* S = World->GetGameInstance()->GetSubsystem<ULoadingScreenProSubsystem>();
    ULevelStreaming* Level = UGameplayStatics::GetStreamingLevel(World, TEXT("SubA"));
    if (!Level) { Test->AddError(TEXT("Audit requires SubA.")); return true; }
    const double Now = FPlatformTime::Seconds();
    if (Now - StartedAt > 180) { Test->AddError(TEXT("Audit watchdog exceeded.")); S->Hide(); return true; }
    FLoadingScreenRequest R; R.MinimumDisplayTime = .1f;
    FLatentActionInfo Info; Info.CallbackTarget = S; Info.UUID = 88000 + Index; Info.Linkage = INDEX_NONE;
    using BP = ULoadingScreenProBlueprintLibrary;
    if (Step == 0)
    {
        Test->TestFalse(TEXT("Null Show"), BP::ShowLoadingScreen(nullptr, R));
        BP::HideLoadingScreen(nullptr); BP::SetNextLoadingScreen(nullptr, R);
        BP::SetLoadingScreenProgress(nullptr, .5f); BP::SetLoadingScreenText(nullptr, FText::GetEmpty());
        Test->TestFalse(TEXT("Null IsVisible"), BP::IsLoadingScreenVisible(nullptr));
        Test->TestFalse(TEXT("Null OpenLevel"), BP::OpenLevelWithLoadingScreen(nullptr, NAME_None, R));
        BP::StreamLevelWithLoadingScreen(nullptr, NAME_None, true, true, false, R, Info, bSuccess);
        Test->TestFalse(TEXT("Null single stream"), bSuccess);
        BP::StreamLevelsWithLoadingScreen(nullptr, {}, {}, true, R, Info, bSuccess);
        Test->TestFalse(TEXT("Null batch stream"), bSuccess);
        BP::HideLoadingScreen(S); BP::HideLoadingScreen(S);
        Test->TestFalse(TEXT("Hide twice while idle"), BP::IsLoadingScreenVisible(S));
        Test->TestFalse(TEXT("Invalid OpenLevel"), BP::OpenLevelWithLoadingScreen(S, NAME_None, R));
        R.MinimumDisplayTime = std::numeric_limits<float>::quiet_NaN();
        R.MaximumDisplayTime = std::numeric_limits<float>::infinity();
        Test->TestEqual(TEXT("NaN minimum sanitized"), R.ToDisplay().MinimumDisplayTime, 2.f);
        Test->TestEqual(TEXT("Infinite maximum sanitized"), R.ToDisplay().MaximumDisplayTime, 0.f);
        Test->TestEqual(TEXT("Settings appear in Plugins"), GetDefault<ULoadingScreenProSettings>()->GetCategoryName(), FName(TEXT("Plugins")));
        Info.CallbackTarget = nullptr;
        BP::StreamLevelWithLoadingScreen(S, TEXT("SubA"), true, true, false, R, Info, bSuccess);
        Test->TestFalse(TEXT("Null callback rejected"), bSuccess);
        Info.CallbackTarget = S; Info.Linkage = 0; Info.ExecutionFunction = TEXT("DoesNotExist");
        BP::StreamLevelWithLoadingScreen(S, TEXT("SubA"), true, true, false, R, Info, bSuccess);
        Test->TestFalse(TEXT("Invalid continuation rejected"), bSuccess);
        Test->TestFalse(TEXT("Bad callbacks never open a screen"), S->IsVisible());
        Step = 1; Index = 0;
    }
    else if (Step == 1)
    {
        const float Times[] = {0.f, .1f, 1.f, 3.f, 10.f};
        if (Index == UE_ARRAY_COUNT(Times)) { Step = 3; Index = 0; return false; }
        R.MinimumDisplayTime = Times[Index];
        Test->TestTrue(TEXT("Timing Show"), BP::ShowLoadingScreen(S, R));
        BP::HideLoadingScreen(S); BP::HideLoadingScreen(S);
        ActionTime = Now; Step = 2;
    }
    else if (Step == 2)
    {
        const float Times[] = {0.f, .1f, 1.f, 3.f, 10.f};
        if (!S->IsVisible())
        {
            Test->TestTrue(*FString::Printf(TEXT("Minimum %.1fs honored"), Times[Index]), Now - ActionTime >= Times[Index] - .01);
            ++Index; Step = 1;
        }
    }
    else if (Step == 3)
    {
        if (Index == 6) { Step = 5; Index = 0; return false; }
        R.MediaType = Index % 2 ? ELoadingScreenProMediaType::Video : ELoadingScreenProMediaType::Image;
        R.MediaPath = Index % 2 ? TEXT("LoadingScreenProValidation/Fixture.mp4") : TEXT("LoadingScreenProValidation/Fixture.png");
        const TArray<UObject*> Before = FindMediaObjects();
        MediaObjects.Reset();
        Test->TestTrue(TEXT("Repeated image/video Show"), BP::ShowLoadingScreen(S, R));
        for (UObject* Object : FindMediaObjects()) { if (!Before.Contains(Object)) { MediaObjects.Add(Object); } }
        Test->TestFalse(TEXT("Repeated Show rejected"), BP::ShowLoadingScreen(S, R));
        BP::SetLoadingScreenProgress(S, std::numeric_limits<float>::quiet_NaN());
        BP::SetLoadingScreenProgress(S, .5f); BP::SetLoadingScreenText(S, FText::FromString(TEXT("Production audit")));
        CollectGarbage(RF_NoFlags);
        ActionTime = Now; bChecked = false; Step = 4;
    }
    else if (Step == 4)
    {
        if (!bChecked && Now - ActionTime > 2)
        {
            Test->TestTrue(TEXT("Image/video survives GC and repeated playback"), S->HasDecodedMedia());
            BP::HideLoadingScreen(S); bChecked = true;
        }
        if (bChecked && !S->IsVisible())
        {
            FlushRenderingCommands(); CollectGarbage(RF_NoFlags);
            for (const TWeakObjectPtr<UObject>& Object : MediaObjects) { Test->TestFalse(TEXT("Media UObject released after Hide and GC"), Object.IsValid()); }
            ++Index; Step = 3;
        }
    }
    else if (Step == 5)
    {
        if (Index == 12) { Step = 7; Index = 0; return false; }
        R.MediaType = Index % 2 ? ELoadingScreenProMediaType::Video : ELoadingScreenProMediaType::Image;
        R.MediaPath = Index % 2 ? TEXT("LoadingScreenProValidation/Fixture.mp4") : TEXT("LoadingScreenProValidation/Fixture.png");
        bSuccess = false;
        if (Index == 0) { BP::StreamLevelWithLoadingScreen(S, TEXT("InvalidLevel"), true, true, false, R, Info, bSuccess); }
        else if (Index == 1) { BP::StreamLevelWithLoadingScreen(S, NAME_None, true, true, false, R, Info, bSuccess); }
        else if (Index == 2) { BP::StreamLevelsWithLoadingScreen(S, {TEXT("SubA"), TEXT("SubA")}, {}, true, R, Info, bSuccess); }
        else if (Index == 3)
        {
            Level->SetShouldBeLoaded(true);
            BP::StreamLevelWithLoadingScreen(S, TEXT("SubA"), false, false, false, R, Info, bSuccess);
            Test->TestTrue(TEXT("Existing in-flight request is not overwritten"), Level->ShouldBeLoaded());
            Level->SetShouldBeLoaded(false);
        }
        else if (Index == 10) { BP::StreamLevelsWithLoadingScreen(S, {TEXT("SubA"), TEXT("SubB")}, {}, true, R, Info, bSuccess); }
        else if (Index == 11) { BP::StreamLevelsWithLoadingScreen(S, {}, {TEXT("SubA"), TEXT("SubB")}, true, R, Info, bSuccess); }
        else
        {
            const bool bLoad = Index == 4 || Index == 5 || Index == 6 || Index == 9;
            BP::StreamLevelWithLoadingScreen(S, TEXT("SubA"), bLoad, Index != 4, Index == 9, R, Info, bSuccess);
            // Same UUID must not allocate another latent action; a different UUID cannot take screen ownership.
            if (Index == 4)
            {
                BP::StreamLevelWithLoadingScreen(S, TEXT("SubA"), bLoad, false, false, R, Info, bSuccess);
                Test->TestEqual(TEXT("Duplicate UUID preserves one action"), World->GetLatentActionManager().GetNumActionsForObject(S), 1);
                FLatentActionInfo Other = Info; Other.UUID += 1000;
                bOtherSuccess = false;
                const uint64 Generation = S->GetScreenGeneration();
                BP::StreamLevelWithLoadingScreen(S, TEXT("SubB"), true, true, false, R, Other, bOtherSuccess);
                Test->TestEqual(TEXT("Concurrent request preserves ownership"), S->GetScreenGeneration(), Generation);
                BP::HideLoadingScreen(S);
                Test->TestEqual(TEXT("Hide cannot interrupt streaming"), S->GetState(), ELoadingScreenProState::Loading);
            }
        }
        Step = 6;
    }
    else if (Step == 6 && World->GetLatentActionManager().GetNumActionsForObject(S) == 0 && !S->IsVisible())
    {
        Test->TestEqual(*FString::Printf(TEXT("Streaming case %d result"), Index), bSuccess, Index >= 4);
        if (Index == 4) { Test->TestFalse(TEXT("Concurrent request rejected"), bOtherSuccess); Test->TestTrue(TEXT("Loaded but hidden completion"), Level->IsLevelLoaded() && !Level->IsLevelVisible()); }
        if (Index == 5 || Index == 6 || Index == 9) { Test->TestTrue(TEXT("Loaded visible completion"), Level->IsLevelLoaded() && Level->IsLevelVisible()); }
        if (Index == 7 || Index == 8 || Index == 11) { Test->TestFalse(TEXT("Unload completion"), Level->IsLevelLoaded()); }
        ++Index; Step = 5;
    }
    else if (Step == 7)
    {
        if (Index == 2) { CollectGarbage(RF_NoFlags); return true; }
        Callback.Reset(NewObject<UMediaPlayer>(S)); Info.CallbackTarget = Callback.Get();
        BP::StreamLevelWithLoadingScreen(S, TEXT("SubA"), true, true, false, R, Info, bSuccess);
        World->FlushLevelStreaming(EFlushLevelStreamingType::Full);
        Test->TestTrue(TEXT("Cancel fixture loaded"), Level->IsLevelVisible());
        if (Index == 0)
        {
            World->GetLatentActionManager().RemoveActionsForObject(Callback.Get());
            World->GetLatentActionManager().ProcessLatentActions(Callback.Get(), 0.f);
        }
        else
        {
            Callback.Reset(); CollectGarbage(RF_NoFlags);
            World->GetLatentActionManager().ProcessLatentActions(nullptr, 0.f);
        }
        Test->TestEqual(TEXT("Cancelled callback retains cover during rollback"), S->GetState(), ELoadingScreenProState::Loading);
        Test->TestFalse(TEXT("Cancellation restores requested unload"), Level->ShouldBeLoaded());
        Step = 8;
    }
    else if (Step == 8 && !S->IsVisible())
    {
        Test->TestFalse(TEXT("Cancelled operation fully restored before Hide"), Level->IsLevelLoaded());
        Callback.Reset(); ++Index; Step = 7;
    }
    return false;
}
bool FLoadingScreenProExitTest::RunTest(const FString& Parameters)
{
    AddCommand(new FLoadingScreenProExitCommand(this)); return true;
}
FLoadingScreenProExitCommand::FLoadingScreenProExitCommand(FAutomationTestBase* InTest, FSimpleDelegate InExitAction) : Test(InTest), RequestedAt(FPlatformTime::Seconds()), ExitAction(MoveTemp(InExitAction)) {}
bool FLoadingScreenProExitCommand::Update()
{
    UWorld* World = nullptr;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        if (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE) { World = Context.World(); break; }
    }
    if (!World || !World->GetGameInstance())
    {
        if (FPlatformTime::Seconds() - RequestedAt < 10) { return false; }
        Test->AddError(TEXT("Exit test requires a running game world.")); FPlatformMisc::RequestExit(false); return true;
    }
    ULoadingScreenProSubsystem* S = World->GetGameInstance()->GetSubsystem<ULoadingScreenProSubsystem>();
    if (StartedAt == 0)
    {
        FLoadingScreenRequest R; R.MediaType = ELoadingScreenProMediaType::Video;
        R.MediaPath = TEXT("LoadingScreenProValidation/Fixture.mp4");
        Test->TestTrue(TEXT("Show before exit"), S->Show(R)); StartedAt = FPlatformTime::Seconds(); return false;
    }
    if (FPlatformTime::Seconds() - StartedAt < 2) { return false; }
    Test->TestTrue(TEXT("Video is decoded at graceful exit"), S->HasDecodedMedia());
    UE_LOG(LogLoadingScreenPro, Log, TEXT("Audit: requesting graceful exit while video is visible."));
    if (ExitAction.IsBound()) { ExitAction.Execute(); }
    else { FPlatformMisc::RequestExit(false); }
    return true;
}
#endif

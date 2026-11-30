#include "LoadingScreenProRuntimeTests.h"
#include "Tests/LoadingScreenProScenarioCommand.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "LoadingScreenProSubsystem.h"
#include "LoadingScreenProBlueprintLibrary.h"
#include "LoadingScreenProSettings.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Engine/LevelStreaming.h"
#include "Kismet/GameplayStatics.h"
#if WITH_DEV_AUTOMATION_TESTS
bool FLoadingScreenProRuntimeTest::RunTest(const FString& Parameters)
{
    // Automation framework takes ownership of the latent command.
    AddCommand(new FLoadingScreenProScenarioCommand(this));
    return true;
}
FLoadingScreenProScenarioCommand::FLoadingScreenProScenarioCommand(FAutomationTestBase* InTest) : Test(InTest), TestStarted(FPlatformTime::Seconds()) {}
bool FLoadingScreenProScenarioCommand::Update()
{
    UWorld* World = nullptr;
    for (const FWorldContext& Context : GEngine->GetWorldContexts()) { if (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE) { World = Context.World(); break; } }
    if ((!World || !World->GetGameInstance()) && FPlatformTime::Seconds() - TestStarted < 10) { return false; }
    if (!World || !World->GetGameInstance()) { Test->AddError(TEXT("Run with -game and /Game/LoadingScreenProValidation/MapA.")); return true; }
    ULoadingScreenProSubsystem* S = World->GetGameInstance()->GetSubsystem<ULoadingScreenProSubsystem>();
    const double Now = FPlatformTime::Seconds();
    if (Now - TestStarted > 90) { S->Hide(); Test->AddError(TEXT("Scenario test exceeded 90 seconds.")); return true; }
    FLoadingScreenRequest R; R.MinimumDisplayTime = .3f;
    if (Step == 0)
    {
        S->Hide(); Test->TestFalse(TEXT("Hide while idle is safe"), S->IsVisible());
        Test->TestTrue(TEXT("Manual Show"), S->Show(R));
        Test->TestFalse(TEXT("Duplicate Show rejected"), S->Show(R));
        S->Hide(); Test->TestTrue(TEXT("Immediate Hide respects minimum"), S->IsVisible());
        LastAction = Now; ++Step;
    }
    else if (Step == 1 && Now - LastAction > .5)
    {
        Test->TestFalse(TEXT("Screen closes after minimum"), S->IsVisible());
        ++Step;
    }
    else if (Step == 2)
    {
        const TArray<FString> Media = { TEXT("Fixture.png"), TEXT("Fixture.jpg"), TEXT("Fixture.jpeg"), TEXT("Fixture.bmp"), TEXT("Fixture.mp4"), TEXT("Fixture.mov"), TEXT("Missing.png"), TEXT("Invalid.gif"), TEXT("UserImage.jpg"), TEXT("UserVideo.mp4") };
        if (MediaIndex >= Media.Num()) { Step = 4; return false; }
        bMediaCaptured = false;
        R.MediaPath = TEXT("LoadingScreenProValidation/") + Media[MediaIndex];
        R.MediaType = MediaIndex == 4 || MediaIndex == 5 || MediaIndex == 9 ? ELoadingScreenProMediaType::Video : ELoadingScreenProMediaType::Image;
        Test->TestTrue(*FString::Printf(TEXT("Show %s"), *R.MediaPath), S->Show(R));
        S->SetProgress(.4f); S->SetText(FText::FromString(TEXT("Validation in progress")));
        LastAction = Now; ++Step;
    }
    else if (Step == 3 && Now - LastAction > 1)
    {
        if (!bMediaCaptured)
        {
            Test->TestEqual(TEXT("Decoded media matches expected availability"), S->HasDecodedMedia(), MediaIndex < 6 || MediaIndex >= 8);
            const FString Directory = FPaths::ProjectSavedDir() / TEXT("LoadingScreenPro/Runtime");
            IFileManager::Get().MakeDirectory(*Directory, true);
            FScreenshotRequest::RequestScreenshot(Directory / FString::Printf(TEXT("Media%d.png"), MediaIndex), true, false);
            bMediaCaptured = true;
        }
        if (Now - LastAction < ((MediaIndex == 4 || MediaIndex == 5 || MediaIndex == 9) ? 3.0 : 1.5)) { return false; }
        S->Hide();
        LastAction = Now; Step = 30;
    }
    else if (Step == 30 && !S->IsVisible())
    {
        Test->TestFalse(TEXT("Media screen released"), S->IsVisible()); ++MediaIndex; Step = 2;
    }
    else if (Step == 4 || Step == 6 || Step == 8 || Step == 10)
    {
        FLatentActionInfo Info; Info.CallbackTarget = S; Info.UUID = 77000 + Step; Info.Linkage = INDEX_NONE;
        if (Step == 4 || Step == 6)
        {
            ULoadingScreenProBlueprintLibrary::StreamLevelWithLoadingScreen(S, TEXT("SubA"), Step == 4, true, Step == 4, R, Info, bStreamingSuccess);
        }
        else
        {
            TArray<FName> Names = { TEXT("SubA"), TEXT("SubB") }, Empty;
            ULoadingScreenProBlueprintLibrary::StreamLevelsWithLoadingScreen(S, Step == 8 ? Names : Empty, Step == 10 ? Names : Empty, true, R, Info, bStreamingSuccess);
        }
        LastAction = Now; ++Step;
    }
    else if ((Step == 5 || Step == 7 || Step == 9 || Step == 11) && Now - LastAction > .7 && !S->IsVisible())
    {
        Test->TestTrue(*FString::Printf(TEXT("Streaming operation %d completed successfully"), Step), bStreamingSuccess);
        ++Step;
    }
    else if (Step == 12)
    {
        Test->TestFalse(TEXT("Invalid map rejected"), S->OpenLevel(TEXT("/Game/DoesNotExist"), R, true, TEXT("")));
        Test->TestTrue(TEXT("Request Map B"), S->OpenLevel(TEXT("/Game/LoadingScreenProValidation/MapB"), R, true, TEXT("")));
        LastAction = Now; ++Step;
    }
    else if (Step == 13 && Now - LastAction > .7 && !S->IsVisible())
    {
        Test->TestTrue(TEXT("Arrived Map B"), World->GetMapName().EndsWith(TEXT("MapB")));
        S->SetNext(R);
        UGameplayStatics::OpenLevel(S, TEXT("/Game/LoadingScreenProValidation/MapA"));
        LastAction = Now; ++Step;
    }
    else if (Step == 14 && Now - LastAction > .7 && !S->IsVisible())
    {
        Test->TestTrue(TEXT("One-shot override Map A"), World->GetMapName().EndsWith(TEXT("MapA")));
        ULoadingScreenProSettings* Settings = GetMutableDefault<ULoadingScreenProSettings>();
        bOriginalAutomatic = Settings->bAutomaticallyShowDuringMapChanges;
        Settings->bAutomaticallyShowDuringMapChanges = true;
        UGameplayStatics::OpenLevel(S, TEXT("/Game/LoadingScreenProValidation/MapB"));
        LastAction = Now; ++Step;
    }
    else if (Step == 15 && Now - LastAction > 2.3 && !S->IsVisible())
    {
        Test->TestTrue(TEXT("Automatic transition Map B"), World->GetMapName().EndsWith(TEXT("MapB")));
        GetMutableDefault<ULoadingScreenProSettings>()->bAutomaticallyShowDuringMapChanges = bOriginalAutomatic;
        return true;
    }
    return false;
}
#endif









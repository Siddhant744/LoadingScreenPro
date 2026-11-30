#include "LoadingScreenProEditorTests.h"
#include "Editor.h"
#include "Tests/LoadingScreenProScenarioCommand.h"
#include "Tests/LoadingScreenProAuditCommand.h"
#include "Tests/AutomationEditorCommon.h"
#include "LoadingScreenProCore.h"
#include "LoadingScreenProTypes.h"
#include "SLoadingScreenProWidget.h"
#include "Misc/ConfigCacheIni.h"
#include "Framework/Docking/TabManager.h"
#include "Widgets/Docking/SDockTab.h"
#include "Framework/Application/SlateApplication.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Misc/Paths.h"
#if WITH_DEV_AUTOMATION_TESTS
bool FLoadingScreenProSettingsParityTest::RunTest(const FString& Parameters)
{
    const TCHAR* Section = TEXT("/Script/LoadingScreenProRuntime.LoadingScreenProSettings");
    FConfigFile Config;
    Config.SetBool(Section, TEXT("bEnableInitialScreen"), true);
    FLoadingScreenRequest Request;
    Request.MediaType = ELoadingScreenProMediaType::Video;
    Request.MediaPath = TEXT("Startup/space, (scene)/Movie.MP4");
    Request.MinimumDisplayTime = 4.5f;
    Request.MaximumDisplayTime = 12.f;
    Request.bLoop = false;
    Request.bSkippable = true;
    Request.bBlockInput = false;
    Request.bAutoCompleteWhenLoadingCompletes = false;
    Request.ImageFitMode = ELoadingScreenProImageFit::OriginalSize;
    Request.Alignment = ELoadingScreenProAlignment::Bottom;
    Request.Indicator = ELoadingScreenProIndicator::ThreeDots;
    Request.BackgroundColor = FLinearColor(.1f, .2f, .3f, 1.f);
    Request.LoadingText = NSLOCTEXT("LoadingScreenProTests", "Localized", "Preparing (scene), \"quoted\"... bLoop=True");
    FString Serialized;
    FLoadingScreenRequest::StaticStruct()->ExportText(Serialized, &Request, &Request, nullptr, PPF_None, nullptr);
    Config.SetString(Section, TEXT("InitialScreen"), *Serialized);
    FLoadingScreenProDisplay Display;
    TestTrue(TEXT("Settings alone enable preload, with no mirror"), FLoadingScreenProPaths::ReadStartupFromConfig(Config, Display));
    TestEqual(TEXT("Video type"), Display.MediaType, 2);
    TestEqual(TEXT("Quoted portable path"), Display.MediaPath, Request.MediaPath);
    TestEqual(TEXT("Minimum"), Display.MinimumDisplayTime, Request.MinimumDisplayTime);
    TestEqual(TEXT("Maximum"), Display.MaximumDisplayTime, Request.MaximumDisplayTime);
    TestFalse(TEXT("Loop value cannot be overridden by text content"), Display.bLoop);
    TestTrue(TEXT("Skippable"), Display.bSkippable);
    TestFalse(TEXT("Block input"), Display.bBlockInput);
    TestFalse(TEXT("Manual completion"), Display.bAutoComplete);
    TestEqual(TEXT("Original size"), Display.ImageFit, 3);
    TestEqual(TEXT("Bottom alignment"), Display.Alignment, 2);
    TestEqual(TEXT("Three dots"), Display.Indicator, 2);
    TestTrue(TEXT("Nested color"), Display.BackgroundColor.Equals(Request.BackgroundColor));
    TestEqual(TEXT("Localized text and escaped punctuation"), Display.LoadingText.ToString(), Request.LoadingText.ToString());
    Config.SetBool(TEXT("LoadingScreenPro.Startup"), TEXT("Enabled"), true);
    Config.SetString(TEXT("LoadingScreenPro.Startup"), TEXT("MediaType"), TEXT("1"));
    TestTrue(TEXT("Old mirror can coexist"), FLoadingScreenProPaths::ReadStartupFromConfig(Config, Display));
    TestEqual(TEXT("Current video replaces stale image mirror"), Display.MediaType, 2);
    Config.SetBool(Section, TEXT("bEnableInitialScreen"), false);
    TestFalse(TEXT("Disable overrides stale enabled mirror"), FLoadingScreenProPaths::ReadStartupFromConfig(Config, Display));
    return true;
}
bool FLoadingScreenProPathsTest::RunTest(const FString& Parameters)
{
    FString Relative, Error;
    TestTrue(TEXT("Normalize portable content path"), FLoadingScreenProPaths::Normalize(TEXT("Content/Movies/Startup/FILE.PNG"), Relative, Error));
    TestEqual(TEXT("Portable stored form"), Relative, FString(TEXT("Startup/FILE.PNG")));
    for (const FString Invalid : { FString(TEXT("../escape.png")), FString(TEXT("a/../../escape.png")), FString(TEXT("C:/machine/image.png")), FString(TEXT("//server/share.png")), FString(TEXT("")) })
    {
        TestFalse(*Invalid, FLoadingScreenProPaths::Normalize(Invalid, Relative, Error));
    }
    for (const FString Extension : { FString(TEXT("PNG")), FString(TEXT("JpG")), FString(TEXT("JPEG")), FString(TEXT("bmp")) }) { TestTrue(*Extension, FLoadingScreenProPaths::IsSupported(TEXT("fixture.") + Extension, 1)); }
    TestTrue(TEXT("MOV accepted"), FLoadingScreenProPaths::IsSupported(TEXT("fixture.MOV"), 2));
    TestTrue(TEXT("MP4 accepted"), FLoadingScreenProPaths::IsSupported(TEXT("fixture.MP4"), 2));
    TestFalse(TEXT("Video rejected for image"), FLoadingScreenProPaths::IsSupported(TEXT("fixture.mp4"), 1));
    TestFalse(TEXT("GIF rejected"), FLoadingScreenProPaths::IsSupported(TEXT("fixture.gif"), 1));
    FLoadingScreenRequest Request; Request.MinimumDisplayTime = -2;
    TestEqual(TEXT("Runtime minimum sanitized"), Request.ToDisplay().MinimumDisplayTime, 0.f);
    FLoadingScreenProDisplay Display; Display.bBlockInput = false; Display.bSkippable = true;
    TSharedRef<SLoadingScreenProWidget> Widget = SNew(SLoadingScreenProWidget).Display(Display).MovieOverlay(false);
    TestTrue(TEXT("Skip remains focusable without blocking gameplay"), Widget->SupportsKeyboardFocus());
    return true;
}
bool FLoadingScreenProDashboardTest::RunTest(const FString& Parameters)
{
    TSharedPtr<SDockTab> Tab = FGlobalTabmanager::Get()->TryInvokeTab(FName("LoadingScreenPro"));
    TestTrue(TEXT("Dashboard registered and opens"), Tab.IsValid());
    AddCommand(new FLoadingScreenProDashboardCaptureCommand(this));
    return true;
}
FLoadingScreenProDashboardCaptureCommand::FLoadingScreenProDashboardCaptureCommand(FAutomationTestBase* InTest)
    : Test(InTest), StartedAt(FPlatformTime::Seconds()) {}
bool FLoadingScreenProDashboardCaptureCommand::Update()
{
    if (FPlatformTime::Seconds() - StartedAt < 1) { return false; }
    TSharedPtr<SDockTab> Tab = FGlobalTabmanager::Get()->FindExistingLiveTab(FName("LoadingScreenPro"));
    if (Tab && FSlateApplication::IsInitialized())
    {
        FSlateApplication::Get().Tick();
        TArray<FColor> Pixels; FIntVector Size;
        if (FSlateApplication::Get().TakeScreenshot(Tab->GetContent(), Pixels, Size))
        {
            Test->TestTrue(TEXT("Dashboard capture has useful dimensions"), Size.X >= 640 && Size.Y >= 400);
            FImageView View(Pixels.GetData(), Size.X, Size.Y);
            Test->TestTrue(TEXT("Dashboard capture saved"), FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir() / TEXT("LoadingScreenProDashboard.png")), View));
        }
        else { Test->AddWarning(TEXT("Slate screenshot unavailable on this rendering backend.")); }
    }
    return true;
}
bool FLoadingScreenProPIETest::RunTest(const FString& Parameters)
{
    AddCommand(new FEditorLoadMap(TEXT("/Game/LoadingScreenProValidation/MapA")));
    AddCommand(new FStartPIECommand(false));
    AddCommand(new FLoadingScreenProScenarioCommand(this));
    AddCommand(new FLoadingScreenProAuditCommand(this));
    AddCommand(new FEndPlayMapCommand());
    return true;
}
bool FLoadingScreenProEditorExitTest::RunTest(const FString& Parameters)
{
    AddCommand(new FEditorLoadMap(TEXT("/Game/LoadingScreenProValidation/MapA")));
    AddCommand(new FStartPIECommand(false));
    AddCommand(new FLoadingScreenProExitCommand(this, FSimpleDelegate::CreateLambda([] { GEditor->CloseEditor(); })));
    return true;
}
#endif






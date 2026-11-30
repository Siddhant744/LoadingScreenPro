#pragma once
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadingScreenProEditorExitTest, "LoadingScreenPro.QA.EditorExitWhileVisible", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadingScreenProSettingsParityTest, "LoadingScreenPro.Core.SettingsParity", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadingScreenProPathsTest, "LoadingScreenPro.Core.PortablePaths", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadingScreenProDashboardTest, "LoadingScreenPro.Editor.Dashboard", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadingScreenProPIETest, "LoadingScreenPro.Editor.PIEScenarios", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
class FLoadingScreenProDashboardCaptureCommand : public IAutomationLatentCommand
{
public:
    explicit FLoadingScreenProDashboardCaptureCommand(FAutomationTestBase* InTest);
    virtual bool Update() override;
private:
    FAutomationTestBase* Test;
    double StartedAt;
};
#endif




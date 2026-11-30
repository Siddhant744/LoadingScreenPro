#pragma once
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadingScreenProAuditTest, "LoadingScreenPro.Runtime.ProductionAudit", EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadingScreenProExitTest, "LoadingScreenPro.QA.ExitWhileVisible", EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
#endif

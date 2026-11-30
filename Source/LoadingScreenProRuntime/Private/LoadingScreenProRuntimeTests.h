#pragma once
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadingScreenProRuntimeTest, "LoadingScreenPro.Runtime.Scenarios", EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
#endif

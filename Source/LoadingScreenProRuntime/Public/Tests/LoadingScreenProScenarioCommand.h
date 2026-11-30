#pragma once
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
class LOADINGSCREENPRORUNTIME_API FLoadingScreenProScenarioCommand : public IAutomationLatentCommand
{
public:
    explicit FLoadingScreenProScenarioCommand(FAutomationTestBase* InTest);
    virtual bool Update() override;
private:
    FAutomationTestBase* Test;
    int32 Step = 0;
    int32 MediaIndex = 0;
    double LastAction = 0;
    double TestStarted = 0;
    bool bOriginalAutomatic = false;
    bool bStreamingSuccess = false;
    bool bMediaCaptured = false;
};
#endif



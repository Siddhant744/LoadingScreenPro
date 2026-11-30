#pragma once
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_DEV_AUTOMATION_TESTS
class LOADINGSCREENPRORUNTIME_API FLoadingScreenProAuditCommand : public IAutomationLatentCommand
{
public:
    explicit FLoadingScreenProAuditCommand(FAutomationTestBase* InTest);
    virtual bool Update() override;
private:
    FAutomationTestBase* Test;
    int32 Step = 0;
    int32 Index = 0;
    double StartedAt = 0;
    double ActionTime = 0;
    bool bSuccess = false;
    bool bOtherSuccess = false;
    TArray<TWeakObjectPtr<UObject>> MediaObjects;
    static TArray<UObject*> FindMediaObjects();
    bool bChecked = false;
    TStrongObjectPtr<UObject> Callback;
};
class LOADINGSCREENPRORUNTIME_API FLoadingScreenProExitCommand : public IAutomationLatentCommand
{
public:
    explicit FLoadingScreenProExitCommand(FAutomationTestBase* InTest, FSimpleDelegate InExitAction = FSimpleDelegate());
    virtual bool Update() override;
private:
    FAutomationTestBase* Test;
    double StartedAt = 0;
    double RequestedAt = 0;
    FSimpleDelegate ExitAction;
};
#endif

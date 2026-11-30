#pragma once
#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LoadingScreenProTypes.h"
#include "LoadingScreenProSettings.generated.h"
UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Loading Screen Pro"))
class LOADINGSCREENPRORUNTIME_API ULoadingScreenProSettings : public UDeveloperSettings
{
    GENERATED_BODY()
public:
    UPROPERTY(Config, EditAnywhere, Category="Initial Screen")
    bool bEnableInitialScreen = false;
    UPROPERTY(Config, EditAnywhere, Category="Initial Screen", meta=(ShowOnlyInnerProperties))
    FLoadingScreenRequest InitialScreen;
    UPROPERTY(Config, EditAnywhere, Category="Map Transitions")
    bool bAutomaticallyShowDuringMapChanges = false;
    UPROPERTY(Config, EditAnywhere, Category="Map Transitions")
    FLoadingScreenRequest TransitionScreen;
    virtual FName GetCategoryName() const override;
    bool SavePortableSettings(FString& Error);
};

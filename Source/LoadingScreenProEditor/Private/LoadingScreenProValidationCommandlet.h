#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "LoadingScreenProValidationCommandlet.generated.h"
/** Explicit opt-in fixture generation. Never runs during ordinary editor startup or cooking. */
UCLASS()
class ULoadingScreenProValidationCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    ULoadingScreenProValidationCommandlet();
    virtual int32 Main(const FString& Params) override;
private:
    bool CreateMap(const FString& Name, bool bAddStreaming);
};

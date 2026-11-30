#include "LoadingScreenProValidationCommandlet.h"
#include "Engine/World.h"
#include "Engine/LevelStreamingDynamic.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#include "HAL/FileManager.h"
ULoadingScreenProValidationCommandlet::ULoadingScreenProValidationCommandlet()
{
    IsClient = false; IsServer = false; IsEditor = true; LogToConsole = true;
}
bool ULoadingScreenProValidationCommandlet::CreateMap(const FString& Name, bool bAddStreaming)
{
    const FString PackageName = TEXT("/Game/LoadingScreenProValidation/") + Name;
    if (FPackageName::DoesPackageExist(PackageName)) { return true; }
    UPackage* Package = CreatePackage(*PackageName);
    UWorld* World = UWorld::CreateWorld(EWorldType::Editor, false, FName(*Name), Package);
    if (bAddStreaming)
    {
        for (const FString SubName : { FString(TEXT("SubA")), FString(TEXT("SubB")) })
        {
            ULevelStreamingDynamic* Streaming = NewObject<ULevelStreamingDynamic>(World, NAME_None, RF_Transactional);
            Streaming->SetWorldAssetByPackageName(FName(*(TEXT("/Game/LoadingScreenProValidation/") + SubName)));
            Streaming->SetShouldBeLoaded(false); Streaming->SetShouldBeVisible(false);
            World->AddStreamingLevel(Streaming);
        }
    }
    World->SetFlags(RF_Public | RF_Standalone);
    const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetMapPackageExtension());
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Filename), true);
    FSavePackageArgs Args; Args.TopLevelFlags = RF_Public | RF_Standalone; Args.SaveFlags = SAVE_NoError;
    const bool bSaved = UPackage::SavePackage(Package, World, *Filename, Args);
    World->DestroyWorld(false);
    return bSaved;
}
int32 ULoadingScreenProValidationCommandlet::Main(const FString& Params)
{
    return CreateMap(TEXT("SubA"), false) && CreateMap(TEXT("SubB"), false) && CreateMap(TEXT("MapA"), true) && CreateMap(TEXT("MapB"), true) ? 0 : 1;
}


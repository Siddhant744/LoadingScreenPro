#include "LoadingScreenProPackaging.h"
#include "LoadingScreenProSettings.h"
#include "Settings/ProjectPackagingSettings.h"
#include "Interfaces/IPluginManager.h"
#include "HAL/FileManager.h"
#include "Misc/MessageDialog.h"
#include "Misc/Paths.h"
#include "Misc/ConfigCacheIni.h"
bool FLoadingScreenProPackaging::IsMoviesStaged()
{
    for (const FDirectoryPath& Directory : GetDefault<UProjectPackagingSettings>()->DirectoriesToAlwaysStageAsNonUFS)
    {
        FString Path = Directory.Path;
        FPaths::NormalizeDirectoryName(Path);
        if (Path.Equals(TEXT("Movies"), ESearchCase::IgnoreCase)) { return true; }
    }
    return false;
}
FString FLoadingScreenProPackaging::Validate(bool& bHasErrors, bool& bHasWarnings)
{
    bHasErrors = false; bHasWarnings = false;
    TArray<FString> Lines;
    const ULoadingScreenProSettings* Settings = GetDefault<ULoadingScreenProSettings>();
    Lines.Add(Settings->bEnableInitialScreen ? TEXT("Initial screen: enabled") : TEXT("Initial screen: disabled (no startup screen requested)"));
    const bool bMoviesFound = IFileManager::Get().DirectoryExists(*FLoadingScreenProPaths::MoviesDirectory());
    Lines.Add(bMoviesFound ? TEXT("Movies directory: found") : TEXT("Movies directory: missing"));
    for (const FLoadingScreenRequest* Request : { &Settings->InitialScreen, &Settings->TransitionScreen })
    {
        if (Request->MediaType == ELoadingScreenProMediaType::None) { Lines.Add(TEXT("Media: built-in fallback; no external file required")); continue; }
        FString Absolute, Error;
        if (!FLoadingScreenProPaths::Validate(Request->MediaPath, static_cast<int32>(Request->MediaType), Absolute, Error)) { bHasErrors = true; Lines.Add(Error); }
        else { Lines.Add(TEXT("Media: exists, supported extension, portable path: ") + Request->MediaPath); }
        if (FPaths::GetExtension(Request->MediaPath).Equals(TEXT("mov"), ESearchCase::IgnoreCase))
        {
            bHasWarnings = true; Lines.Add(TEXT("MOV accepted for runtime Media Framework. UE 5.8 Windows startup/blocking MoviePlayer requires MP4; MOV uses a fallback there. MP4 using H.264 is recommended for the widest Unreal Engine platform compatibility."));
        }
    }
    bool bAllStaged = true;
    for (const FLoadingScreenRequest* Request : { &Settings->InitialScreen, &Settings->TransitionScreen })
    {
        if (Request->MediaType != ELoadingScreenProMediaType::None && !IsMediaStaged(Request->MediaPath, Request->MediaType == ELoadingScreenProMediaType::Image))
        {
            bAllStaged = false;
        }
        if (!Request->bWaitUntilLoadingCompletes)
        {
            bHasWarnings = true;
            Lines.Add(TEXT("Blocking startup/travel always waits for a safe world; disabling Wait Until Loading Completes cannot bypass this engine safety boundary."));
        }
    }
    if (bAllStaged) { Lines.Add(TEXT("Packaging: configured for the selected media. Pak and IoStore settings are preserved.")); }
    else { bHasWarnings = true; Lines.Add(TEXT("Packaging: selected media is not covered by staging rules. Review Fix Packaging Settings.")); }
    for (const FString Name : { FString(TEXT("WindowsMoviePlayer")), FString(TEXT("WmfMedia")) })
    {
        const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(Name);
        if (!Plugin || !Plugin->IsEnabled()) { bHasErrors = true; Lines.Add(Name + TEXT(" is disabled or missing. Enable it in Plugins for Windows video.")); }
        else { Lines.Add(Name + TEXT(": enabled")); }
    }
    const TSharedPtr<IPlugin> Conflicting = IPluginManager::Get().FindPlugin(TEXT("PreLoadScreenMoviePlayer"));
    if (Conflicting && Conflicting->IsEnabled()) { bHasWarnings = true; Lines.Add(TEXT("PreLoadScreenMoviePlayer is enabled and can take startup ownership. Disable competing loading screen plugins.")); }
    Lines.Add(bHasErrors ? TEXT("Startup screen: problems detected; fallback will be used for invalid media.") : bHasWarnings ? TEXT("Startup screen: review warnings and verify the packaged executable.") : TEXT("Startup screen: configuration ready; packaged playback still requires testing."));
    return FString::Join(Lines, TEXT("\n"));
}
bool FLoadingScreenProPackaging::Fix(FString& Result)
{
    if (IsMoviesStaged()) { Result = TEXT("Movies is already explicitly staged."); return true; }
    const FText Proposal = NSLOCTEXT("LoadingScreenPro","FixProposal","Add Movies to Project Settings > Packaging > Additional Non-Asset Directories To Copy.\n\nAll files in Content/Movies will be copied as loose files next to the package, including raw images and videos. Existing Pak, IoStore, movie exclusion and other directory settings will be preserved.\n\nApply this change to Config/DefaultGame.ini?");
    if (FMessageDialog::Open(EAppMsgType::YesNo, Proposal) != EAppReturnType::Yes) { Result = TEXT("Packaging change cancelled."); return false; }
    UProjectPackagingSettings* Settings = GetMutableDefault<UProjectPackagingSettings>();
    FDirectoryPath Entry; Entry.Path = TEXT("Movies");
    Settings->DirectoriesToAlwaysStageAsNonUFS.Add(Entry);
    if (!Settings->TryUpdateDefaultConfigFile())
    {
        Settings->DirectoriesToAlwaysStageAsNonUFS.Pop();
        Result = TEXT("Could not save packaging settings. Check source control/write permissions."); return false;
    }
    Result = TEXT("Saved Movies to Additional Non-Asset Directories To Copy."); return true;
}


bool FLoadingScreenProPackaging::DirectoryContainsMedia(const FString& Directory, const FString& RelativePath)
{
    FString Folder = Directory;
    FPaths::NormalizeDirectoryName(Folder);
    const FString Media = TEXT("Movies/") + RelativePath;
    return !Folder.IsEmpty() && FPaths::IsRelative(Folder) && (Media.StartsWith(Folder + TEXT("/"), ESearchCase::IgnoreCase));
}
bool FLoadingScreenProPackaging::IsMediaStaged(const FString& Path, bool bImage)
{
    FString Relative, Error;
    if (!FLoadingScreenProPaths::Normalize(Path, Relative, Error)) { return false; }
    const UProjectPackagingSettings* Settings = GetDefault<UProjectPackagingSettings>();
    for (const FDirectoryPath& Directory : Settings->DirectoriesToAlwaysStageAsNonUFS)
    {
        if (DirectoryContainsMedia(Directory.Path, Relative)) { return true; }
    }
    if (bImage)
    {
        for (const FDirectoryPath& Directory : Settings->DirectoriesToAlwaysStageAsUFS)
        {
            if (DirectoryContainsMedia(Directory.Path, Relative)) { return true; }
        }
    }
    const FString Stem = FPaths::GetBaseFilename(Relative);
    if (!Settings->bSkipMovies)
    {
        TArray<FString> Denied;
        GConfig->GetArray(TEXT("/Script/UnrealEd.ProjectPackagingSettings"), TEXT("MovieDenyList"), Denied, GGameIni);
        FString FirstStem, Remainder;
        const FString Filename = FPaths::GetCleanFilename(Relative);
        if (!Filename.Split(TEXT("."), &FirstStem, &Remainder)) { FirstStem = Filename; }
        return !Denied.Contains(FirstStem);
    }
    for (const FString& Movie : Settings->NonUFSMovies) { if (!Movie.IsEmpty() && Stem.Contains(Movie)) { return true; } }
    if (bImage) { for (const FString& Movie : Settings->UFSMovies) { if (!Movie.IsEmpty() && Stem.Contains(Movie)) { return true; } } }
    return false;
}


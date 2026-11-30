#include "LoadingScreenProSettings.h"
bool ULoadingScreenProSettings::SavePortableSettings(FString& Error)
{
    for (FLoadingScreenRequest* Request : { &InitialScreen, &TransitionScreen })
    {
        if (Request->MediaPath.IsEmpty()) { continue; }
        FString Relative;
        if (!FLoadingScreenProPaths::Normalize(Request->MediaPath, Relative, Error)) { return false; }
        Request->MediaPath = Relative;
    }
    if (!TryUpdateDefaultConfigFile()) { Error = TEXT("Could not save DefaultGame.ini. Check write permissions/source control."); return false; }
    return true;
}


FName ULoadingScreenProSettings::GetCategoryName() const { return TEXT("Plugins"); }

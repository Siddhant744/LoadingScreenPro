#pragma once
#include "CoreMinimal.h"
class FLoadingScreenProPackaging
{
public:
    static bool IsMoviesStaged();
    static bool IsMediaStaged(const FString& RelativePath, bool bImage);
    static FString Validate(bool& bHasErrors, bool& bHasWarnings);
    static bool Fix(FString& Result);
private:
    static bool DirectoryContainsMedia(const FString& Directory, const FString& RelativePath);
};

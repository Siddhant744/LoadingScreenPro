#include "LoadingScreenProBlueprintLibrary.h"
#include "LoadingScreenProSubsystem.h"
#include "LoadingScreenProStreamingAction.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
ULoadingScreenProSubsystem* ULoadingScreenProBlueprintLibrary::Resolve(const UObject* Context)
{
    if (!IsInGameThread() || !IsValid(Context)) { return nullptr; }
    UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(Context, EGetWorldErrorMode::ReturnNull) : nullptr;
    return IsValid(World) && World->IsGameWorld() && !World->bIsTearingDown && !World->IsBeingCleanedUp() && IsValid(World->GetGameInstance()) ? World->GetGameInstance()->GetSubsystem<ULoadingScreenProSubsystem>() : nullptr;
}
bool ULoadingScreenProBlueprintLibrary::ShowLoadingScreen(const UObject* C, const FLoadingScreenRequest& R) { ULoadingScreenProSubsystem* S = Resolve(C); return S && S->Show(R); }
void ULoadingScreenProBlueprintLibrary::HideLoadingScreen(const UObject* C) { if (ULoadingScreenProSubsystem* S = Resolve(C)) { S->Hide(); } }
bool ULoadingScreenProBlueprintLibrary::IsLoadingScreenVisible(const UObject* C) { ULoadingScreenProSubsystem* S = Resolve(C); return S && S->IsVisible(); }
void ULoadingScreenProBlueprintLibrary::SetNextLoadingScreen(const UObject* C, const FLoadingScreenRequest& R) { if (ULoadingScreenProSubsystem* S = Resolve(C)) { S->SetNext(R); } }
void ULoadingScreenProBlueprintLibrary::SetLoadingScreenProgress(const UObject* C, float P) { if (ULoadingScreenProSubsystem* S = Resolve(C)) { S->SetProgress(P); } }
void ULoadingScreenProBlueprintLibrary::SetLoadingScreenText(const UObject* C, const FText& T) { if (ULoadingScreenProSubsystem* S = Resolve(C)) { S->SetText(T); } }

bool ULoadingScreenProBlueprintLibrary::OpenLevelWithLoadingScreen(const UObject* C, FName N, const FLoadingScreenRequest& R, bool A, const FString& O) { ULoadingScreenProSubsystem* S = Resolve(C); return S && S->OpenLevel(N, R, A, O); }

void ULoadingScreenProBlueprintLibrary::StartStreaming(const UObject* C, const TArray<FName>& L, const TArray<FName>& U, bool V, bool B, const FLoadingScreenRequest& R, const FLatentActionInfo& I, bool& Success)
{
    ULoadingScreenProSubsystem* S = Resolve(C);
    Success = false;
    if (!S || !IsValid(I.CallbackTarget))
    {
        UE_LOG(LogLoadingScreenPro, Warning, TEXT("Streaming requires a live game world and callback target.")); return;
    }
    UWorld* CallbackWorld = I.CallbackTarget->GetWorld();
    if ((CallbackWorld && CallbackWorld != S->GetWorld())
        || (I.Linkage != INDEX_NONE && (I.ExecutionFunction.IsNone() || !I.CallbackTarget->FindFunction(I.ExecutionFunction))))
    {
        UE_LOG(LogLoadingScreenPro, Warning, TEXT("Streaming callback belongs to another world or has no valid continuation.")); return;
    }
    FLatentActionManager& Manager = S->GetWorld()->GetLatentActionManager();
    if (!Manager.FindExistingAction<FPendingLatentAction>(I.CallbackTarget, I.UUID))
    {
        // Unreal's latent action manager takes ownership and deletes the action.
        Manager.AddNewAction(I.CallbackTarget, I.UUID, new FLoadingScreenProStreamingAction(S->GetWorld(), S, L, U, V, B, R, I, Success));
    }
}
void ULoadingScreenProBlueprintLibrary::StreamLevelWithLoadingScreen(const UObject* C, FName N, bool L, bool V, bool B, const FLoadingScreenRequest& R, FLatentActionInfo I, bool& Success)
{
    TArray<FName> Load, Unload;
    (L ? Load : Unload).Add(N);
    StartStreaming(C, Load, Unload, V, B, R, I, Success);
}
void ULoadingScreenProBlueprintLibrary::StreamLevelsWithLoadingScreen(const UObject* C, const TArray<FName>& L, const TArray<FName>& U, bool V, const FLoadingScreenRequest& R, FLatentActionInfo I, bool& Success)
{
    StartStreaming(C, L, U, V, false, R, I, Success);
}

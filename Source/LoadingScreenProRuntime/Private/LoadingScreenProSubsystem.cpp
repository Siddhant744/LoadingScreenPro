#include "LoadingScreenProSubsystem.h"
#include "LoadingScreenProViewportPresenter.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "LoadingScreenProMoviePresenter.h"
#include "LoadingScreenProSettings.h"
#include "LoadingScreenProStreamingAction.h"
#include "UObject/UObjectGlobals.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
bool ULoadingScreenProSubsystem::Show(const FLoadingScreenRequest& Request)
{
    if (State != ELoadingScreenProState::Idle)
    {
        UE_LOG(LogLoadingScreenPro, Warning, TEXT("Show rejected: a screen is already active.")); return false;
    }
    if (!IsInGameThread() || !IsValid(GetGameInstance()) || !IsValid(GetWorld()) || !GetWorld()->IsGameWorld() || GetWorld()->bIsTearingDown || GetWorld()->IsBeingCleanedUp() || GetWorld()->GetNetMode() == NM_DedicatedServer) { return false; }
    ++Generation;
    State = ELoadingScreenProState::Preparing;
    Presenter = MakeShared<FLoadingScreenProViewportPresenter>();
    ActiveRequest = Request;
    if (!Presenter->Show(GetGameInstance()->GetGameViewportClient(), Request.ToDisplay()))
    {
        Close(); return false;
    }
    PresentationWorld = GetWorld();
    Presenter->SetSkipAction(FSimpleDelegate::CreateUObject(this, &ULoadingScreenProSubsystem::Hide));
    StartedAt = FPlatformTime::Seconds();
    State = ELoadingScreenProState::Showing;
    TickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ULoadingScreenProSubsystem::TickScreen));
    return true;
}
void ULoadingScreenProSubsystem::Hide()
{
    if (State == ELoadingScreenProState::Idle || State == ELoadingScreenProState::Loading) { return; }
    State = ELoadingScreenProState::WaitingForMinimumTime;
}
bool ULoadingScreenProSubsystem::TickScreen(float DeltaTime)
{
    if (StreamingCleanup)
    {
        const TSharedPtr<FLoadingScreenProStreamingAction> Cleanup = StreamingCleanup;
        if (Cleanup->TickCleanup() && StreamingCleanup == Cleanup) { StreamingCleanup.Reset(); }
    }
    if (Presenter) { Presenter->Update(); }
    const double Elapsed = FPlatformTime::Seconds() - StartedAt;
    if (ActiveRequest.MaximumDisplayTime > 0 && Elapsed >= ActiveRequest.MaximumDisplayTime && State == ELoadingScreenProState::Showing) { Hide(); }
    if (State == ELoadingScreenProState::WaitingForMinimumTime && Elapsed >= ActiveRequest.ToDisplay().MinimumDisplayTime)
    {
        TickerHandle.Reset(); Close(); return false;
    }
    return true;
}
void ULoadingScreenProSubsystem::Close()
{
    ++Generation;
    State = ELoadingScreenProState::Hiding;
    StreamingCleanup.Reset(); PresentationWorld.Reset();
    if (TickerHandle.IsValid()) { FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle); TickerHandle.Reset(); }
    if (Presenter) { Presenter->Hide(); Presenter.Reset(); }
    if (MoviePresenter) { MoviePresenter->Finish(); MoviePresenter.Reset(); }
    State = ELoadingScreenProState::Idle;
}
void ULoadingScreenProSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    WorldCleanupHandle = FWorldDelegates::OnWorldCleanup.AddUObject(this, &ULoadingScreenProSubsystem::WorldCleanup);
    PreMapHandle = FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &ULoadingScreenProSubsystem::PreLoadMap);
    PostMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ULoadingScreenProSubsystem::PostLoadMap);
    if (GEngine) { TravelFailureHandle = GEngine->OnTravelFailure().AddUObject(this, &ULoadingScreenProSubsystem::TravelFailed); }
}
void ULoadingScreenProSubsystem::Deinitialize()
{
    FWorldDelegates::OnWorldCleanup.Remove(WorldCleanupHandle); WorldCleanupHandle.Reset();
    FCoreUObjectDelegates::PreLoadMapWithContext.Remove(PreMapHandle);
    FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostMapHandle);
    if (GEngine) { GEngine->OnTravelFailure().Remove(TravelFailureHandle); }
    PreMapHandle.Reset(); PostMapHandle.Reset(); TravelFailureHandle.Reset();
    NextRequest.Reset(); Close(); Super::Deinitialize();
}
void ULoadingScreenProSubsystem::PreLoadMap(const FWorldContext& Context, const FString& MapName)
{
    if (Context.OwningGameInstance != GetGameInstance() || IsRunningDedicatedServer()) { return; }
    const ULoadingScreenProSettings* Settings = GetDefault<ULoadingScreenProSettings>();
    if (!NextRequest.IsSet() && !Settings->bAutomaticallyShowDuringMapChanges && !IsVisible()) { return; }
    const FLoadingScreenRequest Request = NextRequest.IsSet() ? NextRequest.GetValue() : IsVisible() ? ActiveRequest : Settings->TransitionScreen;
    NextRequest.Reset();
    Close();
    ActiveRequest = Request;
    StartedAt = FPlatformTime::Seconds();
    if (!GIsEditor)
    {
        MoviePresenter = MakeShared<FLoadingScreenProMoviePresenter>();
        FLoadingScreenProDisplay Display = Request.ToDisplay();
        // Map travel always completes when safe. Gameplay cannot issue a manual Stop inside blocking load.
        Display.bAutoComplete = true;
        if (MoviePresenter->Prepare(Display) && MoviePresenter->Play())
        {
            State = ELoadingScreenProState::Loading;
            UE_LOG(LogLoadingScreenPro, Log, TEXT("Map loading screen started: %s"), *MapName);
            return;
        }
        MoviePresenter.Reset();
    }
    if (Show(Request)) { State = ELoadingScreenProState::Loading; }
}
void ULoadingScreenProSubsystem::PostLoadMap(UWorld* World)
{
    if (State != ELoadingScreenProState::Loading || (World && World->GetGameInstance() != GetGameInstance())) { return; }
    if (MoviePresenter) { Close(); }
    else { State = ELoadingScreenProState::WaitingForMinimumTime; }
}
void ULoadingScreenProSubsystem::TravelFailed(UWorld* World, ETravelFailure::Type Type, const FString& Error)
{
    if (World && World->GetGameInstance() != GetGameInstance()) { return; }
    NextRequest.Reset();
    if (IsVisible()) { UE_LOG(LogLoadingScreenPro, Warning, TEXT("Travel failed: %s"), *Error); Close(); }
}
bool ULoadingScreenProSubsystem::OpenLevel(FName LevelName, const FLoadingScreenRequest& Request, bool bAbsolute, const FString& Options)
{
    FString Package = LevelName.ToString();
    if (!FPackageName::IsValidLongPackageName(Package) || !FPackageName::DoesPackageExist(Package))
    {
        UE_LOG(LogLoadingScreenPro, Warning, TEXT("Map must be an existing cooked long package name, e.g. /Game/Maps/Main: %s"), *Package);
        return false;
    }
    SetNext(Request);
    UGameplayStatics::OpenLevel(this, LevelName, bAbsolute, Options);
    return true;
}
bool ULoadingScreenProSubsystem::IsVisible() const { return State != ELoadingScreenProState::Idle; }
ELoadingScreenProState ULoadingScreenProSubsystem::GetState() const { return State; }
void ULoadingScreenProSubsystem::SetProgress(float Progress) { if (Presenter && !MoviePresenter) { Presenter->SetProgress(Progress); } }
void ULoadingScreenProSubsystem::SetText(const FText& Text) { if (Presenter) { Presenter->SetText(Text); } }

void ULoadingScreenProSubsystem::SetNext(const FLoadingScreenRequest& Request) { NextRequest = Request; }


uint64 ULoadingScreenProSubsystem::BeginStreaming(const FLoadingScreenRequest& Request, bool bBlock)
{
    if (IsVisible()) { UE_LOG(LogLoadingScreenPro, Warning, TEXT("Concurrent loading operation rejected.")); return 0; }
    if (bBlock && !GIsEditor)
    {
        MoviePresenter = MakeShared<FLoadingScreenProMoviePresenter>();
        FLoadingScreenProDisplay Display = Request.ToDisplay();
        Display.bAutoComplete = true;
        if (MoviePresenter->Prepare(Display) && MoviePresenter->Play())
        {
            ++Generation; ActiveRequest = Request; State = ELoadingScreenProState::Loading; return Generation;
        }
        MoviePresenter.Reset();
    }
    if (!Show(Request)) { return 0; }
    State = ELoadingScreenProState::Loading;
    return Generation;
}
void ULoadingScreenProSubsystem::EndStreaming(uint64 Lease)
{
    if (Lease != Generation || State != ELoadingScreenProState::Loading) { return; }
    if (MoviePresenter) { Close(); }
    else { State = ELoadingScreenProState::WaitingForMinimumTime; }
}
uint64 ULoadingScreenProSubsystem::GetScreenGeneration() const { return Generation; }

bool ULoadingScreenProSubsystem::HasDecodedMedia() const { return Presenter && Presenter->HasDecodedMedia(); }

void ULoadingScreenProSubsystem::AdoptStreamingCleanup(TSharedPtr<FLoadingScreenProStreamingAction> Cleanup)
{
    StreamingCleanup = MoveTemp(Cleanup);
}
void ULoadingScreenProSubsystem::WorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources)
{
    // MoviePlayer spans world teardown during travel. Viewport resources belong to the old world.
    if (World == PresentationWorld.Get() && Presenter) { Close(); }
}

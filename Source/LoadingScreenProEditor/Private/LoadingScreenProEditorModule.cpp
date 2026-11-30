#include "LoadingScreenProEditorModule.h"
#include "SLoadingScreenProDashboard.h"
#include "ToolMenus.h"
#include "Framework/Docking/TabManager.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Layout/SBox.h"
#include "Framework/Application/SlateApplication.h"
void FLoadingScreenProEditorModule::StartupModule()
{
    if (IsRunningCommandlet()) { return; }
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner("LoadingScreenPro", FOnSpawnTab::CreateRaw(this, &FLoadingScreenProEditorModule::SpawnDashboard))
        .SetDisplayName(NSLOCTEXT("LoadingScreenPro","Tab","Loading Screen")).SetMenuType(ETabSpawnerMenuType::Hidden);
    UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FLoadingScreenProEditorModule::RegisterMenus));
}
void FLoadingScreenProEditorModule::RegisterMenus()
{
    FToolMenuOwnerScoped Owner(this);
    UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window");
    Menu->FindOrAddSection("WindowLayout").AddMenuEntry("LoadingScreenPro", NSLOCTEXT("LoadingScreenPro","Menu","Loading Screen"),
        NSLOCTEXT("LoadingScreenPro","Tip","Configure startup media, preview loading artwork, and validate packaging."),
        FSlateIcon(), FUIAction(FExecuteAction::CreateRaw(this, &FLoadingScreenProEditorModule::OpenDashboard)));
}
void FLoadingScreenProEditorModule::OpenDashboard() { FGlobalTabmanager::Get()->TryInvokeTab(FName("LoadingScreenPro")); }
TSharedRef<SDockTab> FLoadingScreenProEditorModule::SpawnDashboard(const FSpawnTabArgs& Args)
{
    return SNew(SDockTab).TabRole(ETabRole::NomadTab)[ SNew(SBox).MinDesiredWidth(850).MinDesiredHeight(720)[ SNew(SLoadingScreenProDashboard) ] ];
}
void FLoadingScreenProEditorModule::ShutdownModule()
{
    if (IsRunningCommandlet()) { return; }
    UToolMenus::UnRegisterStartupCallback(this);
    UToolMenus::UnregisterOwner(this);
    if (FSlateApplication::IsInitialized())
    {
        if (TSharedPtr<SDockTab> Tab = FGlobalTabmanager::Get()->FindExistingLiveTab(FName("LoadingScreenPro"))) { Tab->RequestCloseTab(); }
    }
    FGlobalTabmanager::Get()->UnregisterNomadTabSpawner("LoadingScreenPro");
}
IMPLEMENT_MODULE(FLoadingScreenProEditorModule, LoadingScreenProEditor)





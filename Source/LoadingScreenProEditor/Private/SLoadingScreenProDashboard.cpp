#include "SLoadingScreenProDashboard.h"
#include "LoadingScreenProSettings.h"
#include "LoadingScreenProPackaging.h"
#include "SLoadingScreenProWidget.h"
#include "PropertyEditorModule.h"
#include "IDetailsView.h"
#include "DesktopPlatformModule.h"
#include "IDesktopPlatform.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/AppStyle.h"
#include "Misc/Paths.h"
#include "Misc/MessageDialog.h"
#include "HAL/FileManager.h"
void SLoadingScreenProDashboard::Construct(const FArguments& Args)
{
    FDetailsViewArgs DetailsArgs;
    DetailsArgs.bAllowSearch = true;
    DetailsArgs.bHideSelectionTip = true;
    Details = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").CreateDetailView(DetailsArgs);
    Details->SetObject(GetMutableDefault<ULoadingScreenProSettings>());
    ChildSlot
    [
        SNew(SScrollBox)
        + SScrollBox::Slot().Padding(16)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)
            [ SNew(STextBlock).Text(NSLOCTEXT("LoadingScreenPro","Title","LOADING SCREEN PRO")).Font(FAppStyle::GetFontStyle("DetailsView.CategoryFontStyle")) ]
            + SVerticalBox::Slot().AutoHeight()
            [ SNew(STextBlock).Text(NSLOCTEXT("LoadingScreenPro","Help","Configure the initial screen below, then Save Settings. Media paths are relative to Content/Movies.")) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,8)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0) [ SNew(SButton).Text(NSLOCTEXT("LoadingScreenPro","Browse","Browse Initial Media")).OnClicked(this,&SLoadingScreenProDashboard::Browse) ]
                + SHorizontalBox::Slot().AutoWidth() [ SNew(SButton).Text(NSLOCTEXT("LoadingScreenPro","Clear","Clear")).OnClicked(this,&SLoadingScreenProDashboard::Clear) ]
            ]
            + SVerticalBox::Slot().AutoHeight() [ SNew(SBox).HeightOverride(540)[ Details.ToSharedRef() ] ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,12) [ SNew(STextBlock).Text(NSLOCTEXT("LoadingScreenPro","PreviewTitle","PREVIEW")) ]
            + SVerticalBox::Slot().AutoHeight() [ SAssignNew(PreviewBox,SBox).HeightOverride(300) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,12) [ SNew(STextBlock).Text(NSLOCTEXT("LoadingScreenPro","PackagingTitle","PACKAGING STATUS")) ]
            + SVerticalBox::Slot().AutoHeight() [ SAssignNew(Status,STextBlock).AutoWrapText(true) ]
            + SVerticalBox::Slot().AutoHeight().Padding(0,12)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0) [ SNew(SButton).Text(NSLOCTEXT("LoadingScreenPro","Validate","Validate")).OnClicked(this,&SLoadingScreenProDashboard::Validate) ]
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0) [ SNew(SButton).Text(NSLOCTEXT("LoadingScreenPro","Preview","Preview")).OnClicked(this,&SLoadingScreenProDashboard::Preview) ]
                + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0) [ SNew(SButton).Text(NSLOCTEXT("LoadingScreenPro","Fix","Fix Packaging Settings")).OnClicked(this,&SLoadingScreenProDashboard::FixPackaging) ]
                + SHorizontalBox::Slot().AutoWidth() [ SNew(SButton).Text(NSLOCTEXT("LoadingScreenPro","Save","Save Settings")).OnClicked(this,&SLoadingScreenProDashboard::Save) ]
            ]
        ]
    ];
    Validate();
}
void SLoadingScreenProDashboard::SetStatus(const FString& Message, const FLinearColor& Color)
{
    Status->SetText(FText::FromString(Message)); Status->SetColorAndOpacity(Color);
}
FReply SLoadingScreenProDashboard::Browse()
{
    IDesktopPlatform* Desktop = FDesktopPlatformModule::Get();
    if (!Desktop) { SetStatus(TEXT("Native file browser unavailable."), FLinearColor::Red); return FReply::Handled(); }
    TArray<FString> Files;
    if (!Desktop->OpenFileDialog(FSlateApplication::Get().FindBestParentWindowHandleForDialogs(AsShared()), TEXT("Select Initial Loading Media"), FLoadingScreenProPaths::MoviesDirectory(), TEXT(""), TEXT("Loading Media|*.png;*.jpg;*.jpeg;*.bmp;*.mp4;*.mov|All Files|*.*"), 0, Files) || Files.IsEmpty()) { return FReply::Handled(); }
    FString Selected = FPaths::ConvertRelativePathToFull(Files[0]);
    FPaths::NormalizeFilename(Selected);
    const int32 Type = FLoadingScreenProPaths::IsSupported(Selected, 1) ? 1 : FLoadingScreenProPaths::IsSupported(Selected, 2) ? 2 : 0;
    if (Type == 0) { SetStatus(TEXT("Supported: PNG, JPG, JPEG, BMP, MP4, MOV."), FLinearColor::Red); return FReply::Handled(); }
    FString Root = FLoadingScreenProPaths::MoviesDirectory() + TEXT("/");
    FPaths::NormalizeFilename(Root);
    if (!Selected.StartsWith(Root, ESearchCase::IgnoreCase))
    {
        if (FMessageDialog::Open(EAppMsgType::YesNo, NSLOCTEXT("LoadingScreenPro","Copy","This file is outside Content/Movies. Copy File to Content/Movies?")) != EAppReturnType::Yes) { return FReply::Handled(); }
        const FString Destination = Root / FPaths::GetCleanFilename(Selected);
        if (IFileManager::Get().FileExists(*Destination))
        {
            SetStatus(TEXT("A file with that name already exists in Content/Movies. Rename the source or select the existing file."), FLinearColor::Red); return FReply::Handled();
        }
        IFileManager::Get().MakeDirectory(*Root, true);
        if (IFileManager::Get().Copy(*Destination, *Selected, false) != COPY_OK) { SetStatus(TEXT("Copy failed. Check permissions."), FLinearColor::Red); return FReply::Handled(); }
        Selected = Destination;
    }
    FString Relative = Selected;
    FPaths::MakePathRelativeTo(Relative, *Root);
    ULoadingScreenProSettings* Settings = GetMutableDefault<ULoadingScreenProSettings>();
    Settings->InitialScreen.MediaPath = Relative;
    Settings->InitialScreen.MediaType = static_cast<ELoadingScreenProMediaType>(Type);
    Details->ForceRefresh();
    return Validate();
}
FReply SLoadingScreenProDashboard::Clear()
{
    GetMutableDefault<ULoadingScreenProSettings>()->InitialScreen.MediaPath.Reset();
    Details->ForceRefresh(); return Validate();
}
FReply SLoadingScreenProDashboard::Validate()
{
    bool bErrors, bWarnings;
    const FString Report = FLoadingScreenProPackaging::Validate(bErrors, bWarnings);
    SetStatus(Report, bErrors ? FLinearColor::Red : bWarnings ? FLinearColor::Yellow : FLinearColor::Green);
    return FReply::Handled();
}
FReply SLoadingScreenProDashboard::Preview()
{
    const FLoadingScreenRequest& R = GetDefault<ULoadingScreenProSettings>()->InitialScreen;
    PreviewBox->SetContent(SNew(SLoadingScreenProWidget).Display(R.ToDisplay()).MovieOverlay(false));
    if (R.MediaType == ELoadingScreenProMediaType::Video) { SetStatus(TEXT("Preview shows overlay placement. Test video decoding and startup timing in a packaged executable."), FLinearColor::Yellow); }
    return FReply::Handled();
}
FReply SLoadingScreenProDashboard::Save()
{
    FString Error;
    if (!GetMutableDefault<ULoadingScreenProSettings>()->SavePortableSettings(Error)) { SetStatus(Error, FLinearColor::Red); }
    else { SetStatus(TEXT("Saved startup and transition settings to Config/DefaultGame.ini."), FLinearColor::Green); }
    return FReply::Handled();
}



FReply SLoadingScreenProDashboard::FixPackaging()
{
    FString Result;
    const bool bSuccess = FLoadingScreenProPackaging::Fix(Result);
    SetStatus(Result, bSuccess ? FLinearColor::Green : FLinearColor::Yellow);
    return FReply::Handled();
}


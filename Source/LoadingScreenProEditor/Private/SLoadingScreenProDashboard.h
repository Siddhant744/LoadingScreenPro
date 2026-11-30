#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
class IDetailsView;
class SBox;
class STextBlock;
class SLoadingScreenProDashboard : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SLoadingScreenProDashboard) {}
    SLATE_END_ARGS()
    void Construct(const FArguments& Args);
private:
    FReply Browse();
    FReply Clear();
    FReply Validate();
    FReply Preview();
    FReply Save();
    FReply FixPackaging();
    void SetStatus(const FString& Message, const FLinearColor& Color);
    TSharedPtr<IDetailsView> Details;
    TSharedPtr<SBox> PreviewBox;
    TSharedPtr<STextBlock> Status;
};


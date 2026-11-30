#include "LoadingScreenProBlueprintCompileTest.h"
#include "LoadingScreenProBlueprintLibrary.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "GameFramework/Actor.h"
#include "EdGraph/EdGraph.h"
#include "EdGraphSchema_K2.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CustomEvent.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "KismetCompiler.h"
#include "UObject/UnrealType.h"
#if WITH_DEV_AUTOMATION_TESTS
bool FLoadingScreenProBlueprintCompileTest::RunTest(const FString& Parameters)
{
    UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(AActor::StaticClass(), GetTransientPackage(),
        MakeUniqueObjectName(GetTransientPackage(), UBlueprint::StaticClass(), TEXT("LoadingScreenProAudit")),
        BPTYPE_Normal, UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(), TEXT("LoadingScreenProAudit"));
    if (!TestNotNull(TEXT("Transient Blueprint created"), Blueprint) || Blueprint->UbergraphPages.IsEmpty()) { return false; }
    UEdGraph* Graph = Blueprint->UbergraphPages[0];
    const UEdGraphSchema_K2* Schema = GetDefault<UEdGraphSchema_K2>();
    UK2Node_CustomEvent* Event = NewObject<UK2Node_CustomEvent>(Graph);
    Graph->AddNode(Event, false, false); Event->CustomFunctionName = TEXT("AuditLoadingScreenNodes");
    Event->CreateNewGuid(); Event->AllocateDefaultPins();
    UEdGraphPin* Previous = Event->FindPin(UEdGraphSchema_K2::PN_Then);
    int32 FunctionCount = 0;
    for (TFieldIterator<UFunction> It(ULoadingScreenProBlueprintLibrary::StaticClass(), EFieldIterationFlags::None); It; ++It)
    {
        UFunction* Function = *It;
        if (!Function->HasAnyFunctionFlags(FUNC_BlueprintCallable | FUNC_BlueprintPure)) { continue; }
        ++FunctionCount;
        UK2Node_CallFunction* Node = NewObject<UK2Node_CallFunction>(Graph);
        Graph->AddNode(Node, false, false); Node->SetFromFunction(Function); Node->CreateNewGuid(); Node->AllocateDefaultPins();
        TestTrue(*FString::Printf(TEXT("%s has WorldContext metadata"), *Function->GetName()), Function->HasMetaData(TEXT("WorldContext")));
        if (UEdGraphPin* Execute = Node->FindPin(UEdGraphSchema_K2::PN_Execute))
        {
            TestTrue(*FString::Printf(TEXT("%s exec pins connect"), *Function->GetName()), Schema->TryCreateConnection(Previous, Execute));
            Previous = Node->FindPin(UEdGraphSchema_K2::PN_Then);
        }
        // Validate every allocated node, including the pure visibility query.
        FCompilerResultsLog NodeResults; Node->ValidateNodeDuringCompilation(NodeResults);
        TestEqual(*FString::Printf(TEXT("%s node validation"), *Function->GetName()), NodeResults.NumErrors, 0);
    }
    TestEqual(TEXT("Every exposed library function discovered"), FunctionCount, 9);
    FCompilerResultsLog Results;
    FKismetEditorUtilities::CompileBlueprint(Blueprint, EBlueprintCompileOptions::SkipGarbageCollection, &Results);
    TestEqual(TEXT("All nine nodes compile in transient Actor Blueprint"), Results.NumErrors, 0);
    TestTrue(TEXT("Generated class exists"), Blueprint->GeneratedClass != nullptr);
    return Results.NumErrors == 0;
}
#endif

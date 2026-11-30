#include "LoadingScreenProCore.h"
#include "HAL/FileManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
DEFINE_LOG_CATEGORY(LogLoadingScreenPro);
FString FLoadingScreenProPaths::MoviesDirectory()
{
    return FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Movies"));
}
bool FLoadingScreenProPaths::Normalize(const FString& Input, FString& Relative, FString& Error)
{
    Relative = Input.TrimStartAndEnd();
    Relative.ReplaceInline(TEXT("\\"), TEXT("/"));
    if (!FPaths::IsRelative(Relative) || Relative.Contains(TEXT(":")) || Relative.StartsWith(TEXT("/")))
    {
        Error = TEXT("Media path must be relative to Content/Movies.");
        return false;
    }
    Relative.RemoveFromStart(TEXT("Content/Movies/"), ESearchCase::IgnoreCase);
    Relative.RemoveFromStart(TEXT("Movies/"), ESearchCase::IgnoreCase);
    TArray<FString> Segments;
    Relative.ParseIntoArray(Segments, TEXT("/"));
    if (Relative.IsEmpty() || Segments.Contains(TEXT("..")) || Segments.Contains(TEXT(".")) || Relative.Contains(TEXT("*")) || Relative.Contains(TEXT("?")))
    {
        Error = TEXT("Empty paths, traversal and wildcards are not allowed.");
        return false;
    }
    Relative = FString::Join(Segments, TEXT("/"));
    Error.Reset();
    return true;
}
bool FLoadingScreenProPaths::IsSupported(const FString& Path, int32 MediaType)
{
    const FString E = FPaths::GetExtension(Path).ToLower();
    return MediaType == 1 ? (E == TEXT("png") || E == TEXT("jpg") || E == TEXT("jpeg") || E == TEXT("bmp"))
        : MediaType == 2 && (E == TEXT("mp4") || E == TEXT("mov"));
}
bool FLoadingScreenProPaths::Validate(const FString& Input, int32 MediaType, FString& Absolute, FString& Error)
{
    FString Relative;
    if (!Normalize(Input, Relative, Error)) { return false; }
    if (!IsSupported(Relative, MediaType)) { Error = TEXT("Unsupported extension for selected media type."); return false; }
    Absolute = MoviesDirectory() / Relative;
    if (!IFileManager::Get().FileExists(*Absolute)) { Error = TEXT("Media file is missing: ") + Relative; return false; }
    Error.Reset();
    return true;
}
bool FLoadingScreenProPaths::ReadStartup(FLoadingScreenProDisplay& Out)
{
    const FConfigFile* Config = GConfig ? GConfig->FindConfigFile(GGameIni) : nullptr;
    return Config && ReadStartupFromConfig(*Config, Out);
}

TMap<FString, FString> FLoadingScreenProPaths::ParseRequestFields(const FString& Request)
{
    FString Body = Request.TrimStartAndEnd();
    Body.RemoveFromStart(TEXT("("));
    Body.RemoveFromEnd(TEXT(")"));
    TMap<FString, FString> Fields;
    int32 Depth = 0;
    int32 Start = 0;
    bool bQuoted = false;
    bool bEscaped = false;
    for (int32 Index = 0; Index <= Body.Len(); ++Index)
    {
        const TCHAR Character = Index < Body.Len() ? Body[Index] : TEXT(',');
        if (bEscaped) { bEscaped = false; continue; }
        if (bQuoted && Character == TEXT('\\')) { bEscaped = true; continue; }
        if (Character == TEXT('"')) { bQuoted = !bQuoted; continue; }
        if (bQuoted) { continue; }
        if (Character == TEXT('(')) { ++Depth; }
        if (Character == TEXT(')')) { --Depth; }
        if (Character == TEXT(',') && Depth == 0)
        {
            FString Name, Value;
            if (Body.Mid(Start, Index - Start).Split(TEXT("="), &Name, &Value))
            {
                Fields.Add(Name.TrimStartAndEnd(), Value.TrimStartAndEnd());
            }
            Start = Index + 1;
        }
    }
    return Fields;
}

int32 FLoadingScreenProPaths::ParseEnum(const FString& Value, const TArray<FString>& Names, int32 DefaultValue)
{
    const int32 Index = Names.IndexOfByKey(Value);
    return Index == INDEX_NONE ? DefaultValue : Index;
}

bool FLoadingScreenProPaths::ReadStartupFromConfig(const FConfigFile& Config, FLoadingScreenProDisplay& Out)
{
    Out = FLoadingScreenProDisplay();
    const TCHAR* SettingsSection = TEXT("/Script/LoadingScreenProRuntime.LoadingScreenProSettings");
    bool bEnabled = false;
    if (Config.FindSection(SettingsSection))
    {
        // Read the same serialized config as UDeveloperSettings without constructing any UObject.
        // This avoids a stale or missing second settings section after normal editor property saves.
        Config.GetBool(SettingsSection, TEXT("bEnableInitialScreen"), bEnabled);
        if (!bEnabled) { return false; }
        FString Request;
        Config.GetString(SettingsSection, TEXT("InitialScreen"), Request);
        const TMap<FString, FString> Fields = ParseRequestFields(Request);
        Out.MediaType = ParseEnum(Fields.FindRef(TEXT("MediaType")), {TEXT("None"), TEXT("Image"), TEXT("Video")}, 0);
        Out.ImageFit = ParseEnum(Fields.FindRef(TEXT("ImageFitMode")), {TEXT("Fit"), TEXT("Fill"), TEXT("Stretch"), TEXT("OriginalSize")}, 0);
        Out.Alignment = ParseEnum(Fields.FindRef(TEXT("Alignment")), {TEXT("Center"), TEXT("Top"), TEXT("Bottom")}, 0);
        Out.Indicator = ParseEnum(Fields.FindRef(TEXT("Indicator")), {TEXT("None"), TEXT("Spinner"), TEXT("ThreeDots"), TEXT("ProgressAnimation")}, 1);
        if (const FString* Value = Fields.Find(TEXT("MediaPath")))
        {
            if (!FParse::QuotedString(**Value, Out.MediaPath)) { Out.MediaPath = *Value; }
        }
        if (const FString* Value = Fields.Find(TEXT("MinimumDisplayTime"))) { Out.MinimumDisplayTime = FCString::Atof(**Value); }
        if (const FString* Value = Fields.Find(TEXT("MaximumDisplayTime"))) { Out.MaximumDisplayTime = FCString::Atof(**Value); }
        if (const FString* Value = Fields.Find(TEXT("bLoop"))) { Out.bLoop = Value->ToBool(); }
        if (const FString* Value = Fields.Find(TEXT("bSkippable"))) { Out.bSkippable = Value->ToBool(); }
        if (const FString* Value = Fields.Find(TEXT("bBlockInput"))) { Out.bBlockInput = Value->ToBool(); }
        if (const FString* Value = Fields.Find(TEXT("bWaitUntilLoadingCompletes"))) { Out.bWaitUntilLoadingCompletes = Value->ToBool(); }
        if (const FString* Value = Fields.Find(TEXT("bAutoCompleteWhenLoadingCompletes"))) { Out.bAutoComplete = Value->ToBool(); }
        if (const FString* Value = Fields.Find(TEXT("BackgroundColor"))) { Out.BackgroundColor.InitFromString(*Value); }
        if (const FString* Value = Fields.Find(TEXT("LoadingText"))) { FTextStringHelper::ReadFromBuffer(**Value, Out.LoadingText); }
    }
    else
    {
        // Compatibility for existing native-only profiles. Reflected settings always take priority.
        const TCHAR* Section = TEXT("LoadingScreenPro.Startup");
        if (!Config.GetBool(Section, TEXT("Enabled"), bEnabled) || !bEnabled) { return false; }
        Config.GetInt(Section, TEXT("MediaType"), Out.MediaType);
        Config.GetString(Section, TEXT("MediaPath"), Out.MediaPath);
        Config.GetFloat(Section, TEXT("MinimumDisplayTime"), Out.MinimumDisplayTime);
        Config.GetFloat(Section, TEXT("MaximumDisplayTime"), Out.MaximumDisplayTime);
        Config.GetBool(Section, TEXT("Loop"), Out.bLoop);
        Config.GetBool(Section, TEXT("Skippable"), Out.bSkippable);
        Config.GetBool(Section, TEXT("WaitUntilLoadingCompletes"), Out.bWaitUntilLoadingCompletes);
        Config.GetBool(Section, TEXT("AutoComplete"), Out.bAutoComplete);
        Config.GetInt(Section, TEXT("ImageFit"), Out.ImageFit);
        Config.GetInt(Section, TEXT("Alignment"), Out.Alignment);
        Config.GetInt(Section, TEXT("Indicator"), Out.Indicator);
        FString Color;
        if (Config.GetString(Section, TEXT("BackgroundColor"), Color)) { Out.BackgroundColor.InitFromString(Color); }
        Config.GetText(Section, TEXT("LoadingText"), Out.LoadingText);
    }
    Out.MinimumDisplayTime = FMath::IsFinite(Out.MinimumDisplayTime) ? FMath::Clamp(Out.MinimumDisplayTime, 0.f, 300.f) : 2.f;
    Out.MaximumDisplayTime = FMath::IsFinite(Out.MaximumDisplayTime) ? FMath::Max(0.f, Out.MaximumDisplayTime) : 0.f;
    if (Out.LoadingText.IsEmpty()) { Out.LoadingText = NSLOCTEXT("LoadingScreenPro", "Loading", "Loading..."); }
    return true;
}



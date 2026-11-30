param(
    [ValidateSet('Build','Editor','Standalone','Development','Shipping')][string]$Mode = 'Build',
    [string]$Engine = 'C:\Program Files\Epic Games\UE_5.8'
)
$ErrorActionPreference = 'Stop'
$ProjectRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../../..'))
$Project = Join-Path $ProjectRoot 'LoadingScreen.uproject'
$Evidence = Join-Path $ProjectRoot 'Plugins/LoadingScreenPro/Validation'
New-Item -ItemType Directory -Force -Path $Evidence | Out-Null
if ($Mode -eq 'Build') {
    & "$Engine/Engine/Build/BatchFiles/Build.bat" LoadingScreenEditor Win64 Development "-Project=$Project" -WaitMutex -NoHotReloadFromIDE -NoUBA -NoPCH -MaxParallelActions=4 "-Log=$Evidence/ScriptBuild.log"
} elseif ($Mode -in @('Editor','Standalone')) {
    $TestArgs = @($Project, '/Game/LoadingScreenProValidation/MapA', '-unattended', '-nop4', '-nosplash', '-RenderOffscreen', '-TestExit=Automation Test Queue Empty', "-ReportExportPath=$Evidence/Script${Mode}Report", "-abslog=$Evidence/Script${Mode}.log")
    if ($Mode -eq 'Standalone') { $TestArgs += @('-game','-ExecCmds=Automation RunTests LoadingScreenPro.Runtime.') }
    else { $TestArgs += '-ExecCmds=Automation RunTests LoadingScreenPro.Core.+LoadingScreenPro.Editor.' }
    & "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" @TestArgs
    $Report = Get-Content "$Evidence/Script${Mode}Report/index.json" -Raw | ConvertFrom-Json
    if ($Report.failed -gt 0 -or ($Report.succeeded + $Report.succeededWithWarnings) -eq 0) { throw 'Automation did not pass. Inspect the exported JSON and log.' }
} else {
    & "$Engine/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$Project" -noP4 -unattended -utf8output -platform=Win64 "-clientconfig=$Mode" -build -skipbuildeditor -cook -stage -pak -iostore -archive "-archivedirectory=$ProjectRoot/PackagedBuilds/LoadingScreenPro/$Mode" '-map=/Game/LoadingScreenProValidation/MapA+/Game/LoadingScreenProValidation/MapB+/Game/LoadingScreenProValidation/SubA+/Game/LoadingScreenProValidation/SubB' '-ubtargs=-NoUBA -NoPCH -MaxParallelActions=4' 2>&1 | Tee-Object -FilePath "$Evidence/ScriptPackage${Mode}.log"
}
if ($LASTEXITCODE -ne 0) { throw "Unreal tool failed with exit code $LASTEXITCODE" }



param([ValidateSet('Image','Video','Disabled','Missing','Invalid','Corrupt','ManualTimeout')][string]$Case = 'Image')
$ErrorActionPreference = 'Stop'
$Root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../../..'))
$Run = Join-Path $Root "Plugins/LoadingScreenPro/Validation/Startup/Development$Case"
New-Item -ItemType Directory -Force -Path "$Run/Saved/Config/Windows" | Out-Null
$MediaType = 1
$MediaPath = 'LoadingScreenProValidation/UserImage.jpg'
$Enabled = 'True'
$AutoComplete = 'True'
switch ($Case) {
    Video { $MediaType = 2; $MediaPath = 'LoadingScreenProValidation/UserVideo.mp4' }
    Disabled { $Enabled = 'False' }
    Missing { $MediaPath = 'LoadingScreenProValidation/Missing.png' }
    Invalid { $MediaPath = 'LoadingScreenProValidation/Invalid.gif' }
    Corrupt { $MediaType = 2; $MediaPath = 'LoadingScreenProValidation/Corrupt.mp4' }
    ManualTimeout { $AutoComplete = 'False' }
}
$MediaName = if ($MediaType -eq 2) { 'Video' } else { 'Image' }
@"
[/Script/LoadingScreenProRuntime.LoadingScreenProSettings]
bEnableInitialScreen=$Enabled
InitialScreen=(MediaType=$MediaName,MediaPath="$MediaPath",MinimumDisplayTime=3,MaximumDisplayTime=5,bLoop=True,bAutoCompleteWhenLoadingCompletes=$AutoComplete,LoadingText="Startup validation $Case")
"@ | Set-Content "$Run/Saved/Config/Windows/Game.ini"
$Exe = "$Root/PackagedBuilds/LoadingScreenPro/Development/Windows/LoadingScreen/Binaries/Win64/LoadingScreen.exe"
$Clock = [Diagnostics.Stopwatch]::StartNew()
$Process = Start-Process -FilePath $Exe -ArgumentList @('/Game/LoadingScreenProValidation/MapA',"-UserDir=$Run",'-windowed','-ResX=1280','-ResY=720','-nosplash','-unattended','-seconds=2',"-abslog=$Run/Launch.log") -PassThru -WindowStyle Hidden
if (!$Process.WaitForExit(90000)) { $Process.Kill(); throw "Startup case $Case exceeded the test watchdog" }
$Process.Refresh()
$Text = Get-Content "$Run/Launch.log" -Raw
$Prepared = $Text.Contains('Startup screen prepared')
$Completed = $Text.Contains('Startup screen completed')
$Failure = $Text -match 'Fatal error:|Assertion failed:|=== Handled ensure'
if ($Case -in @('Image','Video')) { $Failure = $Failure -or ($Text -match 'Using fallback|using the fallback|Unable to load movie|Could not decode') }
$Result = [pscustomobject]@{Case=$Case;ExitCode=$Process.ExitCode;Seconds=$Clock.Elapsed.TotalSeconds;Prepared=$Prepared;Completed=$Completed;Failure=$Failure;Passed=($Process.ExitCode -eq 0 -and !$Failure -and (($Case -eq 'Disabled' -and !$Prepared) -or ($Case -ne 'Disabled' -and $Prepared -and $Completed)))}
$Result | ConvertTo-Json | Set-Content "$Run/Result.json"
$Result
if (!$Result.Passed) { throw "Startup case $Case failed" }



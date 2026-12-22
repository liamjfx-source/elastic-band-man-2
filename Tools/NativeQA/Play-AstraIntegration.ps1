param([switch]$DayNight)
$ErrorActionPreference='Stop'
$project=Split-Path $PSScriptRoot -Parent
$receipt=Get-Content (Join-Path $PSScriptRoot 'RivercrestResortReceipt.json') -Raw|ConvertFrom-Json
$map=$receipt.map
if($map -notmatch '^/Game/Maps/[A-Za-z0-9_/]+AlpineSkiTradeRivercrestResortFreight$'){throw 'Unexpected map receipt'}
$engine=Join-Path $HOME 'Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe'
if(!(Test-Path $engine)){throw 'UE 5.9 not found'}
if(Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue){throw 'Close the existing Unreal window first'}
$launch=@(('"' + (Join-Path $project 'ElasticBandManV2.uproject') + '"'),$map,'-game','-windowed','-ResX=1280','-ResY=720','-d3d12','-sm6','-NoP4','-NoLiveCoding','-NoSplash','-EBMRoofPilot','-EBMBuildingInteractions','-EBMAimedStretch','-EBMStreetCar','-EBMAdventure','-EBMDevTravel','-ExecCmds="t.MaxFPS 42"')
if($DayNight){$launch+='-EBMDynamicDayNight'}
Start-Process $engine -ArgumentList $launch -WorkingDirectory $project -WindowStyle Normal

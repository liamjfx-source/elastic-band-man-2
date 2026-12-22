param([switch]$ThemePark,[switch]$SnowPark)
$ErrorActionPreference='Stop'
$p=Split-Path $PSScriptRoot -Parent
if(Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue){throw 'Close the other Blackwater or Unreal window first.'}
$r=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'RivercrestAllRidesReceipt.json') -Raw|ConvertFrom-Json
$grounded=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'RivercrestGroundedBReceipt.json') -Raw|ConvertFrom-Json
$high=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'HighRidgeExpandedReceipt.json') -Raw|ConvertFrom-Json
if($r.source_unchanged -ne $grounded.map -or $r.dry_rides.Count -ne 14 -or $r.native_board_exit_capsule_checks -ne 28 -or $r.map -notmatch 'RivercrestResortArcadeAllRides'){throw 'Incomplete all-rides receipt'}
$native=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'RivercrestAllRidesSmokeAll.json') -Raw|ConvertFrom-Json
if(@($native).Count -ne 3 -or @($native|Where-Object {-not $_.passed}).Count){throw 'All three native ride test suites must pass before launch'}
$pos=@(4838,59047,2196.5914835612,0,0,0)
if($ThemePark){$pos=$r.camera}
if($SnowPark){$pos=$high.high_ridge_snowpark.top}
$xyz=($pos|ForEach-Object {([double]$_).ToString([Globalization.CultureInfo]::InvariantCulture)}) -join ' '
$u=Join-Path $HOME 'Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe'
$v=@(('"'+$p+'\ElasticBandManV2.uproject"'),$r.map,'-game','-windowed','-ResX=1280','-ResY=720','-d3d12','-sm6','-NoP4','-NoLiveCoding','-NoSplash','-EBMRoofPilot','-EBMBuildingInteractions','-EBMSkiPreviewCash','-EBMAimedStretch','-EBMStreetCar','-EBMDevTravel',('-ExecCmds="t.MaxFPS 42,BugItGo '+$xyz+',Walk"'))
Start-Process $u -ArgumentList $v -WorkingDirectory $p -WindowStyle Normal


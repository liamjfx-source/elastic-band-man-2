param([switch]$ThemePark)
$ErrorActionPreference='Stop'
$p=Split-Path $PSScriptRoot -Parent
if(Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue){throw 'Close the other Blackwater or Unreal window first.'}
$r=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'UnifiedAtlasReleaseReceipt.json') -Raw|ConvertFrom-Json
$old=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'RivercrestAllRidesReceipt.json') -Raw|ConvertFrom-Json
$prior=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'RivercrestAllRidesSmokeAll.json') -Raw|ConvertFrom-Json
if(!$r.atlas_passed -or !$r.coaster_passed -or $r.map -notmatch 'RivercrestResortArcadeAllRidesBrakeRunBVillageShoulder03$' -or @($prior|Where-Object {-not $_.passed}).Count -or @($prior).Count -ne 3){throw 'Missing release proof'}
$mapFile=Join-Path (Join-Path $p 'Content') ($r.map.Substring(6)+'.umap')
if((Get-FileHash -LiteralPath $mapFile -Algorithm SHA256).Hash -ne $r.sha256){throw 'Verified map has changed'}
$pos=@(4838,59047,2196.5914835612,0,0,0)
if($ThemePark){$pos=$old.camera}
$xyz=($pos|ForEach-Object {([double]$_).ToString([Globalization.CultureInfo]::InvariantCulture)}) -join ' '
$u=Join-Path $HOME 'Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe'
$v=@(('"'+$p+'\ElasticBandManV2.uproject"'),$r.map,'-game','-windowed','-ResX=1280','-ResY=720','-d3d12','-sm6','-NoP4','-NoLiveCoding','-NoSplash','-EBMRoofPilot','-EBMBuildingInteractions','-EBMSkiPreviewCash','-EBMAimedStretch','-EBMStreetCar','-EBMDevTravel',('-ExecCmds="t.MaxFPS 42,BugItGo '+$xyz+',Walk"'))
Start-Process $u -ArgumentList $v -WorkingDirectory $p -WindowStyle Normal

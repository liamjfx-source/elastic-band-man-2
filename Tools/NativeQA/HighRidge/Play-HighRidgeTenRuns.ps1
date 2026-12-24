param([switch]$SnowPark,[switch]$Learner)
$ErrorActionPreference='Stop'
$p=Split-Path $PSScriptRoot -Parent
if(Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue){throw 'Close the other Blackwater or Unreal window first.'}
$r=Get-Content (Join-Path $PSScriptRoot 'HighRidgeExpandedReceipt.json') -Raw|ConvertFrom-Json
if($r.map -notmatch 'AlpineSkiTradeRivercrestResortArcadeHighRidge' -or $r.high_ridge_ten_runs.pistes.Count -ne 10 -or $r.collision_verified_stations.Count -ne 4){throw 'High Ridge expanded receipt missing or incomplete.'}
$repairPath=Join-Path $PSScriptRoot 'RivercrestGroundedBReceipt.json'
if(Test-Path -LiteralPath $repairPath){
    $repair=Get-Content -LiteralPath $repairPath -Raw|ConvertFrom-Json
    if($repair.original -ne $r.map -or $repair.grounded.Count -ne 6 -or $repair.map -notmatch 'HighRidgeGroundedB$'){throw 'Rivercrest repair receipt mismatch'}
    $mapFile=Join-Path (Join-Path $p 'Content') ($repair.map.Substring(6)+'.umap')
    if(!(Test-Path -LiteralPath $mapFile)){throw 'Repaired map missing'}
    $r.map=$repair.map
}
$pos=@(4838,59047,2196.5914835612,0,0,0)
if($SnowPark){$pos=$r.high_ridge_snowpark.top}
if($Learner){$pos=$r.high_ridge_ten_runs.camera}
$xyz=($pos|ForEach-Object {([double]$_).ToString([Globalization.CultureInfo]::InvariantCulture)}) -join ' '
$u="$HOME\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
$v=@(('"'+$p+'\ElasticBandManV2.uproject"'),$r.map,'-game','-windowed','-ResX=1280','-ResY=720','-d3d12','-sm6','-NoP4','-NoLiveCoding','-NoSplash','-EBMRoofPilot','-EBMBuildingInteractions','-EBMSkiPreviewCash','-EBMAimedStretch','-EBMStreetCar','-EBMDevTravel',('-ExecCmds="t.MaxFPS 42,BugItGo '+$xyz+',Walk"'))
Start-Process $u -ArgumentList $v -WorkingDirectory $p -WindowStyle Normal


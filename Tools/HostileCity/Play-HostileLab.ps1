$ErrorActionPreference='Stop'
$p=Split-Path $PSScriptRoot -Parent
if(Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue){throw 'Close the other Unreal or Blackwater game first.'}
$r=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'HostileLabReceipt.json') -Raw|ConvertFrom-Json
if($r.map -notmatch 'AssetShowroomHostileCityE$' -or $r.rooms -ne 3 -or $r.enemies.Count -ne 3 -or $r.checks.Count -ne 13 -or @($r.checks|Where-Object {-not $_.clear}).Count -ne 0){throw 'Missing underground laboratory verification'}
foreach($it in @(@($r.source,$r.source_sha256),@($r.map,$r.sha256))){
    $file=Join-Path "$p\Content" ($it[0].Substring(6)+'.umap')
    if((Get-FileHash -LiteralPath ('\\?\'+$file)).Hash -ne $it[1]){throw 'Map hash mismatch'}
}
$u=Join-Path $HOME 'Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe'
$v=@(('"'+$p+'\ElasticBandManV2.uproject"'),$r.map,'-game','-windowed','-ResX=1280','-ResY=720','-d3d12','-sm6','-NoP4','-NoLiveCoding','-NoSplash','-EBMRoofPilot','-EBMBuildingInteractions','-EBMSkiPreviewCash','-EBMAimedStretch','-EBMStreetCar','-EBMDevTravel','-ExecCmds="t.MaxFPS 42,BugItGo 183840 23600 990 0 90 0,Walk"')
Start-Process $u -ArgumentList $v -WorkingDirectory $p -WindowStyle Normal

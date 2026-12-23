$ErrorActionPreference='Stop'
$p=Split-Path $PSScriptRoot -Parent
if(Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue){throw 'Close the other Unreal game first.'}
$r=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'HostileArtReceipt.json') -Raw|ConvertFrom-Json
if($r.map -notmatch 'AssetShowroomHostileCityF$' -or $r.actors -ne 237 -or $r.checks.Count -ne 69 -or @($r.checks|Where-Object {-not $_.clear}).Count -ne 0){throw 'Art verification missing'}
foreach($it in @(@($r.source,$r.source_sha256),@($r.map,$r.sha256))){
 $file=Join-Path "$p\Content" ($it[0].Substring(6)+'.umap')
 if((Get-FileHash -LiteralPath ('\\?\'+$file)).Hash -ne $it[1]){throw 'Map hash mismatch'}
}
$u=Join-Path $HOME 'Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe'
$v=@(('"'+$p+'\ElasticBandManV2.uproject"'),$r.map,'-game','-windowed','-ResX=1280','-ResY=720','-d3d12','-sm6','-NoP4','-NoLiveCoding','-NoSplash','-EBMRoofPilot','-EBMBuildingInteractions','-EBMSkiPreviewCash','-EBMAimedStretch','-EBMStreetCar','-EBMDevTravel','-ExecCmds="t.MaxFPS 42,BugItGo 183840 23600 990 0 90 0,Walk"')
Start-Process $u -ArgumentList $v -WorkingDirectory $p -WindowStyle Normal

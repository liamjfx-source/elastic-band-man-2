param([switch]$Coffee)
$ErrorActionPreference='Stop'
$p=Split-Path $PSScriptRoot -Parent
if(Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue){throw 'Close the other Blackwater or Unreal window first.'}
$r=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'AstraStorefrontReceipt.json') -Raw|ConvertFrom-Json
if(@($r.placements).Count -ne 25 -or @($r.imported).Count -ne 18 -or @($r.post|Where-Object {-not $_.clear}).Count -or @($r.post).Count -ne 10 -or $r.map -notmatch 'AllRidesShopArtB$'){throw 'Missing native shop proof'}
$file=Join-Path "$p\Content" ($r.map.Substring(6)+'.umap')
if((Get-FileHash -LiteralPath $file).Hash -ne $r.sha256){throw 'Verified map changed'}
$xyz='1120 56525 2365 0 180 0'
if($Coffee){$xyz='24700 8050 165.49 0 -130 0'}
$u=Join-Path $HOME 'Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe'
$v=@(('"'+$p+'\ElasticBandManV2.uproject"'),$r.map,'-game','-windowed','-ResX=1280','-ResY=720','-d3d12','-sm6','-NoP4','-NoLiveCoding','-NoSplash','-EBMRoofPilot','-EBMBuildingInteractions','-EBMSkiPreviewCash','-EBMAimedStretch','-EBMStreetCar','-EBMDevTravel',('-ExecCmds="t.MaxFPS 42,BugItGo '+$xyz+',Walk"'))
Start-Process $u -ArgumentList $v -WorkingDirectory $p -WindowStyle Normal

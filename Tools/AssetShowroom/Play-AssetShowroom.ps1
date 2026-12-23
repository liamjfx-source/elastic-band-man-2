param([switch]$Smoke)
$ErrorActionPreference='Stop'
$p=Split-Path $PSScriptRoot -Parent
if(Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue){throw 'Close the other Unreal or Blackwater game first.'}
$r=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'AssetShowroomReceipt.json') -Raw|ConvertFrom-Json
$c=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'AssetShowroomCatalog.json') -Raw|ConvertFrom-Json
if($r.assets -ne $c.total -or $c.total -lt 2460 -or @($c.rooms).Count -ne 12 -or @($r.floor_checks|Where-Object {-not $_.clear}).Count -or @($r.floor_checks).Count -ne 39){throw 'Missing showroom verification'}
if($r.map -notmatch 'AllRidesAssetShowroomA$'){throw 'Wrong showroom map'}
$file=Join-Path "$p\Content" ($r.map.Substring(6)+'.umap')
if((Get-FileHash -LiteralPath ('\\?\'+$file)).Hash -ne $r.sha256){throw 'Showroom map changed'}
if((Get-FileHash -LiteralPath (Join-Path $p 'Content\Generated\AssetShowroom\M_ShowroomReadableText.uasset')).Hash -ne $r.label_material_sha256){throw 'Showroom label material changed'}
if((Get-FileHash -LiteralPath (Join-Path $p 'Content\Generated\AssetShowroom\M_ShowroomCeilingPanel.uasset')).Hash -ne $r.ceiling_material_sha256){throw 'Showroom ceiling material changed'}
$xyz=($r.spawn|ForEach-Object {([double]$_).ToString([Globalization.CultureInfo]::InvariantCulture)}) -join ' '
$u=Join-Path $HOME 'Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe'
$v=@(('"'+$p+'\ElasticBandManV2.uproject"'),$r.map,'-game','-windowed','-ResX=1280','-ResY=720','-d3d12','-sm6','-NoP4','-NoLiveCoding','-NoSplash','-EBMRoofPilot','-EBMBuildingInteractions','-EBMSkiPreviewCash','-EBMAimedStretch','-EBMStreetCar','-EBMDevTravel',('-ExecCmds="t.MaxFPS 42,BugItGo '+$xyz+' 0 90 0,Walk"'))
if($Smoke){$v+='-EBMShowroomSmoke'}
Start-Process $u -ArgumentList $v -WorkingDirectory $p -WindowStyle Normal

param([switch]$Coaster,[switch]$Monument)
$ErrorActionPreference='Stop'
$p=Split-Path $PSScriptRoot -Parent
if(Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue){throw 'Close the other Blackwater or Unreal window first.'}
$r=Get-Content (Join-Path $PSScriptRoot 'RivercrestArcadeReceipt.json') -Raw|ConvertFrom-Json
if($r.map -notmatch 'RivercrestResortArcade' -or $r.arcade.arcade_cabinets -lt 25){throw 'Arcade not generated.'}
$pos=$r.arcade.entrance; $map=$r.map
$receipt=Join-Path $PSScriptRoot 'MonumentNativeReceipt.json'
if(Test-Path -LiteralPath $receipt){$m=Get-Content -LiteralPath $receipt -Raw|ConvertFrom-Json;if($m.world -match 'RivercrestResortArcade'){$map=$m.world}}
$final=Join-Path $PSScriptRoot 'RivercrestFinalReceipt.json'
if(Test-Path -LiteralPath $final){$z=Get-Content -LiteralPath $final -Raw|ConvertFrom-Json;if($z.world -match 'RivercrestResortArcade'){$map=$z.world;$m=$z}}
$grand=Join-Path $PSScriptRoot 'RivercrestGrandReceipt.json'
if(Test-Path -LiteralPath $grand){$z=Get-Content -LiteralPath $grand -Raw|ConvertFrom-Json;if($z.world -match 'RivercrestResortArcade'){$map=$z.world;$m=$z}}
$polish=Join-Path $PSScriptRoot 'RivercrestGrandFinalReceipt.json'
if(Test-Path -LiteralPath $polish){$z=Get-Content -LiteralPath $polish -Raw|ConvertFrom-Json;if($z.world -match 'RivercrestResortArcade'){$map=$z.world;$m=$z}}
if($Coaster){$pos=$r.grand_coaster.entrance}
if($Monument){if(!$m){throw 'Monument not generated.'};$pos=$m.camera}
if(!$pos -or $pos.Count -ne 6){throw 'Missing entrance position.'}
$u="$HOME\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
$xyz=($pos|ForEach-Object {([double]$_).ToString([Globalization.CultureInfo]::InvariantCulture)}) -join ' '
$v=@(('"'+$p+'\ElasticBandManV2.uproject"'),$map,'-game','-windowed','-ResX=1280','-ResY=720','-d3d12','-sm6','-NoP4','-NoLiveCoding','-NoSplash','-EBMRoofPilot','-EBMBuildingInteractions','-EBMSkiPreviewCash','-EBMAimedStretch','-EBMStreetCar','-EBMDevTravel',('-ExecCmds="t.MaxFPS 42,BugItGo '+$xyz+',Walk"'))
Start-Process $u -ArgumentList $v -WorkingDirectory $p -WindowStyle Normal

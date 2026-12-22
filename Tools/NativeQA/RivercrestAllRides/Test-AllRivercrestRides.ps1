param(
 [Parameter(Mandatory=$true)][string]$Project,
 [Parameter(Mandatory=$true)][string]$Map,
 [ValidateSet('All','Dry','Slides','Coaster')][string]$Only='All',
 [string]$Unreal=(Join-Path $HOME 'Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe')
)
$ErrorActionPreference='Stop'
$Project=(Resolve-Path -LiteralPath $Project).Path
if(-not (Test-Path -LiteralPath (Join-Path $Project 'ElasticBandManV2.uproject'))){throw 'Not an Elastic Band Man V2 project'}
if($Map -notmatch '^/Game/Maps/.+RivercrestResortArcade.*$'){throw 'Unexpected map: '+$Map}
if(-not (Test-Path -LiteralPath (Join-Path (Join-Path $Project 'Content') ($Map.Substring(6)+'.umap')))){throw 'Map file absent'}
if(-not (Test-Path -LiteralPath $Unreal)){throw 'Unreal not found'}
$specs=@(
 @{Name='Dry';Flag='-EBMAllRivercrestDryRidesSmoke';Success='EBM_DRY_RIDES_PASS passed=14 tagged=14 decoded=14';Spawn='4838 59047 2196.59148 0 0 0';Seconds=100},
 @{Name='Slides';Flag='-EBMRivercrestSlideSmoke';Success='EBM_RIVERCREST_SLIDES_PASS count=20 boarded=20 completed=20 splash_exits=20';Spawn='4838 59047 2196.59148 0 0 0';Seconds=100},
 @{Name='Coaster';Flag='-EBMRivercrestCoasterSmoke';Success='EBM_RIVERCREST_COASTER_PASS start_floor=1 boarded=1 seated=1 train_moved=1 station_exit=1';Spawn='28620 53545 1104.7185371265616 0 0 0';Seconds=210}
)
$results=@()
foreach($spec in $specs){
 if($Only -ne 'All' -and $Only -ne $spec.Name){continue}
 if(Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue){throw 'Close the other game/editor before native tests.'}
 $log=Join-Path $Project ('Saved\RivercrestAllRides'+$spec.Name+'Smoke.log')
 $cmdLine=@(('"'+(Join-Path $Project 'ElasticBandManV2.uproject')+'"'),$Map,
 '-game','-NullRHI','-NoCrashDialog','-NoCrashReports','-windowed','-NoP4','-NoSplash','-NoLiveCoding',
 '-EBMRoofPilot','-EBMBuildingInteractions','-EBMAimedStretch','-EBMDevTravel','-EBMStreetCar',
 $spec.Flag,'-benchmark',('-seconds='+$spec.Seconds),'-fps=30',
 ('-abslog="'+$log+'"'),('-ExecCmds="BugItGo '+$spec.Spawn+',Walk"'))
 $proc=Start-Process $Unreal -ArgumentList $cmdLine -WorkingDirectory $Project -WindowStyle Hidden -PassThru
 if(-not $proc.WaitForExit(240000)){throw ('Test process timed out: '+$proc.Id+'; leave it for explicit inspection')}
 $match=Select-String -LiteralPath $log -SimpleMatch $spec.Success | Select-Object -Last 1
 $pass=$proc.ExitCode -eq 0 -and $null -ne $match
 $row=[pscustomobject]@{name=$spec.Name;exit=$proc.ExitCode;passed=$pass;receipt=if($match){$match.Line}else{''}}
 $results+= $row
 $row|Format-List
 if(!$pass){Get-Content -LiteralPath $log -Tail 30;throw ('Smoke failed: '+$spec.Name)}
}
$results|ConvertTo-Json -Depth 4|Set-Content -LiteralPath (Join-Path $Project ('Saved\RivercrestAllRidesSmoke'+$Only+'.json')) -Encoding utf8


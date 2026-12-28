[CmdletBinding()]
param(
    [ValidateSet('Verify','Build','Materials','Ride','Connection','ConnectionTest','ConnectionExit','ConnectionLoop','ConnectionMap','Smoke','RoundTrip','Timetable','Controls','Matrix','Views','CabViews','RouteMap','Panorama','Platforms','Ramps','Film','Profile')]
    [string]$Mode='Ride',
    [ValidateSet('Auto','Light','Polaris')]
    [string]$Stock='Auto',
    [ValidateSet('Aisle','Original')]
    [string]$Cabin='Aisle',
    [ValidateSet('Original','PBR','Snow')]
    [string]$Finish='Original',
    [ValidateSet('Auto','Open','Woodland')]
    [string]$Scenery='Auto',
    [ValidateSet('Original','Train')][string]$Pose='Original',
    [ValidateSet('Walk','Direct')][string]$Approach='Walk',
    [switch]$SeatScan,
    [switch]$WalkMap,
    [switch]$Fast5,
    [switch]$Signals,
    [string]$Python='python',
    [string]$EngineRoot=$env:UE_5_9_ROOT
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$project = Join-Path $PSScriptRoot 'ElasticBandManV2.uproject'
$manifest = Join-Path $PSScriptRoot 'R48-FILES.json'
if (!(Test-Path -LiteralPath $manifest -PathType Leaf)) { throw 'Use the extracted R48-Train-Trial folder.' }
$receipt = Get-Content -Raw -LiteralPath $manifest | ConvertFrom-Json
if ($receipt.schema -ne 1 -or $receipt.build -ne 'R48-Train-Trial' -or $receipt.files.Count -lt 20) {
    throw 'Incomplete trial manifest'
}
$validated=@{}
foreach ($item in $receipt.files) {
    if ($item.path -match '(^[\\/]|[:\\]|\.\.)' -or $validated.ContainsKey($item.path)) {
        throw "Unsafe or duplicate relative file name $($item.path)"
    }
    $file=Join-Path $PSScriptRoot $item.path
    # The private map can use deep package paths. Keep logical package
    # names unchanged and extend only the local absolute I/O path.
    if ($file.Length -ge 240 -and [Environment]::OSVersion.Platform -eq [PlatformID]::Win32NT) {
        if ($file -notmatch '^[A-Za-z]:[\\/]') { throw 'Use a local drive for deep package paths.' }
        $file='\\?\'+$file.Replace('/','\')
    }
    $entry=[System.IO.FileInfo]::new($file)
    if (!$entry.Exists -or ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) -or
        $entry.Length -ne $item.bytes) { throw "Changed or incomplete input $($item.path)" }
    $stream=$entry.OpenRead()
    try { $digest=(Get-FileHash -InputStream $stream -Algorithm SHA256).Hash }
    finally { $stream.Dispose() }
    if ($digest -ne $item.sha256) {
        throw "Changed or incomplete input $($item.path)"
    }
    $validated.Add($item.path,$true)
}
foreach ($required in @('ElasticBandManV2.uproject','Check-R48Log.ps1','Run-R48.ps1','Content/RailTrial/R48Ground.r48',
        'Source/ElasticBandManV2/AlpineRail/RailProfile.inl',
        'Source/ElasticBandManV2/AlpineRail/EBMGornergratRail.cpp','SOURCES.md')) {
    if (!$validated.ContainsKey($required)) { throw "Missing required entry $required" }
}
$hasModel=$validated.ContainsKey('Content/RailTrial/POLARIS.r48v')
$coil=$validated.ContainsKey('Source/ElasticBandManV2/AlpineRail/R48Coil.h')
if ($coil -and (!$validated.ContainsKey('Source/ElasticBandManV2/EBMCoilAnim.cpp') -or
    !$validated.ContainsKey('Source/ElasticBandManV2/AlpineRail/R48Footing.h') -or
    !$validated.ContainsKey('Content/Characters/ClassicCoil/AN_Coil_Lift.uasset'))) {
    throw 'The private character trial is incomplete.'
}
if ($Stock -eq 'Auto') { $Stock=if ($hasModel) {'Polaris'} else {'Light'} }
$link=$Mode -in @('Connection','ConnectionTest','ConnectionExit','ConnectionLoop','ConnectionMap')
$combined=$validated.ContainsKey('Content/RailTrial/R48Transfer.path')
if ($combined) {
    if (!$coil -or !$receipt.private -or !$receipt.transfer.trial_only -or
        $receipt.transfer.placement_authorised -or $receipt.transfer.accessible_walk_approved -or
        $receipt.transfer.level -cnotmatch '^/Game/Maps/(?:[A-Za-z0-9_]+/)*AlpineSkiTrade[A-Za-z0-9_]*$' -or
        $receipt.transfer.walk -cnotmatch '^[0-9a-f]{32}$' -or
        $receipt.transfer.map_sha256 -cnotmatch '^[0-9a-f]{64}$' -or
        !$validated.ContainsKey('Source/ElasticBandManV2/AlpineRail/R48Transfer.cpp')) {
        throw 'Invalid private connection.'
    }
    $ridgeFile='Content/'+$receipt.transfer.level.Substring(6)+'.umap'
    $levels=@($receipt.files | Where-Object { $_.path -like '*.umap' })
    if ($levels.Count -ne 1 -or $levels[0].path -cne $ridgeFile -or
        $levels[0].sha256 -cne $receipt.transfer.map_sha256) { throw 'Expected one matching private map.' }
    $guide=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'Content/RailTrial/R48Transfer.path')
    $stamp="R48C1 $($receipt.transfer.level) $($receipt.transfer.map_sha256) $($receipt.transfer.walk)"
    if ($guide.Count -ne 7+$receipt.transfer.points -or $guide[0] -cne $stamp -or
        $receipt.transfer.length_cm -lt 1000 -or $receipt.transfer.length_cm -gt 24000) {
        throw 'Measured route mismatch.'
    }
    $atlas=$validated.ContainsKey('Source/ElasticBandManV2/AlpineRail/R48VillageAtlas.inl')
    if ($atlas -ne ($receipt.transfer.PSObject.Properties.Name -contains 'atlas')) {
        throw 'Atlas entry disagrees with staged source.'
    }
    if ($atlas) {
        $guideCode=$receipt.files | Where-Object { $_.path -ceq 'Source/ElasticBandManV2/AlpineRail/R48VillageAtlas.inl' }
        if (!$validated.ContainsKey('Source/ElasticBandManV2/AlpineRail/R48GateGuide.h') -or
            !$validated.ContainsKey('Source/ElasticBandManV2/AlpineRail/R48VillageReview.inl') -or
            !$validated.ContainsKey('Source/ElasticBandManV2/EBMUnifiedAtlas.h') -or
            !$validated.ContainsKey('Source/ElasticBandManV2/EBMUnifiedAtlas.cpp') -or
            $receipt.transfer.atlas.source -cne '4958fb0d2f37279d66b9b61790e2f483eb1e662b' -or
            $receipt.transfer.atlas.overlay -cne $guideCode.sha256) {
            throw 'Incomplete High Ridge atlas adapter.'
        }
        Write-Host 'Verified #33 UnifiedAtlas transfer view. M to open, R for railway entrances.'
    }
    Write-Host 'Verified a local High Ridge return path. The walk is steep. A direct transfer is available.'
}
if ($link -and (!$combined -or $Stock -ne 'Polaris')) {
    throw 'Connection requires the private combined trial and POLARIS.'
}
if ($Mode -in @('ConnectionLoop','ConnectionMap')) { $Approach='Direct' }
if ($Mode -eq 'ConnectionMap' -and !$atlas) { throw 'ConnectionMap requires the --atlas variant.' }
if ($Approach -eq 'Direct' -and $Mode -notin @('ConnectionTest','ConnectionExit','ConnectionLoop','ConnectionMap')) {
    throw 'Direct route selection is for connection tests. Choose either gate during play.'
}
$seatSource=$validated.ContainsKey('Pose/AN_Coil_R48Seat.fbx')
if ($seatSource -ne $validated.ContainsKey('prepare_seat.py') -or
    ($seatSource -and (!$coil -or $receipt.seat -ne 'AN_Coil_R48Seat'))) {
    throw 'Inconsistent train animation manifest.'
}
if ($Pose -eq 'Train' -and (!$seatSource -or !$coil -or $Stock -ne 'Polaris')) {
    throw 'Train pose requires an isolated POLARIS candidate with the new seat clip.'
}
if ($Mode -eq 'Panorama' -and ($Stock -ne 'Polaris' -or $Finish -eq 'Original' -or
        !$validated.ContainsKey('Source/ElasticBandManV2/AlpineRail/RailVista.h') -or
        !$validated.ContainsKey('Source/ElasticBandManV2/AlpineRail/R48Panorama.inl'))) {
    throw 'Panorama requires the new POLARIS project with prepared PBR or Snow.'
}
if ($Fast5 -and $Mode -notin @('Ride','Connection')) {
    throw 'Fast5 is for manual Ride or Connection only.'
}
if ($Mode -eq 'CabViews') { $Signals=$true }
if ($Signals -and ($Stock -ne 'Polaris' -or $Finish -eq 'Original' -or
        !$validated.ContainsKey('Source/ElasticBandManV2/AlpineRail/R48Cab.h'))) {
    throw 'Cab signals require POLARIS and either PBR or Snow with the new source.'
}
if ($WalkMap -and ($Mode -ne 'Ramps' -or
        !$validated.ContainsKey('Source/ElasticBandManV2/AlpineRail/R48RouteUI.h') -or
        !$validated.ContainsKey('Source/ElasticBandManV2/AlpineRail/R48Deck.inl'))) {
    throw 'WalkMap requires the Ramps trial with the route map.'
}
if ($SeatScan -and (!$coil -or $Stock -ne 'Polaris' -or
    ($Mode -ne 'Views' -and ($Pose -ne 'Train' -or $Mode -notin @('Platforms','Ramps'))))) {
    throw 'SeatScan requires private POLARIS Views or fitted Platforms or Ramps.'
}
if ($Stock -eq 'Polaris' -and (!$hasModel -or !$validated.ContainsKey('prepare_finishes.py'))) {
    throw 'This source package has no POLARIS model. Use the detailed archive or select Light.'
}
$grove=@('Content/RailTrial/R48Forest.r48f','Provenance/rail_stand.json','Provenance/rail_woodland.json',
    'Source/ElasticBandManV2/AlpineRail/R48Forest.cpp','Source/ElasticBandManV2/AlpineRail/R48Forest.h',
    'Source/ElasticBandManV2/AlpineRail/R48ForestFormat.h','Source/ElasticBandManV2/AlpineRail/R48Canopy.h',
    'Source/ElasticBandManV2/AlpineRail/R48Scree.h')
$found=@($grove | Where-Object { $validated.ContainsKey($_) }).Count
if ($found -gt 0 -and $found -ne $grove.Count) { throw 'Incomplete forest trial.' }
if ($Scenery -eq 'Auto') {
    $Scenery=if ($found -and $Stock -eq 'Polaris') {'Woodland'} else {'Open'}
}
if ($Scenery -eq 'Woodland' -and (!$found -or $Stock -ne 'Polaris')) {
    throw 'Woodland requires the scenic archive and POLARIS. Select Open for the base route.'
}
$forest=$Scenery -eq 'Woodland'
if ($Mode -eq 'Film' -and (!$forest -or $Stock -ne 'Polaris' -or $Finish -eq 'Original' -or
        !$validated.ContainsKey('ride_movie.py') -or
        !$validated.ContainsKey('Source/ElasticBandManV2/AlpineRail/R48Film.inl'))) {
    throw 'Film uses the scenic project, POLARIS, and prepared PBR or Snow.'
}
if ($Finish -ne 'Original' -and $Stock -ne 'Polaris') { throw 'PBR requires POLARIS.' }
if ($Finish -eq 'Snow' -and !$forest) { throw 'Snow requires Woodland.' }
if ($Mode -eq 'Materials' -and $Stock -ne 'Polaris') { throw 'Materials requires POLARIS.' }
if ($Stock -ne 'Polaris' -and $Cabin -eq 'Original') { throw 'Cabin comparison needs POLARIS.' }
Write-Host "R48 input verification passed on $($validated.Count) files. Stock $Stock. Scenery $Scenery."
if ($Mode -eq 'Verify') { return }
if ([Environment]::OSVersion.Platform -ne [PlatformID]::Win32NT) {
    throw 'The native launcher needs Windows with UE 5.9 and its Win64 C++ build tools.'
}
if ($Mode -eq 'Film') {
    $drive=[System.IO.DriveInfo]::new([System.IO.Path]::GetPathRoot($PSScriptRoot))
    if ($drive.AvailableFreeSpace -lt 5GB) { throw 'Allow at least 5 GiB for the new game frames and recording.' }
    & $Python -B -c "import sys, PIL.Image; assert sys.version_info >= (3,11)"
    if ($LASTEXITCODE -ne 0) { throw 'Use the existing Python 3.11+ installation with Pillow.' }
}
if (Get-Process -Name 'UnrealEditor','UnrealEditor-Cmd' -ErrorAction SilentlyContinue) {
    throw 'The native slot is occupied. Leave the existing session open and use the next coordinated slot.'
}
if (!$EngineRoot) {
    $value=Get-ItemProperty -Path 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.9' -ErrorAction SilentlyContinue
    if ($value) { $EngineRoot=$value.InstalledDirectory }
}
if (!$EngineRoot) { $EngineRoot=Join-Path $env:ProgramFiles 'Epic Games\UE_5.9' }
$editor=Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$build=Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$version=Join-Path $EngineRoot 'Engine\Build\Build.version'
foreach ($path in @($build,$editor,$version)) {
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing $path. Supply -EngineRoot pointing to UE 5.9." }
}
$v=Get-Content -Raw -LiteralPath $version | ConvertFrom-Json
if ($v.MajorVersion -ne 5 -or $v.MinorVersion -ne 9) { throw 'Expected an approved UE 5.9 install.' }
$logs=Join-Path $PSScriptRoot 'Saved\Logs'
New-Item -ItemType Directory -Force -Path $logs | Out-Null
$run=(Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff')
$log=Join-Path $logs "Rail-$Mode-$run.log"
$buildLog=Join-Path $logs "Rail-Build-$run.txt"
Write-Host "Building the isolated railway in $PSScriptRoot"
& $build ElasticBandManV2Editor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -NoEngineChanges |
    Tee-Object -FilePath $buildLog
if ($LASTEXITCODE -ne 0) { throw "Win64 compilation failed. See $buildLog" }
if ($Mode -eq 'Build') { return }
$paintAsset=Join-Path $PSScriptRoot 'Content\RailTrial\Finishes\M_R48_Paint.uasset'
$glassAsset=Join-Path $PSScriptRoot 'Content\RailTrial\Finishes\M_R48_Glass.uasset'
$slopeAsset=Join-Path $PSScriptRoot 'Content\RailTrial\Finishes\M_R48_Slope.uasset'
$seatAsset=Join-Path $PSScriptRoot 'Content\RailTrial\Passenger\AN_Coil_R48Seat.uasset'
$hasSeat=Test-Path -LiteralPath $seatAsset -PathType Leaf
$hasSlope=Test-Path -LiteralPath $slopeAsset -PathType Leaf
$hasPaint=Test-Path -LiteralPath $paintAsset -PathType Leaf
$hasGlass=Test-Path -LiteralPath $glassAsset -PathType Leaf
if ($Mode -eq 'Materials') {
    $expected=if ($found) {3} else {2}
    if ($hasGlass -or $hasPaint -or $hasSlope -or $hasSeat) { throw 'Finishes already present. Use a clean trial for regeneration.' }
    $commandlet=Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    $script=Join-Path $PSScriptRoot 'prepare_finishes.py'
    $job=@(('"{0}"' -f $project),'-run=pythonscript',('-script="{0}"' -f $script),
        '-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities','-DisablePlugins=AndroidFileServer','-unattended','-NoSplash',
        '-NoLiveCoding','-NoSound','-AllowCommandletRendering','-d3d12','-sm6',('-abslog="{0}"' -f $log))
    $process=Start-Process -FilePath $commandlet -WorkingDirectory $PSScriptRoot -ArgumentList $job -PassThru
    if (!$process.WaitForExit(900000)) { throw "Timed out. Inspect PID $($process.Id) and $log. No process was terminated." }
    if ($process.ExitCode -ne 0 -or !(Test-Path -LiteralPath $paintAsset -PathType Leaf) -or
        !(Test-Path -LiteralPath $glassAsset -PathType Leaf) -or
        ($found -gt 0 -and !(Test-Path -LiteralPath $slopeAsset -PathType Leaf)) -or
        (Get-Content -Raw -LiteralPath $log) -notmatch "EBM_R48_MATERIALS count=$expected\b") {
        throw "Material generation failed. Use a clean trial copy. See $log"
    }
    if ($seatSource -and (!(Test-Path -LiteralPath $seatAsset -PathType Leaf) -or
        (Get-Content -Raw -LiteralPath $log) -notmatch 'EBM_R48_POSE_IMPORTED skeleton=1 duration_ms=2400\b')) {
        throw "Train animation import unverified. Keep the previous trial. See $log"
    }
    Write-Host "$expected local R48 materials generated in this trial."
    return
}
if ($Pose -eq 'Train' -and !$hasSeat) { throw 'Run Materials before selecting the train pose.' }
if ($Stock -eq 'Polaris' -and (($hasPaint -ne $hasGlass) -or ($forest -and ($hasSlope -ne $hasGlass)))) {
    throw 'Partial material result. Use a clean trial or select Light.'
}
if ($Finish -ne 'Original' -and !($hasGlass -and $hasPaint)) {
    throw 'Use Materials in this fresh POLARIS trial before selecting PBR or Snow.'
}
$arguments=@(('"{0}"' -f $project),'/Engine/Maps/Entry?game=/Script/ElasticBandManV2.EBMGornergratMode',
    '-game','-EBMRailBench','-DisablePlugins=AndroidFileServer','-windowed','-ResX=1440','-ResY=900','-NoSplash','-NoLiveCoding',
    ('-abslog="{0}"' -f $log))
if ($Stock -eq 'Polaris') { $arguments+='-EBMRailPolaris' }
if ($Finish -ne 'Original') { $arguments+='-EBMRailPBR' }
if ($Finish -eq 'Snow') { $arguments+='-EBMRailSnowFill' }
if ($Cabin -eq 'Original') { $arguments+='-EBMRailOriginalLights' }
if ($Pose -eq 'Train') { $arguments+='-EBMRailFitted' }
if ($SeatScan) { $arguments+='-EBMRailSeatScan' }
if ($Signals) { $arguments+='-EBMRailSignals' }
if ($Fast5) {
    $arguments+='-EBMRailFast5'
    Write-Host '5x moving time, standard doors and station waits. Full trip about 7 min 37 s from closing.'
}
if ($Mode -eq 'CabViews') { $arguments+='-EBMRailCabStudy' }
if ($coil) { $arguments+='-EBMClassicCoil' }
if ($forest) { $arguments+='-EBMRailForest' }
$proofFolder=''
if ($link) {
    $arguments[1]=$receipt.transfer.level+'?game=/Script/ElasticBandManV2.R48TransferMode'
    $arguments+=@('-EBMRailConnect','-NoP4','-NoAutoSave')
    if ($Approach -eq 'Direct') { $arguments+='-EBMRailDirect' }
    if ($Mode -eq 'ConnectionExit') { $arguments+='-EBMRailWalkExit' }
    if ($Mode -eq 'ConnectionLoop') { $arguments+='-EBMRailLoop' }
    if ($Mode -eq 'ConnectionMap') {
        $proof=[guid]::NewGuid().ToString('N').ToUpperInvariant()
        $proofFolder=Join-Path $PSScriptRoot "Saved\R48\Views\$proof"
        if (Test-Path -LiteralPath $proofFolder) { throw 'Use a fresh atlas identifier.' }
        $arguments+=@('-EBMRailGateStudy',"-EBMRailProof=$proof")
    }
}
if ($Mode -notin @('Ride','Connection')) {
    $arguments+=@('-unattended','-NoSound','-EBMRailExit')
    if ($Mode -in @('Smoke','ConnectionTest','ConnectionExit','ConnectionLoop','ConnectionMap')) { $arguments+='-EBMRailSmoke' }
    elseif ($Mode -eq 'Controls') { $arguments+='-EBMRailControls' }
    elseif ($Mode -eq 'Matrix') { $arguments+='-EBMRailMatrix' }
    elseif ($Mode -in @('Views','CabViews','RouteMap','Panorama','Platforms','Ramps','Film','Profile')) {
        $proof=[guid]::NewGuid().ToString('N').ToUpperInvariant()
        $proofFolder=Join-Path $PSScriptRoot "Saved\R48\Views\$proof"
        if (Test-Path -LiteralPath $proofFolder) { throw 'Use a fresh view identifier.' }
        $arguments+=@('-EBMRailViews',"-EBMRailProof=$proof")
        if ($Mode -eq 'Panorama') { $arguments+='-EBMRailPanorama' }
        if ($Mode -eq 'RouteMap') { $arguments+='-EBMRailRouteStudy' }
        if ($Mode -eq 'Ramps') { $arguments+='-EBMRailRamps' }
        if ($WalkMap) { $arguments+='-EBMRailWalkMap' }
        if ($Mode -eq 'Platforms') { $arguments+='-EBMRailPlatforms' }
        if ($Mode -eq 'Film') { $arguments+=@('-EBMRailFilm','-UseFixedTimeStep','-FPS=24','-NoVSync') }
        if ($Mode -eq 'Profile') { $arguments+=@('-EBMRailProfile','-NoVSync') }
    }
    elseif ($Mode -eq 'Timetable') {
        $arguments+=@('-EBMRailFull','-EBMRailTimetable')
        Write-Host 'Normal time. Keep this game running for about 67 minutes. Do not pause or send input.'
    }
    else { $arguments+='-EBMRailFull' }
}
Write-Host "Launching $Mode. Engine log $log"
$process=Start-Process -FilePath $editor -WorkingDirectory $PSScriptRoot -ArgumentList $arguments -PassThru
if ($Mode -in @('Ride','Connection')) {
    Write-Host "Window started with PID $($process.Id). Native play has not yet been verified."
    return
}
$waitMs=if ($Mode -eq 'Timetable') {5100000} else {900000}
if (!$process.WaitForExit($waitMs)) { throw "Timed out. Inspect PID $($process.Id) and $log. No process was terminated." }
if ($process.ExitCode -ne 0) { throw "Native exit $($process.ExitCode). See $log" }
$linkArgs=@{}
if ($link) {
    $linkArgs=@{Approach=$Approach;RouteCm=$receipt.transfer.length_cm;RoutePoints=$receipt.transfer.points}
    if ((Get-FileHash -LiteralPath (Join-Path $PSScriptRoot $ridgeFile) -Algorithm SHA256).Hash -ne
        $receipt.transfer.map_sha256) { throw 'Trial map changed. Discard this run.' }
}
& (Join-Path $PSScriptRoot 'Check-R48Log.ps1') @linkArgs -LogPath $log -Mode $Mode -Stock $Stock -Glass:$hasGlass -Coil:$coil -SeatScan:$SeatScan -WalkMap:$WalkMap -Signals:$Signals -Pose $Pose -Forest:$forest -Cabin $Cabin -Finish $Finish -ViewFolder $proofFolder
if ($Mode -eq 'Film') {
    & $Python -B (Join-Path $PSScriptRoot 'ride_movie.py') $proof
    if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath (Join-Path $proofFolder 'Gornergrat-R48.avi') -PathType Leaf)) {
        throw 'Film verification or encoding failed. Keep the original sequence and its log.'
    }
    Write-Host "Inspect all six shots locally in $proofFolder. This is a fixed-step recording with cuts."
}
if ($Mode -eq 'Panorama') { Write-Host "Review both coach sightlines and both directions in $proofFolder" }
if ($Mode -eq 'RouteMap') { Write-Host "Inspect the four route charts in $proofFolder" }
if ($WalkMap) { Write-Host "Check the six on-foot charts against the landings and twelve station views in $proofFolder" }
elseif ($Mode -eq 'Ramps') { Write-Host "Review the six lower landings and twelve station views in $proofFolder" }
if ($Mode -eq 'Platforms') { Write-Host "Review both player views at all six stations in $proofFolder" }
if ($Mode -in @('Views','CabViews')) { Write-Host "Inspect the ten local game frames in $proofFolder" }
if ($Mode -eq 'Profile') { Write-Host "Inspect the six game frames and frame intervals in $proofFolder" }
Write-Host "R48 native scripted $Mode PASS. Keep this log and build receipt with the branch revision."

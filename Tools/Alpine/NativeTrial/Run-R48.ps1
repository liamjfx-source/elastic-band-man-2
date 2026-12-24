[CmdletBinding()]
param(
    [ValidateSet('Verify','Build','Materials','Ride','Smoke','RoundTrip','Timetable','Matrix','Views','Profile')]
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
    [switch]$SeatScan,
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
    $entry=Get-Item -LiteralPath $file -Force
    if (($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) -or
        $entry.Length -ne $item.bytes -or
        (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $item.sha256) {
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
$seatSource=$validated.ContainsKey('Pose/AN_Coil_R48Seat.fbx')
if ($seatSource -ne $validated.ContainsKey('prepare_seat.py') -or
    ($seatSource -and (!$coil -or $receipt.seat -ne 'AN_Coil_R48Seat'))) {
    throw 'Inconsistent train animation manifest.'
}
if ($Pose -eq 'Train' -and (!$seatSource -or !$coil -or $Stock -ne 'Polaris')) {
    throw 'Train pose requires an isolated POLARIS candidate with the new seat clip.'
}
if ($SeatScan -and (!$coil -or $Stock -ne 'Polaris' -or $Mode -ne 'Views')) {
    throw 'SeatScan requires private POLARIS Views.'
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
if ($Finish -ne 'Original' -and $Stock -ne 'Polaris') { throw 'PBR requires POLARIS.' }
if ($Finish -eq 'Snow' -and !$forest) { throw 'Snow requires Woodland.' }
if ($Mode -eq 'Materials' -and $Stock -ne 'Polaris') { throw 'Materials requires POLARIS.' }
if ($Stock -ne 'Polaris' -and $Cabin -eq 'Original') { throw 'Cabin comparison needs POLARIS.' }
Write-Host "R48 input verification passed on $($validated.Count) files. Stock $Stock. Scenery $Scenery."
if ($Mode -eq 'Verify') { return }
if ([Environment]::OSVersion.Platform -ne [PlatformID]::Win32NT) {
    throw 'The native launcher needs Windows with UE 5.9 and its Win64 C++ build tools.'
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
if ($coil) { $arguments+='-EBMClassicCoil' }
if ($forest) { $arguments+='-EBMRailForest' }
$proofFolder=''
if ($Mode -ne 'Ride') {
    $arguments+=@('-unattended','-NoSound','-EBMRailExit')
    if ($Mode -eq 'Smoke') { $arguments+='-EBMRailSmoke' }
    elseif ($Mode -eq 'Matrix') { $arguments+='-EBMRailMatrix' }
    elseif ($Mode -in @('Views','Profile')) {
        $proof=[guid]::NewGuid().ToString('N').ToUpperInvariant()
        $proofFolder=Join-Path $PSScriptRoot "Saved\R48\Views\$proof"
        if (Test-Path -LiteralPath $proofFolder) { throw 'Use a fresh view identifier.' }
        $arguments+=@('-EBMRailViews',"-EBMRailProof=$proof")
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
if ($Mode -eq 'Ride') {
    Write-Host "Window started with PID $($process.Id). Native play has not yet been verified."
    return
}
$waitMs=if ($Mode -eq 'Timetable') {5100000} else {900000}
if (!$process.WaitForExit($waitMs)) { throw "Timed out. Inspect PID $($process.Id) and $log. No process was terminated." }
if ($process.ExitCode -ne 0) { throw "Native exit $($process.ExitCode). See $log" }
& (Join-Path $PSScriptRoot 'Check-R48Log.ps1') -LogPath $log -Mode $Mode -Stock $Stock -Glass:$hasGlass -Coil:$coil -SeatScan:$SeatScan -Pose $Pose -Forest:$forest -Cabin $Cabin -Finish $Finish -ViewFolder $proofFolder
if ($Mode -eq 'Views') { Write-Host "Inspect the ten local game frames in $proofFolder" }
if ($Mode -eq 'Profile') { Write-Host "Inspect the six game frames and frame intervals in $proofFolder" }
Write-Host "R48 native scripted $Mode PASS. Keep this log and build receipt with the branch revision."

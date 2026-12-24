[CmdletBinding()]
param(
    [ValidateSet('Verify','Build','Ride','Smoke','RoundTrip')]
    [string]$Mode='Ride',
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
Write-Host "R48 input verification passed on $($validated.Count) files."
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
$arguments=@(('"{0}"' -f $project),'/Engine/Maps/Entry?game=/Script/ElasticBandManV2.EBMGornergratMode',
    '-game','-EBMRailBench','-windowed','-ResX=1440','-ResY=900','-NoSplash','-NoLiveCoding',
    ('-abslog="{0}"' -f $log))
if ($Mode -ne 'Ride') {
    $arguments+=@('-unattended','-NoSound','-EBMRailExit')
    if ($Mode -eq 'Smoke') { $arguments+='-EBMRailSmoke' }
    else { $arguments+='-EBMRailFull' }
}
Write-Host "Launching $Mode. Engine log $log"
$process=Start-Process -FilePath $editor -WorkingDirectory $PSScriptRoot -ArgumentList $arguments -PassThru
if ($Mode -eq 'Ride') {
    Write-Host "Window started with PID $($process.Id). Native play has not yet been verified."
    return
}
if (!$process.WaitForExit(900000)) { throw "Timed out. Inspect PID $($process.Id) and $log. No process was terminated." }
if ($process.ExitCode -ne 0) { throw "Native exit $($process.ExitCode). See $log" }
& (Join-Path $PSScriptRoot 'Check-R48Log.ps1') -LogPath $log -Mode $Mode
Write-Host "R48 native scripted $Mode PASS. Keep this log and build receipt with the branch revision."

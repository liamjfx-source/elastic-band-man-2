# Standalone collision-only survey. Only the separate private QA copy can run.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Reference,
    [Parameter(Mandatory=$true)][string]$Copy,
    [Parameter(Mandatory=$true)][string]$Level,
    [Parameter(Mandatory=$true)][ValidatePattern('^[A-Fa-f0-9]{64}$')][string]$MapSha256,
    [string]$EngineRoot=$env:UE_5_9_ROOT,
    [string]$Python='python',
    [string]$AccessFrom='',
    [string]$WalkFrom='',
    [ValidateRange(1,3)][int]$Apron=1,
    [switch]$DiagnosticGrade,
    [switch]$Capture
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'

function Assert-R48Slot {
    if (Get-Process -Name 'UnrealEditor','UnrealEditor-Cmd','ElasticBandManV2' -ErrorAction SilentlyContinue) {
        throw 'Native slot is occupied. Leave the other session untouched.'
    }
}

function Invoke-R48Phase([string]$Phase) {
    & $Python -I -B $guard $Phase
    if ($LASTEXITCODE -ne 0) { throw "Site $Phase failed. No site or placement approved." }
}

# Preflight only. The editor commandlet is deliberately not invoked.
& (Join-Path $PSScriptRoot 'Measure-R48Site.ps1') -Reference $Reference -Copy $Copy -Level $Level -MapSha256 $MapSha256
$original=(Get-Item -LiteralPath $Reference).FullName
$trial=(Get-Item -LiteralPath $Copy).FullName
$project=Join-Path $trial 'ElasticBandManV2.uproject'
$guard=Join-Path $PSScriptRoot 'runtime_site.py'
$access=$AccessFrom.Length -gt 0
if ($access -and $AccessFrom -cnotmatch '^[a-f0-9]{32}$') { throw 'Give the original runtime ID.' }
if ($access) { $guard=Join-Path $PSScriptRoot 'access_site.py' }
$walk=$WalkFrom.Length -gt 0
if ($walk -and (!$access -or $WalkFrom -cnotmatch '^[a-f0-9]{32}$')) {
    throw 'Give the original runtime ID and access ID.'
}
if ($DiagnosticGrade -and !$walk) { throw 'DiagnosticGrade is limited to the private pedestrian check.' }
if ($walk) { $guard=Join-Path $PSScriptRoot 'walk_site.py' }
$id=[guid]::NewGuid().ToString('N')
$keys=@{EBM_R48_REFERENCE=$original; EBM_R48_COPY=$trial; EBM_R48_LEVEL=$Level;
        EBM_R48_HASH=$MapSha256.ToLowerInvariant(); EBM_R48_ID=$id}
$old=@{}
if ($access) {
    $keys['EBM_R48_PARENT']=$AccessFrom
    $keys['EBM_R48_CONTROL']=''
}
if ($walk) {
    $keys['EBM_R48_ACCESS']=$WalkFrom
    $keys['EBM_R48_CHOICE']=[string]$Apron
    $keys['EBM_R48_STEEP']=if ($DiagnosticGrade) {'1'} else {'0'}
}
try {
    foreach ($name in $keys.Keys) {
        $old[$name]=[Environment]::GetEnvironmentVariable($name,'Process')
        [Environment]::SetEnvironmentVariable($name,$keys[$name],'Process')
    }
    Invoke-R48Phase 'check'
    if (!$Capture) { return }
    if ([Environment]::OSVersion.Platform -ne [PlatformID]::Win32NT) { throw 'Native Windows slot required.' }
    Assert-R48Slot
    if (!$EngineRoot) { $EngineRoot=Join-Path $env:ProgramFiles 'Epic Games\UE_5.9' }
    $engine=Join-Path $EngineRoot 'Engine'
    $v=Get-Content -LiteralPath (Join-Path $engine 'Build\Build.version') -Raw | ConvertFrom-Json
    if ($v.MajorVersion -ne 5 -or $v.MinorVersion -ne 9) { throw 'Use UE 5.9 for the measurement.' }
    $editor=Join-Path $engine 'Binaries\Win64\UnrealEditor.exe'
    $build=Join-Path $engine 'Build\BatchFiles\Build.bat'
    foreach ($file in @($editor,$build)) {
        if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw 'UE editor and C++ build tools required.' }
    }
    Invoke-R48Phase 'stage'
    $folder=Join-Path $trial 'Saved/R48'
    $prefix=if ($walk) {'Walk'} elseif ($access) {'Access'} else {'Runtime'}
    $log=Join-Path $folder "$prefix-$id.log"
    $out=Join-Path $folder "$prefix-$id.json"
    $buildLog=Join-Path $folder "$prefix-$id-build.txt"
    if ($access -and !$walk) {
        $seal=Get-Content -Raw -LiteralPath (Join-Path $folder "Access-$id.seal") | ConvertFrom-Json
        if ($seal.run -ne $id -or $seal.parent -ne $AccessFrom) { throw 'Access run mismatch.' }
        [Environment]::SetEnvironmentVariable('EBM_R48_CONTROL',[string]$seal.control,'Process')
    }
    if (Test-Path -LiteralPath $buildLog) { throw 'Choose a fresh build receipt.' }
    & $build ElasticBandManV2Editor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -NoEngineChanges |
        Tee-Object -FilePath $buildLog
    if ($LASTEXITCODE -ne 0) { throw "QA-only build failed. Review $buildLog" }
    Invoke-R48Phase 'ready'
    Assert-R48Slot
    $levelUrl=$Level+'?game=/Script/ElasticBandManV2.R48SiteMode'
    $arguments=@(('"{0}"' -f $project),$levelUrl,'-game','-EBMR48SiteRuntime',
        '-unattended','-NoSound','-NoP4','-NoSplash','-NoLiveCoding','-NoAutoSave',
        '-DisablePlugins=AndroidFileServer','-windowed','-ResX=960','-ResY=540',
        '-d3d12','-sm6',('-abslog="{0}"' -f $log))
    if ($access) {
        $arguments[1]=$Level+'?game=/Script/ElasticBandManV2.R48AccessMode'
        $arguments[3]='-EBMR48AccessRuntime'
    }
    if ($walk) {
        $arguments[1]=$Level+'?game=/Script/ElasticBandManV2.R48WalkMode'
        $arguments[3]='-EBMR48WalkRuntime'
    }
    $process=Start-Process -FilePath $editor -WorkingDirectory $trial -ArgumentList $arguments -PassThru
    if (!$process.WaitForExit(1800000)) {
        throw "Check measurement PID $($process.Id) and $log. No process terminated."
    }
    & (Join-Path $PSScriptRoot 'Measure-R48Site.ps1') -Reference $Reference -Copy $Copy -Level $Level -MapSha256 $MapSha256
    if ($process.ExitCode -ne 0) { throw "Game process failed. Discard measurement. See $log" }
    Invoke-R48Phase 'finish'
    $receipt=Get-Content -Raw -LiteralPath $out | ConvertFrom-Json
    if ($receipt.map_sha256 -ne $MapSha256 -or $receipt.run_id -ne $id -or
        $receipt.samples -ne 32761 -or $receipt.protected_routes.Count -ne 21 -or
        !$receipt.copy_map_unchanged -or !$receipt.source_map_unchanged -or
        !$receipt.original_source_and_config_unchanged -or $receipt.placement_authorised -or
        $receipt.join_verified) { throw 'Invalid runtime measurement receipt.' }
    if ($walk) {
        if (!$receipt.walk_verified -or $receipt.access_run -ne $WalkFrom -or
            $receipt.parent_run -ne $AccessFrom -or $receipt.accessible_route_approved) {
            throw 'No verified diagnostic walk.'
        }
    } elseif ($access -and ($receipt.parent_run -ne $AccessFrom -or !$receipt.scored)) {
        throw "Access not established. Retain diagnostics $out, no placement."
    }
    Write-Host "R48 private inspection only. Keep local $out. No placement made."
} finally {
    foreach ($name in $old.Keys) {
        [Environment]::SetEnvironmentVariable($name,$old[$name],'Process')
    }
}

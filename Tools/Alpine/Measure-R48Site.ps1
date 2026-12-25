# Standalone, no-save review of a separately staged High Ridge map.
# The reference project is read only for comparison. It is never launched.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Reference,
    [Parameter(Mandatory=$true)][string]$Copy,
    [Parameter(Mandatory=$true)][string]$Level,
    [Parameter(Mandatory=$true)][ValidatePattern('^[A-Fa-f0-9]{64}$')][string]$MapSha256,
    [string]$EngineRoot=$env:UE_5_9_ROOT,
    [switch]$Capture
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'

function Resolve-R48Local([string]$Path) {
    $entry=Get-Item -LiteralPath $Path -Force
    if ($entry.FullName.StartsWith('\\') -or $entry.FullName.Contains('"')) { throw 'Unusable local path' }
    $resolved=$entry.FullName
    if (!$entry.PSIsContainer) {
        if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Linked file refused' }
        $entry=$entry.Directory
    }
    while ($entry) {
        if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Linked folder refused' }
        $entry=$entry.Parent
    }
    return $resolved
}

$original=Resolve-R48Local $Reference
$trial=Resolve-R48Local $Copy
$ds=[IO.Path]::DirectorySeparatorChar
if ($original -eq $trial -or
    $trial.StartsWith("$original$ds",[StringComparison]::OrdinalIgnoreCase) -or
    $original.StartsWith("$trial$ds",[StringComparison]::OrdinalIgnoreCase)) {
    throw 'Use a separate private QA copy.'
}
if ($Level -cnotmatch '^/Game/Maps/(?:[A-Za-z0-9_]+/)*AlpineSkiTrade[A-Za-z0-9_]*$') {
    throw 'Use the complete current High Ridge package name from a local receipt.'
}
$map='Content/'+$Level.Substring(6)+'.umap'
$maps=@()
foreach ($folder in @($original,$trial)) {
    $project=Resolve-R48Local (Join-Path $folder 'ElasticBandManV2.uproject')
    $path=Resolve-R48Local (Join-Path $folder $map)
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $MapSha256) {
        throw 'Reference and test map must match the exact receipt.'
    }
    $maps+=$path
}
$script=Resolve-R48Local (Join-Path $PSScriptRoot 'capture_high_ridge.py')
$null=Resolve-R48Local (Join-Path $PSScriptRoot 'ridge_site.py')
$null=Resolve-R48Local (Join-Path $PSScriptRoot '../NativeQA/UnifiedAtlas/EBMRegionalCartographyData.inl')
if (!$Capture) { Write-Host 'R48 site inputs agree. No engine started.'; return }
if ([Environment]::OSVersion.Platform -ne [PlatformID]::Win32NT) { throw 'Native Windows slot required.' }
if (Get-Process -Name 'UnrealEditor','UnrealEditor-Cmd','ElasticBandManV2' -ErrorAction SilentlyContinue) {
    throw 'Native slot is occupied. Leave the working instance alone.'
}
if (!$EngineRoot) { $EngineRoot=Join-Path $env:ProgramFiles 'Epic Games\UE_5.9' }
$engine=Join-Path $EngineRoot 'Engine'
$v=Get-Content -LiteralPath (Join-Path $engine 'Build\Build.version') -Raw | ConvertFrom-Json
if ($v.MajorVersion -ne 5 -or $v.MinorVersion -ne 9) { throw 'Use the UE 5.9 native build.' }
$cmd=Join-Path $engine 'Binaries\Win64\UnrealEditor-Cmd.exe'
if (!(Test-Path -LiteralPath $cmd -PathType Leaf)) { throw 'UnrealEditor-Cmd not installed.' }
$id=[guid]::NewGuid().ToString('N')
$saved=Join-Path $trial 'Saved'
if (Test-Path -LiteralPath $saved) { $null=Resolve-R48Local $saved }
$folder=Join-Path $saved 'R48'
if (Test-Path -LiteralPath $folder) { $null=Resolve-R48Local $folder }
else { New-Item -ItemType Directory -Path $folder -Force | Out-Null }
$log=Join-Path $folder "Site-$id.log"
$out=Join-Path $folder "Site-$id.json"
if ((Test-Path -LiteralPath $log) -or (Test-Path -LiteralPath $out)) { throw 'Fresh output required.' }
$arguments=@(('"{0}"' -f $project),'-run=pythonscript',('-script="{0}"' -f $script),
    '-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities','-unattended','-nosplash',
    '-NoSound','-NoP4','-NoLiveCoding','-NullRHI','-NoAutoSave',('-abslog="{0}"' -f $log))
$keys=@{EBM_R48_REFERENCE=$original; EBM_R48_COPY=$trial; EBM_R48_LEVEL=$Level;
        EBM_R48_HASH=$MapSha256.ToLowerInvariant(); EBM_R48_ID=$id}
$old=@{}
try {
    foreach ($name in $keys.Keys) {
        $old[$name]=[Environment]::GetEnvironmentVariable($name,'Process')
        [Environment]::SetEnvironmentVariable($name,$keys[$name],'Process')
    }
    $process=Start-Process -FilePath $cmd -WorkingDirectory $trial -ArgumentList $arguments -PassThru
} finally {
    foreach ($name in $old.Keys) {
        [Environment]::SetEnvironmentVariable($name,$old[$name],'Process')
    }
}
if (!$process.WaitForExit(1800000)) { throw "Check survey PID $($process.Id) and $log. No process terminated." }
foreach ($path in $maps) {
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $MapSha256) {
        throw 'Map changed during survey. Reject result and preserve the prior build.'
    }
}
if ($process.ExitCode -ne 0 -or !(Test-Path -LiteralPath $out -PathType Leaf) -or
    (Get-Content -LiteralPath $log -Raw) -notmatch "EBM_R48_SITE_INSPECTION $id samples=32761") {
    throw "Incomplete UE run or commandlet error. Review $log locally. No placement is authorised."
}
$receipt=Get-Content -Raw -LiteralPath $out | ConvertFrom-Json
if ($receipt.map_sha256 -ne $MapSha256 -or $receipt.run_id -ne $id -or
    $receipt.samples -ne 32761 -or $receipt.protected_routes.Count -ne 21 -or
    !$receipt.copy_map_unchanged -or !$receipt.source_map_unchanged -or
    $receipt.placement_authorised -or $receipt.join_verified) { throw 'Invalid survey receipt.' }
Write-Host "R48 site screening only. Keep the private record $out. No placement made."

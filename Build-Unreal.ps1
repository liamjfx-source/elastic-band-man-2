param(
    [Parameter(Mandatory=$true)][string]$EngineRoot,
    [switch]$Package,
    [string]$AnimationArchive
)
$ErrorActionPreference = 'Stop'
$EngineRoot = (Resolve-Path -LiteralPath $EngineRoot).Path
if ($AnimationArchive) { $AnimationArchive = (Resolve-Path -LiteralPath $AnimationArchive).Path }
Set-Location -LiteralPath $PSScriptRoot
$project = Join-Path $PSScriptRoot 'ElasticBandManV2.uproject'
$batch = Join-Path $EngineRoot 'Engine/Build/BatchFiles'
$editor = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$build = Join-Path $batch 'Build.bat'
if (!(Test-Path -LiteralPath $build -PathType Leaf)) { throw "Missing Unreal build tool: $build" }
if (!$Package -and $AnimationArchive) { throw '-AnimationArchive requires -Package.' }
& $build ElasticBandManV2Editor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw 'Unreal Editor compilation failed.' }
if (!$Package) {
    Write-Host 'Editor target compiled. Asset import and packaging were not requested.'
    return
}
foreach ($path in @($editor,(Join-Path $batch 'RunUAT.bat'))) {
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing Unreal package tool: $path" }
}
if (!$AnimationArchive) { throw 'Provide the approved local character animation ZIP with -AnimationArchive.' }
$archive = $AnimationArchive
$manifest = Get-Content 'Design/release-assets.json' -Raw | ConvertFrom-Json
$entry = $manifest.animationArchive
if (!$entry -or (Get-Item $archive).Length -ne $entry.bytes -or (Get-FileHash $archive -Algorithm SHA256).Hash.ToLower() -ne $entry.sha256) { throw 'Character animation archive failed integrity verification.' }
# Extract into a fresh per-build directory; do not reuse partial/stale extraction.
$character = Join-Path $PSScriptRoot ('Saved/CharacterImport-' + [guid]::NewGuid().ToString('N'))
Expand-Archive -LiteralPath $archive -DestinationPath $character
foreach ($fragment in @('*_character_ue5_mannequin.fbx','*_Walking.fbx','*_Running.fbx')) {
    if (@(Get-ChildItem $character -Filter $fragment -File -Recurse).Count -ne 1) { throw "Expected exactly one FBX matching $fragment" }
}
$env:EBM_CHARACTER_DIR = $character
$env:EBM_STRICT_IMPORT = '1'
$marker = Join-Path $PSScriptRoot 'Saved/EBMImport.ok'
if (Test-Path $marker) { Remove-Item $marker }
& $editor $project "-ExecutePythonScript=$PSScriptRoot/Content/Python/setup_v2.py" -unattended -nop4 -nosplash
if ($LASTEXITCODE -ne 0 -or !(Test-Path $marker)) { throw 'Unreal asset import did not complete; inspect Saved/Logs.' }
$packaged = Join-Path $PSScriptRoot 'Packaged'
$archiveDir = Join-Path $packaged ('Win64-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
& (Join-Path $batch 'RunUAT.bat') BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive "-archivedirectory=$archiveDir" -map=/Game/Maps/Woodland -unattended -utf8output
if ($LASTEXITCODE -ne 0) { throw 'Unreal cooking or packaging failed.' }
$exe = Get-ChildItem $archiveDir -Recurse -Filter 'ElasticBandManV2.exe' | Select-Object -First 1
if (!$exe) { throw 'Packaged game executable not found.' }
$zip = Join-Path $packaged 'ElasticBandManV2-Win64-Development.zip'
Compress-Archive -Path "$archiveDir\*" -DestinationPath $zip -Force
$hash = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLower()
$hash | Set-Content "$zip.sha256" -Encoding ascii
Write-Host "Native development build: $($exe.FullName)"
Write-Host "Package SHA256: $hash. Launch and verify gameplay before publishing."

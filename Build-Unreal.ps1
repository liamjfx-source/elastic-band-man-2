#Requires -Version 5.1
<#
.SYNOPSIS
Build the UE 5.9 Editor target, or test/package a specific existing private V2 map.
.DESCRIPTION
With -Map all compilation and cooking is isolated in a new local -RunRoot child.
-CheckOnly validates inputs without creating files or starting Unreal.
See Design/NativeQA/README.md for examples, evidence levels and rollback.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$EngineRoot,
    [switch]$Package,
    [string]$AnimationArchive,
    [string]$Map,
    [string]$ProjectFile,
    [string]$RunRoot,
    [switch]$CheckOnly,
    [switch]$RunTests,
    [switch]$Playtest
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Tools/NativeQA/NativeQA.ps1')

if (!$Map -and ($Package -or $AnimationArchive -or $ProjectFile -or $RunRoot -or $RunTests -or $Playtest)) {
    throw 'Provide -Map for an existing level. This script no longer generates, imports into or packages a template.'
}
if (!$ProjectFile) { $ProjectFile = Join-Path $PSScriptRoot 'ElasticBandManV2.uproject' }
$ProjectFile = (Resolve-Path -LiteralPath $ProjectFile).ProviderPath
$EngineRoot = (Resolve-Path -LiteralPath $EngineRoot).ProviderPath
Assert-EbmPlainPath $ProjectFile
Assert-EbmPlainPath $EngineRoot
if ([IO.Path]::GetFileName($ProjectFile) -cne 'ElasticBandManV2.uproject') {
    throw 'Expected ElasticBandManV2.uproject.'
}
$root = Split-Path -LiteralPath $ProjectFile
$version = Get-Content -Raw -LiteralPath (Join-Path $EngineRoot 'Engine/Build/Build.version') | ConvertFrom-Json
if ($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 9) {
    throw 'This build lane requires Unreal Engine 5.9.'
}
$batch = Join-Path $EngineRoot 'Engine/Build/BatchFiles'
$build = Join-Path $batch 'Build.bat'
$uat = Join-Path $batch 'RunUAT.bat'
$editor = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$verifier = Join-Path $PSScriptRoot 'Tools/NativeQA/check_world.py'
Assert-EbmFile $build
Assert-EbmFile (Join-Path $root 'Source/ElasticBandManV2Editor.Target.cs')
if ($Map) {
    Assert-EbmFile $editor
    Assert-EbmFile $verifier
    foreach ($item in 'Config/DefaultEngine.ini','Config/DefaultGame.ini','Source/ElasticBandManV2.Target.cs') {
        Assert-EbmFile (Join-Path $root $item)
    }
    if ($Package) { Assert-EbmFile $uat }
    $hashes = Get-EbmWorldFiles $root $Map
    if ($AnimationArchive) {
        $manifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'Design/release-assets.json') -Raw | ConvertFrom-Json
        $entry = $manifest.animationArchive
        Assert-EbmFile $AnimationArchive
        if ((Get-Item -LiteralPath $AnimationArchive).Length -ne $entry.bytes -or (Get-EbmSha $AnimationArchive) -ne $entry.sha256) {
            throw 'Character archive failed size or SHA-256 verification.'
        }
    }
    if (!$RunRoot -and !$CheckOnly) {
        throw 'Set -RunRoot to a private local scratch directory outside the engine and the project.'
    }
    if ($RunRoot) {
        if (!(Test-Path -LiteralPath $RunRoot -PathType Container)) { throw 'RunRoot must be an existing directory.' }
        $RunRoot = (Resolve-Path -LiteralPath $RunRoot).ProviderPath
        Assert-EbmPlainPath $RunRoot
        $separator = [IO.Path]::DirectorySeparatorChar
        foreach ($dir in @($root,$PSScriptRoot,$EngineRoot)) {
            if (($RunRoot + $separator).StartsWith(($dir + $separator), [StringComparison]::OrdinalIgnoreCase)) {
                throw 'RunRoot must be outside both project directories and the engine.'
            }
        }
    }
}
if ($CheckOnly) {
    Write-Host "Checked UE 5.9 inputs. Native build, asset types, gameplay and packaging remain unverified."
    if ($Map) { $hashes }
    return
}

# Serialize two invocations in one user session, including the gap between steps.
$gate = [Threading.Mutex]::new($false, 'EBM_V2_Native_QA')
$held = $false
try {
    try { $held = $gate.WaitOne(0) } catch [Threading.AbandonedMutexException] { $held = $true }
    if (!$held) { throw 'Another EB2 native build or test is active.' }
    Assert-EbmExclusive
    if (!$Map) {
        # Retain the original source-only Editor build command for a clean checkout.
        Invoke-EbmTool $build @('ElasticBandManV2Editor','Win64','Development',"-Project=$ProjectFile",'-WaitMutex','-NoHotReloadFromIDE')
        Write-Host 'Editor target compiled. Asset import and packaging were not requested.'
        return
    }

    $id = [guid]::NewGuid().ToString('N').Substring(0,12)
    $run = Join-Path $RunRoot $id
    $stage = Join-Path $run 'Game'
    $stagedProject = Join-Path $stage 'ElasticBandManV2.uproject'
    $report = Join-Path $run 'receipt.json'
    $result = [ordered]@{
        schema=1; id=$id; startedUtc=[DateTime]::UtcNow.ToString('o')
        engine="$($version.MajorVersion).$($version.MinorVersion).$($version.PatchVersion)"
        changelist=$version.Changelist; map=$Map; inputs=$hashes
        archiveChecked=[bool]$AnimationArchive; phase='stage'; status='incomplete'
        gameplay='unverified'
    }
    if ($AnimationArchive) { $result.animationArchiveSha256 = $entry.sha256 }
    # Never reuse a directory or an existing import marker, report or archive.
    [void](New-Item -ItemType Directory -Path $run)
    Write-Host "Private build and logs: $run"
    try {
        [void][IO.Directory]::CreateDirectory($stage)
        New-EbmSnapshot $root $stage
        Test-EbmSnapshot $stage $hashes
        Set-EbmStagedMap $stage $Map
        $result.inputManifestSha256 = Write-EbmInventory $stage (Join-Path $run 'inputs.sha256')

        $result.phase = 'editor build'
        Invoke-EbmTool $build @('ElasticBandManV2Editor','Win64','Development',"-Project=$stagedProject",
            '-WaitMutex','-NoHotReloadFromIDE') (Join-Path $run 'build.txt')

        $result.phase = 'map and character verification'
        $common = @('-nop4','-nosplash','-NoLiveCoding')
        $headless = $common + @('-unattended','-RenderOffscreen','-nosound')
        $worldReport = Join-Path $run 'world.json'
        $oldMap = $env:EBM_QA_MAP
        $oldReport = $env:EBM_QA_REPORT
        try {
            $env:EBM_QA_MAP = $Map
            $env:EBM_QA_REPORT = $worldReport
            $argsVerify = @($stagedProject,"-ExecutePythonScript=$verifier","-abslog=$run/world.log") + $headless
            Invoke-EbmTool $editor $argsVerify (Join-Path $run 'world.txt')
        } finally {
            $env:EBM_QA_MAP = $oldMap
            $env:EBM_QA_REPORT = $oldReport
        }
        Assert-EbmFile $worldReport
        $world = Get-Content -Raw -LiteralPath $worldReport | ConvertFrom-Json
        if ($world.map -cne $Map -or !$world.skeleton -or $world.schema -ne 1) {
            throw 'The native asset check did not confirm the requested world and skeleton.'
        }
        $result.worldReportSha256 = Get-EbmSha $worldReport

        if ($RunTests) {
            $result.phase = 'native tests'
            $tests = Join-Path $run 'Tests'
            $argsTests = @($stagedProject,$Map,'-ExecCmds=Automation RunTests EBM.; Quit',
                '-TestExit=Automation Test Queue Empty',"-ReportExportPath=$tests","-abslog=$run/tests.log") + $headless
            Invoke-EbmTool $editor $argsTests (Join-Path $run 'tests.txt')
            $result.nativeTestsPassed = Read-EbmTestReport $tests
            $result.testReportSha256 = Get-EbmSha (Join-Path $tests 'index.json')
        }
        if ($Package) {
            $result.phase = 'package'
            $archive = Join-Path $run 'Win64'
            Test-EbmSnapshot $stage $hashes
            Invoke-EbmTool $uat @('BuildCookRun',"-project=$stagedProject",'-noP4','-platform=Win64',
                '-clientconfig=Development','-build','-cook','-stage','-pak','-archive',
                "-archivedirectory=$archive","-map=$Map",'-unattended','-utf8output') (Join-Path $run 'cook.txt')
            $launchers = @(Get-ChildItem -LiteralPath $archive -File -Recurse -Filter 'ElasticBandManV2.exe' |
                Where-Object { $_.FullName -notmatch '[\\/]Binaries[\\/]' })
            $containers = @(Get-ChildItem -LiteralPath $archive -File -Recurse -Filter '*.pak' |
                Where-Object { $_.Length -gt 0 })
            if ($launchers.Count -ne 1 -or !$launchers[0].Length -or !$containers.Count) {
                throw 'Archive lacks a unique launcher or non-empty cooked PAK.'
            }
            $exe = $launchers[0].FullName
            $result.launcher = $exe.Substring($archive.Length + 1).Replace('\','/')
            $result.packageManifestSha256 = Write-EbmInventory $archive (Join-Path $run 'package.sha256')
            Write-Host "Private Development package: $exe"
        }
        if ($Playtest) {
            $result.phase = 'player view'
            $log = Join-Path $run 'player.log'
            # Never use the real player's save profile in a disposable test.
            $profilePath = Join-Path $run 'Profile'
            [void][IO.Directory]::CreateDirectory($profilePath)
            $play = @('-windowed','-ResX=1600','-ResY=900',"-abslog=$log",
                      '-SaveToUserDir',"-UserDir=$profilePath") + $common
            if ($Package) {
                # No URL override: verify the actual packaged default map.
                Invoke-EbmTool $exe $play (Join-Path $run 'player.txt')
            } else {
                Invoke-EbmTool $editor (@($stagedProject,$Map,'-game') + $play) (Join-Path $run 'player.txt')
            }
            Assert-EbmFile $log
            $opened = 'LogWorld:.*Bringing World ' + [regex]::Escape($Map) + '(?:\.|\s)'
            if (!(Select-String -LiteralPath $log -Pattern $opened -Quiet)) {
                throw 'Could not verify the requested world in the player log.'
            }
            if (Select-String -LiteralPath $log -Pattern 'Woodland runtime binding failed:|Fatal error:' -Quiet) {
                throw 'Player log contains a fatal or Woodland binding failure.'
            }
            $result.playerLogSha256 = Get-EbmSha $log
        }
        $result.phase = 'integrity'
        Test-EbmSnapshot $stage $hashes
        Test-EbmSnapshot $root $hashes
        $result.status = 'requested steps passed'
        Write-Host 'Requested steps passed. Review the player route and screenshots before accepting gameplay.'
    } finally {
        $result.finishedUtc = [DateTime]::UtcNow.ToString('o')
        Save-EbmJson $report $result
    }
} finally {
    if ($held) { $gate.ReleaseMutex() }
    $gate.Dispose()
}

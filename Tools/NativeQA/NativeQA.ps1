# Private Win64 QA helpers. These functions never save an Unreal package.
function Assert-EbmFile([string]$Path) {
    if (!(Test-Path -LiteralPath $Path -PathType Leaf)) { throw "Missing file: $Path" }
    if ((Get-Item -Force -LiteralPath $Path).Length -eq 0) { throw "Empty file: $Path" }
}

function Assert-EbmPlainPath([string]$Path) {
    # Windows batch files re-parse metacharacters. Exclude linked roots and
    # junctions so scratch space cannot silently point back at a live project.
    if ($Path -match '[&|<>^%!;"\r\n]') { throw "Unsupported shell character in path: $Path" }
    $item = Get-Item -Force -LiteralPath $Path
    while ($null -ne $item) {
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
            throw "Use real local directories, not links or junctions: $($item.FullName)"
        }
        if ($item.PSIsContainer) { $item = $item.Parent } else { $item = $item.Directory }
    }
}

function Assert-EbmExclusive {
    $busy = @(Get-Process | Where-Object {
        $_.ProcessName -match '^(?:UnrealEditor|UnrealGame|ElasticBandManV2|LiveCodingConsole)(?:-|$)'
    })
    if ($busy.Count) {
        throw "Unreal or Live Coding is active ($($busy.ProcessName -join ', ')). Wait for the host owner to release it."
    }
}

function Get-EbmSha([string]$Path) {
    (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant()
}

function Save-EbmJson([string]$Path, $Data) {
    [IO.File]::WriteAllText($Path, ($Data | ConvertTo-Json -Depth 8), [Text.UTF8Encoding]::new($false))
}

function Get-EbmWorldFiles([string]$Root, [string]$Map) {
    if ($Map -cnotmatch '\A/Game/(?:[a-zA-Z0-9_]+/)*[a-zA-Z0-9_]+\z') {
        throw 'Map must be an exact Unreal package path such as /Game/Maps/Region/Level, without extensions or URL options.'
    }
    $files = [ordered]@{}
    foreach ($rel in @(('Content/' + $Map.Substring(6) + '.umap'),
            'Content/Characters/EBM/EBM_Character.uasset',
            'Content/Characters/EBM/EBM_Walk.uasset',
            'Content/Characters/EBM/EBM_Run.uasset')) {
        $path = Join-Path $Root $rel
        Assert-EbmFile $path
        Assert-EbmPlainPath $path
        # A Git LFS pointer or a truncated download must fail before a long cook.
        $stream = [IO.File]::OpenRead($path)
        try {
            $magic = New-Object byte[] 4
            if ($stream.Read($magic, 0, 4) -ne 4 -or [BitConverter]::ToString($magic) -ne 'C1-83-2A-9E') {
                throw "Expected a saved UE package, not an LFS pointer or partial download: $rel"
            }
        } finally { $stream.Dispose() }
        $files[$rel] = Get-EbmSha $path
    }
    return $files
}

function Test-EbmSnapshot([string]$Root, $Hashes) {
    foreach ($rel in $Hashes.Keys) {
        if ((Get-EbmSha (Join-Path $Root $rel)) -ne $Hashes[$rel]) {
            throw "Source or staged package changed during QA: $rel"
        }
    }
}

function Copy-EbmTree([string]$Source, [string]$Destination) {
    $entry = Get-Item -LiteralPath $Source -Force
    if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) {
        throw "Stage only fully local, non-linked inputs: $Source"
    }
    if (!$entry.PSIsContainer) {
        [IO.File]::Copy($Source, $Destination, $false)
        return
    }
    [void][IO.Directory]::CreateDirectory($Destination)
    foreach ($child in Get-ChildItem -Force -LiteralPath $Source) {
        if ($child.PSIsContainer -and $child.Name -in '.git','.vs','DerivedDataCache','Saved') { continue }
        Copy-EbmTree $child.FullName (Join-Path $Destination $child.Name)
    }
}

function New-EbmSnapshot([string]$Root, [string]$Destination) {
    # Excludes previous build products, raw sources, caches and player saves.
    # Keep installed project plugins intact, including binary-only dependencies.
    foreach ($name in @('ElasticBandManV2.uproject','Source','Config','Content','Build','Plugins','Platforms','Shaders','Resources')) {
        $src = Join-Path $Root $name
        if (Test-Path -LiteralPath $src) { Copy-EbmTree $src (Join-Path $Destination $name) }
    }
}

function Set-EbmStagedMap([string]$Stage, [string]$Map) {
    # Work only on the private copy. Keep display, quality, game mode and
    # packaging settings. The staged build has one explicit entry point.
    $settings = @(
        @('DefaultEngine.ini','/Script/EngineSettings.GameMapsSettings',
          '^\s*GameDefaultMap\s*=', "GameDefaultMap=$Map"),
        @('DefaultGame.ini','/Script/UnrealEd.ProjectPackagingSettings',
          '^\s*[+.!-]?MapsToCook\s*=', ('+MapsToCook=(FilePath="' + $Map + '")'))
    )
    foreach ($row in $settings) {
        $path = Join-Path $Stage ('Config/' + $row[0])
        $section = '[' + $row[1] + ']'
        $inside = $false
        $found = $false
        $lines = [Collections.Generic.List[string]]::new()
        foreach ($line in [IO.File]::ReadAllLines($path)) {
            if ($line.Trim().StartsWith('[')) {
                $inside = $line.Trim() -eq $section
                if ($inside -and !$found) {
                    $found = $true
                    $lines.Add($line)
                    $lines.Add($row[3])
                    continue
                }
            }
            if ($inside -and $line -match $row[2]) { continue }
            $lines.Add($line)
        }
        if (!$found) {
            $lines.Add($section)
            $lines.Add($row[3])
        }
        # Read-only attributes can be inherited from source control.
        [IO.File]::SetAttributes($path, [IO.FileAttributes]::Normal)
        [IO.File]::WriteAllLines($path, $lines, [Text.UTF8Encoding]::new($false))
    }
}

function Write-EbmInventory([string]$Root, [string]$Output) {
    # Stream the manifest even on multigigabyte asset-heavy projects.
    $writer = [IO.StreamWriter]::new($Output, $false, [Text.UTF8Encoding]::new($false))
    try {
        Get-ChildItem -LiteralPath $Root -Recurse -File -Force | ForEach-Object {
            $relative = $_.FullName.Substring($Root.Length + 1).Replace('\','/')
            $writer.WriteLine("$(Get-EbmSha $_.FullName)  $relative")
        }
    } finally { $writer.Dispose() }
    return Get-EbmSha $Output
}

function Invoke-EbmTool([string]$Tool, [string[]]$Arguments, [string]$Log) {
    Assert-EbmExclusive
    if ($Log) { & $Tool @Arguments | Tee-Object -FilePath $Log }
    else { & $Tool @Arguments }
    if ($LASTEXITCODE -ne 0) { throw "$([IO.Path]::GetFileName($Tool)) exited with $LASTEXITCODE. Inspect the native log." }
}

function Read-EbmTestReport([string]$Report) {
    $path = Join-Path $Report 'index.json'
    Assert-EbmFile $path
    $data = Get-Content -Raw -LiteralPath $path | ConvertFrom-Json
    $results = @($data.tests)
    $required = @('EBM.Combat.Rules','EBM.V2.Inventory.Transactions','EBM.Progression.Boundaries','EBM.Recovery.Rules')
    foreach ($name in $required) {
        if ($results.fullTestPath -notcontains $name) { throw "Native result missing: $name" }
    }
    foreach ($result in $results) {
        if (!$result.fullTestPath -or $result.state -ne 'Success' -or $result.errors -gt 0) {
            throw "Native test did not pass: $($result.fullTestPath) $($result.state)"
        }
    }
    if ($data.failed -or $data.notRun -or $data.inProcess) { throw 'Incomplete or failed native test run.' }
    return $results.Count
}

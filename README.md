# Elastic Band Man V2

The repository contains the independent Unreal Engine 5.9 C++ source. The expanded playable world, licensed scenery and original character packages are private. A source checkout alone cannot reproduce that Windows build.

## Compile the Editor target

Use a clean, disposable checkout on Windows with Unreal Engine 5.9 and the Visual Studio C++ game development toolchain. Coordinate exclusive access with the host owner before running Unreal. In PowerShell, from the repository root, run

```powershell
.\Build-Unreal.ps1 -EngineRoot 'C:\Program Files\Epic Games\UE_5.9'
```

This compiles the Editor module in that checkout. Use the isolated workflow below for an existing private project. Preserve the current world and rollback builds. The historical Woodland setup script is not part of that workflow.

## Test or package an existing private map

Use the exact Unreal **package** path from the chosen current world, omitting the object suffix and file extension. Substitute the actual private project and an existing private scratch folder outside both projects and the engine.

```powershell
$qa = @{
    EngineRoot  = 'C:\Program Files\Epic Games\UE_5.9'
    ProjectFile = 'D:\EB2Candidate\ElasticBandManV2.uproject'
    Map         = '/Game/Maps/YourRegion/YourExistingLevel'
    RunRoot     = 'D:\EB2QA'
}
.\Build-Unreal.ps1 @qa -CheckOnly -RunTests -Package -Playtest
.\Build-Unreal.ps1 @qa -RunTests -Package -Playtest
```

The first command checks inputs without launching Unreal. The second compiles an isolated copy, checks the existing map and hero skeleton, runs native tests, stages a Win64 Development package and opens its player view. Close the playtest normally so the script can check the log and finalize the private receipt. See [native QA and rollback](Design/NativeQA/README.md) for details, including a faster unpackaged run.

The former archive-only packaging command is retired. An optional `-AnimationArchive` verifies the original ZIP against [the release manifest](Design/release-assets.json). The build never extracts or imports it. Stage approved character assets privately before running the selected-map workflow.

## Evidence and distribution

Keep local runs, logs, saves, packages, licensed assets, private links and character masters out of this public repository. Publish reviewed source, dependency receipts and test evidence through scoped pull requests. Portable checks, Editor builds, native tests, continuous gameplay, Windows packaging and device performance require distinct evidence. No release is implied by a source commit or test report.

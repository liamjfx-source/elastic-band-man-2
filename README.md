# Elastic Band Man V2

Independent native Unreal Engine 5 C++ prototype. This is a development source candidate, not a playable release.

## Windows editor build

Install Unreal Engine 5 and its Visual Studio C++ toolchain, clone this repository, then run from PowerShell:

```powershell
.\Build-Unreal.ps1 -EngineRoot 'C:\Program Files\Epic Games\UE_5.9'
```

Replace the path with your actual engine installation. The default mode compiles the Editor target without requiring any private game assets or publishing anything. The exact engine version and native result still need to be recorded by the build team.

After a successful compile, open `ElasticBandManV2.uproject`. To generate the Woodland development level in the editor, run `Content/Python/setup_v2.py` via **File → Execute Python Script**. The project can use a placeholder without the character files. This path has not yet been verified in Unreal.

## Private character and packaging

The original character archives and scenery models are deliberately absent. Approved collaborators can obtain the original animation archive separately and supply it locally:

```powershell
.\Build-Unreal.ps1 -EngineRoot 'C:\Program Files\Epic Games\UE_5.9' -Package -AnimationArchive 'C:\path\to\character-animations.zip'
```

The script verifies the archive against the checksum manifest, imports the required mesh and animations, then attempts a Windows development package. It does not upload anything. Do not commit imported character assets, raw masters, scenery, local build outputs, or credentials. Git LFS rules are present for future, separately cleared binary additions.

## Verification status

The source-only progression math test passes outside Unreal. Unreal compilation, asset import, Play-in-Editor, packaged launch and mobile testing remain unverified. The original game is not part of this repository.

# Dot native ski import stage (#92/#94)

Source-only companion to #94. This script is not a gameplay install and
has not been run against Unreal. No asset is published by this PR.

Use the unmodified Blender 5.x production exporter from the pinned
stage to a fresh output folder. Do not use the 4.3.2 portable preflight
FBXs as production assets. Run the seven standalone guard tests first:

```powershell
python Tests/Character/test_ski_import_preflight.py
```

Tests use synthetic bytes strictly to exercise manifest, duplicate,
source and FBX hash mismatch, exact frame-count and rig/version gates.
They do not prove an FBX is a valid animation or Unreal accepted it.

When the current user game has closed or a separate native slot is
authorized, duplicate the approved native project. Create the marker
`.dot-disposable-ski-candidate` only in that duplicate. Set these
environment variables to its verified path, the new production export,
the exact source staging root and a new receipt file, respectively:
`EBM_SKI_CANDIDATE`, `EBM_SKI_EXPORT`, `EBM_SKI_SOURCE`,
`EBM_SKI_RECEIPT`. Run the importer via the usual Unreal 5.9
Python commandlet on that candidate. Do not run on the donor or
current game. The exporter and importer do not modify the existing
mesh, original animation library or material slots.

The import preflights source and artifact hashes before touching
assets, requires the exact existing hero skeleton and 26 fresh paths,
imports animation only, verifies asset class, package path, skeleton,
duration within 2 ms and root motion disabled, then saves only the
new sequences. Failed imports are quarantined; discard the isolated
candidate rather than deleting or replacing content in a playable
project. Native rig bone/chain checks remain enforced by FDriver
Enable; only after the import receipt is complete may the actual
standing and seat-motion hooks be enabled. Native gear, transfer,
visuals, performance and gameplay still require validation.

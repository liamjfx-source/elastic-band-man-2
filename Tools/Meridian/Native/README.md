# Native M02 overlay / QA handoff – 25 December 2026

**Provisional geometry-only candidate; not a production release.** These 13 source-only files are the exact native integration overlay preserved separately from the original Astra / Dot source. Do not blindly replace the current project with these files. Apply and reconcile against the exact current private donor, including #99 Zermatt, #103 stretch and #105 developer travel pace, and preserve current source, saved games and normal controls.

Original source bundle SHA-256: `aab1f065b623507cb812a20fe886fc8f18b0fd067b8f0e1c5ff556f04f218fa3`. Its ZIP integrity and UTF-8 source-only contents were checked. All 13 GitHub file contents were fetched back and matched the supplied source exactly. No restricted Fab assets, binary maps, raw user data, credentials or private machine paths included. The candidate map's public game-package identity and SHA receipts are kept for deterministic reconciliation. `STATUS.md` is the immutable initial snapshot; the subsequent native results below supersede its pending photos and physical seam notes.

## Updated native results

- Imported 257 generated mesh groups and 299 new native actors. Donor map SHA unchanged: `30af847d7994b50b3bddcbf5dcfcc7b361cfdfd12b9e2da1929739f13daf4b7f`. Native candidate map SHA: `3356d55ead3f666fedbb51e9ed48206d3c673f15cfe2f581a8c168b193bf01af`.
- D3D12 native results: 107/107 ground traces; 105/106 conservative capsule sweeps (the remaining 8.98 cm lip at the existing turn was explicitly checked with the actual playable character). Actual same-pawn seam roundtrip passed (`pass=1`, new=223, old=28). This establishes the checked walking seam, not every possible route or vehicle crossing.
- Existing Zermatt checks 8/8 preserved. Corrected D3D12 photographs successfully delivered to Liam; original overexposed first screenshot superseded.
- Exact installed-map provisional review JSON verified, producing 1,345 shared-atlas features and 5,960 street-guide nodes. Native atlas build is running; actual minimap/world-map verification remains pending.
- All services remain disabled under the provisional gate. No claim of full release, working cars or air services, developer teleport, interior QA, native full atlas QA or live deployment. Complete the candidate verification and get an explicit release decision before promoting any build.

## Source manifest

| File | Bytes | SHA-256 |
|---|---:|---|
| `EBMDevAtlas.h.patch` | 1954 | `3f585a88e20b7084540bf1752d547916c9882420d7788f2b0795f4b4f1179b8a` |
| `EBMMapHUD.cpp.patch` | 1822 | `aacaf738127a3ce101300fd9f58099db1fae923d5da540d62983c5500eedb8b4` |
| `EBMMeridianCar.cpp` | 24720 | `b3916630bddf6cef090d25305ae3d8c74952289b74429b5416a44d67f1d65ca6` |
| `EBMMeridianMapData.h` | 1543 | `d9265cdfbc6f376bc30ee1f005dc66626e86706799c7a39a0b834c6248bec39a` |
| `EBMMeridianRuntimeSurvey.cpp` | 9999 | `3f165d27915d7996fbdba192faa3cdc64e95ef634ce1fbf8df7c0747e5665a72` |
| `EBMMeridianRuntimeSurvey.h` | 119 | `dac713f01e4c290e8ff8ddc35c407f7b3b42ed6d77c5b7af5c5ea8b27de6259a` |
| `EBMPingMovement.cpp` | 4138 | `3f6aaf3261b6a754193295d5f5bdc70cb5eee182a1575e060ee044600e9612a9` |
| `EBMUnifiedAtlas.cpp.patch` | 1036 | `7ca6257fd106d17b71bd93e1eb4b64f08d558e9b4be32ad5ac82e4143fbfc636` |
| `EBMZermattExposure.cpp.patch` | 2416 | `e366a41eff647e23d787c2e657d6de751f0f1c3cabd337ce8498ba286c72672d` |
| `EBMZermattRegion.cpp.patch` | 8883 | `b47245e1eb440b537b0852b193eed994094c3d4cd61f76ee0c6c7ca72bab2540` |
| `install_editor.py` | 10468 | `9a573f2a414395de67032a152dd432c03a809e5ffe3e1eaa6feb07dc62c79a85` |
| `services_editor.py` | 4120 | `0615188abf4d631df7ea042535953337926fd577ebe4e77241f1288cafddd1ab` |
| `STATUS.md` | 661 | `664901ff36e20afa2a37d6d77f7f4c9137d1b057891f7eaf263eddc8a3f04d82` |

The new folder is a review artifact, not directly compiled by the Unreal project. Native survey data and screenshots remain in private user storage.

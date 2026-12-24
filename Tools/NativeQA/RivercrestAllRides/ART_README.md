# Rivercrest dry ride articulation
Additive Unreal 5.9 successor for the verified GroundedB world. Does not modify
GroundedB, change a launcher, replace Granite Lightning or disable Splashworks,
Alpine activities, arcade, inventory, multiplayer settings or the monument.

- BuildRivercrestAllRides.py: native editor commandlet. Inputs default to
  Saved/RivercrestGroundedBReceipt.json; EBM_DRY_RIDES_RECEIPT/DST/SUFFIX may
  select a verified donor and unique sibling. Output Saved/RivercrestAllRidesReceipt.json.
- rivercrest_movable_layout.py: first-party art operations segregated by
  genuine fixed/moving groups. Board and return use native Pawn profile and the
  same 38×90 cm player capsule; 28 native tests required to save.
- PrepareRivercrestMovingGLB.py: topology-preserving in-project preparation of
  exact existing CC0 Grab3D source. Give local directory containing GrabWheel.glb
  and GrabCarousel.glb and a scratch directory. Sets ten wheel cabins as truly
  independent upright bodies; all rotating geometry remains original. Confirm
  source listings/license before obtaining a fresh cache:
  https://grab3d.com/models/city/ferris-wheel/
  https://grab3d.com/models/city/carousel/
  Use EBM_RIVERCREST_RIDE_SOURCE_GLB_DIR for local original source (then the
  generator creates its own partition cache) or EBM_RIVERCREST_RIDE_ART_CACHE
  for an existing private/generated cache. No copyrighted/private project
  binaries or caches are included in source publication.
- ArticulationFixture.json: exact measured CC0 part origins and asset source
  SHA256 from the original locally verified files; no binary assets.
- test_rivercrest_dry_art.py: portable generated-geometry and metadata audit
  across all fourteen dry rides; run from any directory `python -B test_rivercrest_dry_art.py`.
  If a local generated cache is available, the fixture uses it, otherwise it
  verifies the measured metadata. It does not claim Unreal import / motion.

Run one Unreal process at a time on an isolated copy. Use
`UnrealEditor-Cmd.exe "<project>" -run=pythonscript -script="<this dir>/BuildRivercrestAllRides.py" -unattended -nullrhi -NoP4 -NoLiveCoding`.
Keep these modules together for reproducibility. Confirm the native receipt and
RIVERCREST_DRY_ART_NATIVE_PASS. Separately compile/runtime-smoke all 14 dry rides
using the colocated C++ protocol and test the normal E/click/X interaction and
finish. External companion/runtime code consumes Ride* tags. Previous
Granite Lightning and 20 slide targets are protected by precondition checks.

# Shop dressing on the private Windows build

This is an editor candidate for V2-021A. No completed UE run of this
successor is claimed. The existing two furnished shops were installed by
Dot in [#35](https://github.com/liamjfx-source/elastic-band-man-2/pull/35).
The shopping centre added the remaining 13 meshes in
[#36](https://github.com/liamjfx-source/elastic-band-man-2/pull/36).

## Which copy to use

Use a separate, fully materialised local copy of the verified UE 5.9 project
with [#38 FWaitingRoom](https://github.com/liamjfx-source/elastic-band-man-2/blob/5482958426cc2731702e202871b5b2672363ab59/Design/HospitalWaitingRoom/native_receipt.json)
and [#39 New Hero](https://github.com/liamjfx-source/elastic-band-man-2/blob/4ab225d8444b29195f038ce0a94ad0a3fe0fdfca/Design/Character/HeroQuality/Runtime/NATIVE_VERIFIED_RECEIPT.json).
Leave those projects, the owner's practice map, shortcuts and saves intact.
Use the authorised host with the native lease and no editor or game running.
Use short paths for the copy. Include original local licensed dependencies
and the two generated Astra roots including their materials. Avoid junctions
or hard links into a live project. Keep the public checkout separate.

The exact source path and SHA-256 are in
[native_source.json](../../Tools/Storefronts/native_source.json).
The stage expects 9,428 actors and all 25 original Astra placements.
Do not retarget a changed map by pasting in a new hash. Confirm the newer
branch, record the new native receipt and survey its actual shop fixtures
before reviewing a change to the baseline. Do not replace a more recent
playable world with this rehearsal.

## Commands

From the public branch checkout, use Python 3.10 or later and set the two
paths for the isolated copy and the Unreal installation. No pip packages
or Blender are required to stage the checked-in meshes. The private
project needs its existing Python Editor Script and Interchange support.

```powershell
$shop = @('--engine', 'C:\UE_5.9', '--copy', 'D:\ShopReview', '--run', 'PilotA')
python Tools/Storefronts/shop_copy.py survey @shop
```

Inspect `Saved/ShopArt/PilotA/survey.json` inside the copy for actual proposed
items, skipped fixtures, collision probes and deck errors. This first pass
loads the level and writes a local report. It never saves a map. A cabinet
requires a verified footprint. A tabletop and both chairs must all fit.
The card must sit on a proven deck, and lights with visible pendants
require adequate headroom and an unbroken ceiling patch. A room with no
verified mount may get a downward fill without a visible fitting. One
desktop spotlight per selected shop is the limit. Brightness is provisional.

For an accepted survey with no unexplained failures, run each step separately.

```powershell
python Tools/Storefronts/shop_copy.py build @shop
python Tools/Storefronts/shop_copy.py verify @shop
```

The build checks the source and repeats the survey in a duplicate, then
packs only required new families. The tool reuses existing static meshes,
duplicates their shared shop finishes in the new asset folder, enables
Nanite and instanced static mesh usage on the duplicates, and creates
simple blockers only for freestanding furniture. The storefronts use
independent per-actor material overrides. No player or purchase logic
changes. The verification command reloads from disk in another editor
process. Required evidence includes the actual commandlet exit status,
`EBM_SHOPS_SURVEY`, `EBM_SHOPS_STAGED` and `EBM_SHOPS_VERIFIED`,
the level digest and local build and verify receipts. Preserve error
logs for comparison. Existing FireSafety Blueprint errors on earlier maps
do not constitute a pass.

Use the same switches on every call in one run. The default leaves all
window assemblies alone. Adding `--windows` opts into the original two
opaque Old Terrace cube bays only. The script hides the two wall visuals
on the copy, retains their collision, rebuilds eight reveals and overrides
the matching two panes with translucent glass. A changed finish, window,
unverified opening or blocked entrance retains the original front. Only
matching bays get raised merchandise. Check both views through the glass
from pavement height and check the shop-side face of each counter.
The wall prints require an unbroken solid backing. Check good sight lines
and clearance to existing signs and NPCs. Verify that pot collision ends
at the rim and never catches a player on the outer fronds.
Adding `--reduced` selects less stock, no new dynamic lighting, no floor
plants and no newsstand.
With `--finishes`, eligible original Old Terrace floor and wall materials
are overridden only on the duplicate. The retained window slabs stay
unchanged when the glass pass is on. Inspect all four window returns,
the brick courses, corner seams, material usage, normal direction and
texture streaming in D3D12. This material graph requires native shader
compilation. Leave the option off to preserve the original palette.
Use a fresh run name and copy for alternate profiles or interrupted builds.

## Player views and evidence

```powershell
python Tools/Storefronts/shop_copy.py bakery @shop
# After reviewing and exiting the first preview
python Tools/Storefronts/shop_copy.py coffee @shop
```

The launcher pins the verified map and supplies the #39 hero switch
along with the #35 store viewpoints. A new profile may show the colour
picker. Do not alter another player's profile to bypass it. Let shaders
settle, use the Unreal console command `Shot` in the actual player view,
then record a walk from street to counter and back. Keep captures private
until reviewed for sharing. Check signs, floor contact, shelf visibility,
hand and camera clearance, windows, switches, shutter, vending and exit.
Compare `stat unit` and `stat gpu` with the source at the same resolution
and camera. Check light spill, missing materials, old menu or Atlas markers,
the waiting room and the selected hero. A verified reload alone does
not cover these checks. No mobile acceptance without device testing.

## Output and rollback

The subdirectory `/Game/Maps/ShopArt_PilotA/` retains the original long
map basename used by world adapters. New licensed local dependencies and
derived materials stay below `/Game/Generated/ShopArt_PilotA/` in the
private copy. Keep receipts, temporary GLBs, generated packages and all
maps off the public branch. Publish only a sanitised receipt with exact
source commit, new map and package hashes, asset counts, native checks and
known limitations. To roll back, exit the isolated preview and use the
existing verified New Hero shortcut. No in-place cleanup is required.

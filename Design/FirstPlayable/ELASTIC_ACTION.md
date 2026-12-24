# Elastic action • V2-018E

> On the backpack branch, use the [current staging instructions](BACKPACK.md#native-handover-to-dot). The earlier steps below describe the original feature. A named #84 duplicate needs only the twelve source files in the new receipt.

On 24 December 2026 Liam selected **C** for the main menu. The bright blue field, slanted wordmark, yellow focus bar and the original hero's red, yellow and blue bands identify this screen. This decision covers the title screen. It does not change the playable character, approved rig, six palettes, levels or the starter adventure. The 3D Classic Coil character retains its existing black mouth and materials.

## Artwork manifest • revision 1

| Item | Identity |
| --- | --- |
| Approval reference | Private menu review folder, file 06 — C · Elastic action.png, SHA-256 `9fed434a0c0ebee1664cf1f0e847fd09407e11b87431d05cd76fb64353972d85` |
| Runtime artwork | [Content/EBMMenu/ElasticAction.png](../../Content/EBMMenu/ElasticAction.png) |
| Runtime SHA-256 | `4352fb200e2b6141c7ea32522516d653f96efafaae1c513e22a6b34c2a637ef4` |
| Encoding | 1,672 × 941, opaque RGB8 PNG, 2,675,277 bytes |
| Provenance | Original generated illustration for Elastic Band Man, edited from the selected C concept to clear the controls, slot, hints and location. No character master, licensed pack, game capture, external typeface file or prior game data. |
| Distribution | Runtime PNG travels in the branch as a normal Git file. Keep the approval images in the owner's private folder. No private download or external network dependency for this illustration. |

Use the exact checked-in PNG at its original path. It includes only the fixed wordmark and scene. Never use the private approval image as a replacement. Its sample save, selection and controller hints would appear underneath the live controls. For the 16:9 reference composition the logo ends at about y=342. The first 440 pixels from y=350 to y=700 are clear for the menu. Keep secondary details inside the blue panel, clear of the yellow band at the bottom.

## Handover boundary

The source baseline is [#79](https://github.com/liamjfx-source/elastic-band-man-2/pull/79) at `8b76b2792fc2e9654796d297a8adae7dfb143a75` including [#78](https://github.com/liamjfx-source/elastic-band-man-2/pull/78). Keep Dot's disposable WoodlandMenuTrial, existing expanded world, current game, launcher and all personal saves intact. Retain the current mouth fix and the six repaired palette materials in the private donor. No changes to #80's independent checks. See [adventure dependencies](START_MENU.md) and [tutorial scope](WOODLAND_TUTORIAL.md). Use the current private map receipt. This illustration is a title backdrop, never evidence of a native build or new terrain.

## Native title

[EBMStartMenuTitle.cpp](../../Source/ElasticBandManV2/EBMStartMenuTitle.cpp) owns the illustration, controls, badge and layout. [EBMStartMenuView.cpp](../../Source/ElasticBandManV2/EBMStartMenuView.cpp) connects them to the original modal surface, navigation, input mode and stale-event guard. The illustration is decoded into a transient texture on first opening the title. The menu holds it through the pre-game pages, then releases its reference on entering play or tearing down the menu. A missing or wrong-size image falls back to a text heading and operable controls. This fallback is an art fault to report.

* The first readable selection is **Continue** for the latest readable save. The two detail lines show the actual slot number, palette, combined level and pounds. Protected copies carry a warning. The full list retains timestamps and recovery reasons.
* With no readable save, focus **New game** when a slot is free. If none is available, focus **All adventures**. Navigation skips unavailable actions. The choice of profile is still checked again by the original storage path.
* The yellow bar, dark text and arrow identify focus. The mouse can move focus without a click. The keyboard and D-pad move it without the stationary pointer taking it back. Desktop starts with the A/B legend from C. Keyboard input changes the legend to Enter/Esc. Desktop Quit still opens the usual confirmation with Cancel selected.
* Fit the 1,672 × 941 landscape board to the safe area. A dark surround absorbs excess width or height. Portrait uses a 470 × 908 board with the artwork above the same controls. On phones, use touch prompts and omit the desktop Quit row. The illustration always depicts Classic. The active colour comes from the save and applies to the actual playable hero.

## Stage on Windows • Dot

Use a **private, disposable** candidate with a rollback copy of its existing Source and receipt. Leave the live launcher and game running undisturbed. Starting from the 16:56 UTC WoodlandMenuTrial is the short route. Its donor already includes the previous menu and guide. From this PR checkout use Python 3.10+ and choose a new, empty output path outside the checkout and project.

```powershell
$project = 'D:\Private\WoodlandMenuTrial'
$overlay = 'D:\Private\MenuCOverlay'
py -3 Tools\NativeQA\StartMenu\stage_start_menu.py --from-019c --project $project --output $overlay
if ($LASTEXITCODE -ne 0) { throw 'Preserve the trial and report the differing file or source anchor' }
Get-Content (Join-Path $overlay 'StartMenuSourceReceipt.json') -Raw
```

The tool reads the trial without writing to it. It checks the three menu source files it updates, the guide bindings, rules and the bridge against #79, then checks the controller include. The incremental output should contain only the following files plus its receipt.

| Destination relative to the trial | Change |
| --- | --- |
| `Source/ElasticBandManV2/EBMStartMenu.h`, `EBMStartMenu.cpp`, `EBMStartMenuView.cpp` | Update title presentation and lifetime. |
| `Source/ElasticBandManV2/EBMStartMenuTitle.cpp` | New Slate screen. |
| `Source/ElasticBandManV2/ElasticBandManV2.Build.cs` | Add the PNG to UFS packaging while preserving the private module. |
| `Content/EBMMenu/ElasticAction.png` | New raw runtime image. Leave this file outside the Unreal texture import workflow. |

For an untouched private #25 / Classic Coil **duplicate**, omit `--from-019c` to create the complete #78, #79 and #81 overlay in one pass. Follow [the donor instructions](START_MENU.md#native-handover-to-dot). Do not run both paths or apply old controller edits again. Keep private overlay files and receipts off the public repository.

Inspect `donor_sha256` against the same unchanged trial. Copy only the listed `overlay_sha256` files relative to the module and the `content_sha256` file relative to the project into the disposable candidate. Match their hashes to the receipt before building. Do not copy a public module over private code. For rollback, restore the prior source snapshot and remove only the new title source and PNG from this duplicate, or discard it. Retain all earlier receipts.

## Native acceptance

Dot owns staging, testing and evidence. Use the [Win64 Development Editor build and full launch line](START_MENU.md#native-handover-to-dot) on a free Windows host with UE 5.9, normal Woodland mode, DX12 SM6, `-EBMClassicCoil -EBMAdventure -EBMStartMenu` and the current private map path. Use the 16:56 trial receipt for the full level name if no local HeroVerifiedReceipt.json was copied. Its recorded map SHA-256 is `30af847d7994b50b3bddcbf5dcfcc7b361cfdfd12b9e2da1929739f13daf4b7f`. Preserve a newer world if the receipt moves. Keep preview money, rail, teleport and automated play off.

1. Record the source head, receipt, map, engine version and build outcome. Capture the title with a fresh profile and with a saved adventure. Check actual palette, XP total and pounds against the slot. Include full, damaged and protected slots. Keep personal profiles separate.
2. Check one yellow selection at a time. Try D-pad, Tab, keyboard and pointer movement in alternation, especially a stationary mouse over another choice. Check confirmation cancellation, blocked entries, Back, colour selection, the guide, cold Continue, Pause and return to title.
3. Check 1280 × 720, wider and narrower landscape windows, and a rotated portrait window for clipping, large balances, focus retention and legibility. Record real phone and tablet work separately. Inspect any first-open hitch, repeated title loads and memory release after play. Verify the PNG is present in the packaged UFS and the fallback remains usable without it in a disposable fault fixture.
4. Return genuine player-view captures for Liam. Existing #80 results cover portable guide decisions alone. No author build, staging run, tests, profile I/O, screenshot or release evidence for this update.

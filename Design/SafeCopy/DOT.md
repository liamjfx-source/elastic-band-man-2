# Keep an offline backup

**READY FOR DOT INTEGRATION AND DEPLOYMENT** after private native acceptance. This is source for an isolated Woodland candidate. No live saves were opened, and no Unreal run, patch application, compilation or testing was done by Astra.

## What the player sees

If the Adventure Book option was left off, an existing Journey now reserves its space. The menu explains which version to open. Previously the same slot could appear empty or show an older adventure.

When exactly one Journey copy is valid and its sibling is damaged, **All adventures** still offers the existing read-only Continue. **Keep a copy** opens a second screen showing the backup's name, colours, levels, balance and save time. It warns that recent progress may be missing. Cancel has initial focus. Every other choice names a specific empty space. The menu suppresses rapid duplicate activation for 400 ms. After the operation the list refreshes, and the player chooses whether to open the new adventure. No empty space means no copy action.

## Join once

1. Use a private copy of the joined #145 store and #155 Village menu. Keep the currently deployed preview and its save directory separate. This module also works with additive Journey domains if their normal readers and validation rules are present.
2. Copy only `Source/ElasticBandManV2/SafeCopy/` beside the existing store. The module builds the writer .cpp. Include the .inl exactly once via `Tools/SafeCopy/after_155.patch`. Apply that patch to the two store files in the private project. It preserves the existing save class, raw codec, reserved slot names, ordinary A/B writer, journey epoch and native import route. `REFERENCES.json` fingerprints the reconstructed public source. Retain private changes and transpose the small hunks locally if needed.
3. Run `python Tools/SafeCopy/menu.py <private-project>/Source/ElasticBandManV2 <private-scratch>/menu.patch` with a fresh output path outside the project. Review and apply the locally generated menu patch from the private project root. The emitter reads the three menu files and writes only that patch. It aborts on missing or duplicate anchors. Keep any private diff local. No new input mapping, save action on the pause screen or automatic recovery.
4. For recovery use `-EBMStartMenu -EBMJourneys -EBMSafeCopy` with the existing Woodland options. Reservation of present Journey slots and serialization of named writes remain active whenever the corrected store is built, even if recovery is disabled. No network, account, shared economy or cloud restore route.

## Write boundaries

* The source must be the exact card reviewed. A different identity, format, sequence, issue, side revision, payload checksum, name or colour refuses. The pair selector must choose a readable backup and no writable side. Unsupported, unavailable, conflicting, old/import, missing-only and double-damaged cases cannot use this route. A recoverable damaged sibling is distinguished from a transient read error.
* A paused, single local authoritative Woodland player must still be at the title with no open Journey. The menu owns the pause and checks the busy bridge. The original is duplicated from its validated snapshot, independent of the pawn. The new copy changes only the slot number, adventure GUID, sequence (1) and save time. Existing balances, unbanked loot risk, pack, preferences, XP, choices, receipts and progress pages retain the normal validation and equality checks.
* Before and after encoding, reopen both slots. The destination must still be the same free slot, including both earlier named sides and the pre-menu history where applicable. Exactly one call writes the new Journey A through the existing user-0 provider. Full readback must match. Destination B must still be empty, and the original must still match. On any uncertain write leave the files in place and refresh the list. No retries, deletion, repair or fallback write.
* The game-thread guard covers ordinary named saves and recovery. On Windows a zero-wait session mutex also coordinates cooperating previews in that same Windows session. This is not an atomic create-if-absent guarantee against unrelated tools, unpatched executables, other user sessions or external sync. Keep these closed and use separate save roots. Other platforms have only the in-process guard. The existing provider still determines file presence and durability.

## Native handover

Use disposable local data only. Check both choices of valid side with one damaged sibling, explicit cancellation and back, no free slot, title with the book option omitted, conflicting identities, unsupported version, transient read failure, a destination occupied while the prompt is open, a competing named write and failed readback. Confirm the source and prior history stay byte-identical. Reopen a verified copy cold, save normally to B, and confirm a one-time reward cannot be claimed again. Preserve controller focus and normal 1–3 slot selection. Do not enable the option in the current release until accepted.

Disable recovery by omitting `-EBMSafeCopy`. To revert the source use the preserved candidate. Keep any new saves intact and open them only in a compatible book-enabled build.

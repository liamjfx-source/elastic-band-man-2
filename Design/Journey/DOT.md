# Named adventure progress and safe transactions

V2-018F adds gameplay pages to the existing named adventure store. Each save includes the actual hero inventory, pounds, six XP totals, bands, energy, loot, bundles, axe, ski keys, practice flags, teacher milestones, preferences, ID, name and colour. Additional records live in that same UE save object. No second wallet or loose progression file. This is a local standalone system. No service credentials, shared accounts, networking, cloud storage or live data access.

## Install on a disposable build

1. Start from a cold private duplicate containing the approved Woodland, connected-world and named-profile integrations. The source donor is #90 da977b8debe2331e1c04ea22229fd4a8b4dae52f, stacked on #83 and #84. #93 reports earlier backpack and profile work on the native donor. It predates the ski item expansion. Keep the accepted private menu fixes and bridge. Ensure the #90 EBMSkiEquipment.h and the two ski keys and exclusivity validation are present. Keep #99, #103, #106, all independent work and the existing map. Never copy the public EBMWorld over the private donor.
2. Stage Source/ElasticBandManV2/Journey beside the existing profile store. The existing module dependencies suffice. Reconcile Tools/Journey/named_profile.patch on the duplicate. Tools/Journey/donor.json identifies the eight targeted source blobs. The patch touches the named record and save adapter, supported-item checks, display of extended items, copy warnings and pause reminder. No modifications to the actual tutorial lesson bits, accepted player actions or original slot names. Preserve private fixes on evolved files.
3. Build with the editor closed. Use -EBMStartMenu -EBMJourneys in a disposable profile folder. Both flags are required. Keep one menu and its existing busy/pause path. F5/F9, save-and-exit and reload should use that menu. Direct legacy Save and Load functions refuse this mode. Include each gameplay module needed by the selected adventure before opening its extended files. Skip the new flag to use only the pre-existing named saves. Do not use this as a way to combine diverging histories.
4. An isolated cold restore and native acceptance are required before any deployment. No native editor, compilation, testing or file writes to player storage were performed here. Use a different output root and disposable profiles. Never run an experimental version on personal saves.

## File behaviour

| Situation | Behaviour with both flags |
| --- | --- |
| No new or old pair | The usual character creator opens. A new GUID and empty book are saved together. |
| Only a named #90 pair exists | Read it through the existing validation. First explicit save creates a separate Journey copy with the same adventure identity. |
| Only pre-menu Woodland exists in slot one | Keep the existing legacy importer, then write a new named Journey copy only on explicit save. |
| Either Journey file exists | Inspect only that pair. Never fall through to an old profile when one is damaged or incompatible. |
| One damaged or unreadable sibling | Follow the existing protected recovery rules. No writes to repair it silently. |
| Unknown schema, item, activity or mismatched identity | Protect the incompatible copy. No speculative migration, erasure or substitute empty page. |
| Verified save | Advance the active revision only after opening both sides again, matching the entire candidate including every page and checking the untouched side. |
| Failed write or verification | Keep the live progress and menu revision. Tell the player to keep the game open. A partially written destination may exist. No automatic cleanup or overwrite of an unreadable file. |
| Reload at camp | The tested profile rules restore the player first from the same validated object. A fresh session token invalidates old prompts and cached visits, even on the same pawn. |

The three new A/B names are EBMV2_Journey_1_A through EBMV2_Journey_3_B. The outer schema remains the #90 framed v3. The new named identifier is ProfileFormat 2 with book revision 1. Existing named format 1 must have no book. No in-place upgrade of either original pair occurs in this mode. A previous executable continues to see only its earlier progress. Keep both histories intact. Do not write concurrently from another process. Checksums and session checks guard inadvertent loss and stale selections. They are not an online authority or protection against malicious storage edits.

## Feature contract

- Link one EBMJourney::FRegistration per feature in a single .cpp. Supply an exact ASCII domain, positive version, a pure complete validator, optional unique product descriptions and an optional native receipt listener. Unknown or duplicate product ownership fails closed. Each page stores canonical positive integer entries. Zero removes an entry. Keep IDs to 96 letters, numbers, periods, underscores or hyphens. The schema bounds metadata to 64 feature pages with 4,096 distinct fields per page. This does not limit bag slots, material stacks or carried weight.
- Obtain UEBMJourney::Find on the current, locally possessed hero. Absent or read-only means no new paid actions. Store Ticket() with a pending offer and compare it on confirmation. Recheck actual world distance, ownership, conditions, price and player state. A change captures the current pawn and all existing counts and totals. Never keep a proposal across frames. Re-evaluate from the real interaction when the player confirms.
- Stage the transaction with FChange. Use Set, Claim and Increase for approved metadata, Give and Use for the existing inventory, Pay and Spend for secured pounds, Risk for loose pounds and bundles, and Secure for their transfer using EBMRecovery. Train supports the four noncombat skills using existing XP limits. Combat XP continues to be awarded by the original successful-hit owner. The last axe stays protected from recipes since its equipped flag lives in the original bridge.
- Emit a real accepted receipt on the same change before Commit. The native listeners may stage evidence or rewards on that proposal. A listener cannot emit recursively. Do not grant anything on a prompt, drawing a HUD, holding a button or elapsed time alone. A failed condition rejects the entire proposal. After success the caller may update presentation and transient activity state. Do not also call the original spending path.
- Commit is a game-thread operation. It rechecks the same player, adventure revision, purse, XP, inventory, loose rewards, health, energy and page validity before the first assignment. It changes memory only. Save explicitly through the existing menu to persist that generation. Never grant items again on load. A load discards unsaved changes as indicated by the current menu. Runtime pointers, cooldowns, attachments and live travel are not serialized.

## Native handoff

Exercise one fresh disposable slot and imports from both earlier generations, legacy core inventory and both valid ski kit states separately. Preserve a personal-data-free copy of the original bytes for comparison. Confirm names, palettes, all tutorial and pack bits, same-name different GUID, menu revision changes, unknown activity, insufficient materials, full integer counters, backup read-only state, death and retained XP, cold restart and stale pending actions. A feature added later must ship its own exact field and product validation.

Keep one writer, retain the existing safety checks at camp and guard menu travel while mid-action. The source does not claim an integrated R48 save transfer, a cloud identity, multiplayer, release testing or a repair tool. To roll back, use the preserved build and matching earlier disposable pair. Keep the new pair untouched for the compatible build.


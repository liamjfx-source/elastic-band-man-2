# Return address

**READY FOR DOT INTEGRATION AND DEPLOYMENT** as source for an isolated candidate. No Unreal run, import, user profile access, native checks or deployment by Astra.

## What to play

Open **Adventure Book → Stories and friends → Return address** beside the Woodland tent. Turn the stamp over. Three paper swallows have carried off the words of a letter from Platform Zero. The opening remembers the player's choice in *The returned letter*. Starting here first is also fine. Penny's ending and June's published case can change the text when available.

* **Ink** circles near the fallen log (`resource.log_a`). **Zip** flies by the stone (`resource.stone_a`). **Skim** flies highest, by the scrap (`resource.scrap_c`). Choose any missing bird in the chapter to get directions. Their paper rings stand on the actual terrain near those resource markers.
* Jump through a bird or stretch through it on the existing aimed trajectory. A moving, unmounted local hero can catch a bird on a normal airborne pass or the real aimed flight. An ordinary jump may be too low for Skim. There is no time limit.
* An equally rewarded way to help is to stand still within 84 cm of its seal on the same floor. The gold nib turns and the bird descends. The call takes 1.65 seconds of steady play. Moving off, entering combat, charging, a long gap between samples or losing support breaks the hold. Take a break by folding the stamp away at the tent.
* If no safe seal can be placed after the bounded search, check that bird's page. Ink can be called from the actual mill, Zip from the clinic and Skim from the shop. Stand beside the right station, open the chapter and confirm. The fallback is available only after that specific search failed. The game never substitutes a false contact or grants a word for opening the book.
* Read the three words at the tent. Choose a private reply or a folded newspaper reply for a single **£14**. The final camp flock shares a low roost or flies a high delivery circuit depending on the choice. A display needs open ground. It can be folded away. Save normally to keep the story.

## Join

1. Start with a private duplicate of #155 Village (abcf0ffd353194d19a5dd02ffb82d18c2bd9744d) or its additive descendants. Keep #145 Book and Journey, the #103 native UEBMPingMovement and the #135 controller query. Copy only `Source/ElasticBandManV2/PaperFlight` alongside VillageJoin.
2. Apply **one** patch from the private project root. Use `Tools/PaperFlight/after_155.patch` on the original village shelf. If #154 already added the reclaim entry to that shelf, use `with_reclaim.patch` instead. Both keep the current menu, hotkeys, guide and player. Preserve other private additions if surrounding lines differ. No edit to the movement component, save store or level. #151, #152 and #153 are optional.
3. Provide two existing dependencies, `Tools/Meridian/forms.py` and `Tools/Meridian/materials_editor.py` from #104 3843b8a736fe376f4d3a74446e413ceb8fd020ef. Use `Tools/PaperFlight/import_editor.py` from a disposable Python and Geometry Script editor with play stopped. It creates a **new** `/Game/Generated/PaperFlight/P01` library of twelve original meshes and one opaque material, and opens no map. Keep that full directory in the candidate cook. Preserve any partial result in isolation and use a fresh copy on failure.
4. Add `-EBMStartMenu -EBMJourneys -EBMPaperFlight` to the isolated Woodland game. No free swing, clock, city services, online, account, special QA or input flags are needed. Missing art leaves the chapter closed. No active bird is a pet, target, new interactable, movement source, collider or navigation obstacle.

## Ownership

The existing host verifies a local standalone player. Each attempt checks a real, walkable, static surface under the whole seal, a capsule approach, sight and an overhead column. The camp uses a wider search beyond the festival and home paths. Only nearby birds need per-frame flight. Wing roots, folded body, steering tail and the seal use separate rigid transforms. Distance, clearance, reward and timing are provisional.

For the aerial route use post-physics chest motion relative to the moving bird. Accept a close pass only between two adjacent valid samples, with an airborne character and clear lines. Reject discontinuities, travel, pursuit and stale support. The generic controller predicate rejects aimed launches by design. The aimed exception requires the current pawn's actual falling movement in Ping and its live controller flight owner. No second launch or damage path is installed.

The v1 `swallows` page records the accepted stamp, optional rest, each of three rescue methods (1 for ground or relay, 2 for air), and the final reply. Both pay and reply commit together. No partial hold, scene actor, placement or motion is persisted. Keep the reader compiled even when disabling the flag. Prior builds without that reader should retain their original separate saves.

## Native handoff

In a disposable slot, check opening before and after the first letter, no airborne credit by walking or riding through the mark, ordinary jump and aimed arc, interruption and retry on foot, depleted resource independence, terrain fallback, a partial save and reload, one confirmed ending and no repeat pay, and an unblocked camp display. Preserve private changes, the original preview and all personal saves. The exact private binding, in-world look, collision, performance and eventual acceptance remain with Dot.

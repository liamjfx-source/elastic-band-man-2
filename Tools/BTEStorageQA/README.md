# Born to Escape · Storage01

**Investigation open.** This independent QA kit reads copies of closed sessions. The Remap01 R05 island incident still needs a matching build, crash evidence and a native replay by Dot. The older AJ draft in [#218](https://github.com/liamjfx-source/elastic-band-man-2/pull/218) documents the public interfaces. Never use it as a replacement for R05.

## Evidence intake

Run from this directory with Python 3.12 or later and its standard library. Use a new neutral directory for the original packet, guide and detached evidence. Keep them outside Git. Preserve originals, both adjacent pages, any pending writes, the lock file, crash folder, binaries and matching symbols privately. Do not launch, replay or write to a personal profile. Keep native evidence with Dot. The placeholders below refer only to copies.

~~~powershell
py -3.12 -B -S intake.py "$Evidence\BornToEscape-Source-Remap01.zip" "$Evidence\BornToEscape-Dot-Remap01.md"
if ($LASTEXITCODE) { throw 'Hold source intake' }
py -3.12 -B -S storage.py --copies "$Evidence\Pair" --log "$Evidence\run.log" --crash "$Evidence\CrashContext.runtime-xml"
~~~

`intake.py` checks the byte counts and SHA-256 values from the 31 December 10:56 UTC register entry before reading the ZIP. It verifies the source manifest, revision, tree, recipient and all file records in memory. No extraction, install, imports from the packet or game launch. A match identifies the source. Independently check the native recipient, binary, PDB and audit receipts.

`storage.py` reads only the named inputs. Any one of `--copies`, `--log` and `--crash` can be used alone. In the pair directory it opens only `First.bte` and `Next.bte`, regardless of which was most recently written. Pass `--expect N` to require a specific newest generation and `--event place` to require a packed-to-placed change. Other supported checks are `craft`, `stow`, `retrieve`, `move` and `unchanged`. A manual save may leave two identical storage states. An unchanged pair alone cannot prove a cancellation.

For a **fresh disposable** development journey with `-BTEObserve`, compare the closed run and the next process before its first new write. Retain copies of the pair from the end of the original run.

~~~powershell
py -3.12 -B -S storage.py --copies "$Evidence\MovePair" --event move --log "$Evidence\move.log" --resume "$Evidence\cold.log"
~~~

* Exit 2 means evidence was missing or inconsistent. Preserve the inputs and read `holds`. Exit 0 means the requested comparison ran. A valid report can describe a fatal error.
* `journal` shows the two projected island states, including stock, cost, harvest mask, centre in metres, quarter turns and return point. This is a limited v2/v3 storage check. Use the exact candidate’s `archive::decode` for whole-page validity, world geometry and safe recovery. Never use this report to select or repair a save.
* `write` matches the latest island write by generation, room, CRC and milestone when available. A plain `BTE SAVED` line without `PAGE` is weaker evidence. In AJ, `PlayerTick` calls the save path before `Frame`. The first subsequent `camp` observation follows stage presentation, Coil and sound, before the HUD refresh. A missing observation can also mean no change, logging disabled or a truncated file. Verify ordering against R05. Log order alone cannot establish the cause of a crash.
* `cold_comparison` needs the same slot and canonical v3 page, then matching room, camp, stash and timber before another save. Confirm separate process IDs, the actual transform, inputs, footage and clean exit independently. Run the original chapter’s full route receipts as well.
* The report uses fixed fault tags and known frame names. Compare the XML, raw log, build, times and symbolised stack locally. Missing tags never establish a clean run. Keep the report private, too.

## Tests

~~~sh
python3 -B -S -m unittest discover -s tests -v
~~~

To check the reader against the published v3 codec, use only its headers, the pinned stretch header and `Core/BTEArchive.cpp` from AJ `4bcdf2a559b5a7624f37426b166967b026ab3b20`. Set `SRC` to `Chapters/BornToEscape/Source/BornToEscape` in that read-only reference and `OUT` to a fresh scratch directory. The fixture uses synthetic state. It neither constructs a World nor starts a game.

~~~sh
g++ -std=c++20 -Wall -Wextra -Werror -I"$SRC" tests/format_contract.cpp "$SRC/Core/BTEArchive.cpp" -o "$OUT/codec"
"$OUT/codec" | python3 -B -S check_format.py
~~~

## Scope and rollback

This kit consumes no licensed assets, maps, character packages, audio or player data from a checkout. The investigated map is `/Game/BornToEscape/Maps/FollowTheLights`, in the separate UE 5.9 candidate only. No main-game hooks, map edits, game builds, deployments or save migrations. Stop using the tools to roll back. Leave the evidence and existing builds intact.

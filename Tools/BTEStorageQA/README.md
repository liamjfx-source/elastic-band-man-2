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
* `write` matches the latest island write by generation, room, CRC and milestone when available. A plain `BTE SAVED` line without `PAGE` is weaker evidence. A partial log with only a recognised crash frame can be checked alone. Keep it separate from journal claims.
* `log_order` lists the last PAGE write, SAVED line if present, first subsequent camp change and first subsequent recognised fault, in file order. UE frame labels can wrap. Relative time is available only with standard UE timestamp prefixes. In AJ, `PlayerTick` calls the save path before `Frame`. The first subsequent `camp` observation follows stage presentation, Coil and sound, before the HUD refresh. A missing observation can also mean no change, logging disabled or a truncated file. Verify ordering against R05. Log order alone cannot establish the cause of a crash.
* `cold_comparison` needs the same slot and v3 PAGE read, a single begin, matching room, camp, stash and timber, then START resume before another save. Confirm separate processes, exact transform, inputs, footage and clean exit independently. Run the original chapter’s full route receipts as well.
* The report uses fixed fault tags and known frame names. Compare the XML, raw log, build, times and symbolised stack locally. Missing tags never establish a clean run. Keep the report private, too.

## Portable R05 checks

Use a Visual Studio x64 Developer PowerShell or a GCC or Clang C++20 shell. Keep the working directory here. Use a neutral temporary directory with space for compiler output. Run the pair check locally where the closed evidence is held. For a normal route test omit `--copies` entirely. Each command checks the exact R05 packet and guide first, extracts only portable source dependencies into a new temporary directory and discards that directory on exit. No native import or launch.

~~~powershell
$Packet = "$Evidence\BornToEscape-Source-Remap01.zip"
$Guide = "$Evidence\BornToEscape-Dot-Remap01.md"
py -3.12 -B -S probe.py $Packet $Guide --copies "$Evidence\Pair"
if ($LASTEXITCODE) { throw 'Hold pair review' }
py -3.12 -B -S probe.py $Packet $Guide
if ($LASTEXITCODE) { throw 'Hold portable review' }
py -3.12 -B -S probe.py $Packet $Guide --cold
if ($LASTEXITCODE) { throw 'Hold interrupted-write review' }
~~~

* Pair mode passes the two detached records down a pipe to the compiled `archive::decode`, `encode` and `Journal::read`. It requires canonical island pages, adjacency and the exact newer record in the expected physical slot. It has no repair path. Adjacent generation numbers cannot independently establish a common slot or provenance.
* Route mode runs the existing chapter test journey through the Collector, roof or canal, bridge, boat and camp. It exercises a paid kit, obstruction and cancellation, re-opening, held use across a hitch, the transition from preview to solid mesh, HUD, Coil pose, stow and retrieval, focus loss and cancellation during a loaded move, relocation, interrupted writes, rest and two in-memory resumes. It covers both paths, two detail levels, three logical interaction devices and four rotations. Even 48 passes would leave the native renderer, Direct click hit tests, physical inputs, audio, actual process restarts and deployment unverified.
* Cold mode and pair mode are mutually exclusive. Cold mode earns the wood through both routes with the fire lit or out. It uses ordinary disposable files and the actual portable writer, lock and journal. Each of 48 writer processes deliberately exits without destructors at one named point. Two consecutive child processes must each reacquire the lock, resume, check both presentation tiers and walk back to the chest or bench. Each places any unspent kit without a second debit, cancels a loaded move, withdraws and redeposits the timber. These follow-up actions stay in memory. Both processes must leave every journal byte unchanged. No saved profile, arbitrary destination or command is accepted.
* On GCC or Clang add `--sanitize` to request address and undefined-behaviour sanitizers. A changed API, failed compiler or missing proof is a hold. Keep raw diagnostics private. Never relax the pins to run a different source.

### Expected results after interruption

| Last action or stop | What the two new processes should find |
|---|---|
| Paid kit, place action before writing, placement scratch flushed | Kit already paid for, one timber left, no committed chest |
| Placement published, committed, first submitted portable sample, or held input through 30 samples | One empty chest at the preview position, one timber in the bag |
| Stow, moving preview or move scratch flushed | One timber in the chest at the original position |
| Move committed | Full chest in the new position with the new rotation |
| Retrieve committed | Empty moved chest and one timber in the bag |

These checks simulate application termination at function boundaries. A pending file must remain unselected. A dropped process, arbitrary nonzero exit, wrong slot, altered pose, lost item or new fire state fails the check. The simulator cannot test hardware power loss, Windows-specific behaviour on another OS, Unreal rendering or playback of a sound event. The generation numbers belong only to these temporary test journeys.

## Tests

~~~sh
python3 -B -S -m unittest discover -s tests -v
~~~

To check the reader and writer against the published v3 codec, use only its headers, the pinned stretch header, `Core/BTEArchive.cpp` and `Core/BTEWriter.cpp` from AJ `4bcdf2a559b5a7624f37426b166967b026ab3b20`. Set `SRC` to `Chapters/BornToEscape/Source/BornToEscape` in that read-only reference and `OUT` to a fresh scratch directory. The fixture uses synthetic state. It neither constructs a World nor starts a game.

~~~sh
g++ -std=c++20 -Wall -Wextra -Werror -I"$SRC" tests/format_contract.cpp "$SRC/Core/BTEArchive.cpp" -o "$OUT/codec"
g++ -std=c++20 -Wall -Wextra -Werror -I"$SRC" tests/check_pair.cpp "$SRC/Core/BTEArchive.cpp" -o "$OUT/pair"
g++ -std=c++20 -Wall -Wextra -Werror -I"$SRC" tests/journal_contract.cpp "$SRC/Core/BTEArchive.cpp" "$SRC/Core/BTEWriter.cpp" -o "$OUT/journal"
set -o pipefail
"$OUT/codec" | python3 -B -S check_format.py --reader "$OUT/pair" --journal "$OUT/journal"
~~~

This checks 10 synthetic pages, 9 transitions and both physical slot orders at every prefix of the next record, including a clean retry. The pair executable also tests both orders of each complete pair and rejects missing, duplicated, non-adjacent, oversized, malformed or corrupted inputs and an impossible story with a valid CRC. This independent format check does not exercise gameplay.

The optional `--journal` check uses 16 synthetic exits and 32 new reader processes. It exercises both slots on disk, process-level locking, pending files, publication and readback. The independent Python projection checks the expected contents and orientation. Only supply local executables compiled from these fixtures.

## Scope and rollback

This kit consumes no licensed assets, maps, character packages, audio or player data from a checkout. The investigated map is `/Game/BornToEscape/Maps/FollowTheLights`, in the separate UE 5.9 candidate only. No main-game hooks, map edits, game builds, deployments or save migrations. Stop using the tools to roll back. Leave the evidence and existing builds intact.

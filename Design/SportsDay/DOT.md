# Sports Day | Dot handover

**READY FOR DOT INTEGRATION AND DEPLOYMENT** as joined source for an isolated UE 5.9 candidate. Native acceptance remains with Dot. No candidate, map, art, test run or deployment was produced by Astra.

## Short route

Use a duplicate of Dot’s integrated #186 Camp and Combat plus #191 Meridian P02 source, with its own disposable profile root. Keep the current working copy and launchers untouched. The public repository archives several native owners as patches. A checkout of main alone lacks the materialised hosts.

1. Get the #189 tree at the acknowledged head. Use Python 3.12. Set `$Source` to its root, `$Clone` to a Git clone containing the six commits below, `$Stage` to an unused directory outside all projects, `$Candidate` to the private duplicate and `$Review` to a new private `.patch` file outside it.
2. From PowerShell prepare the source and emit the proposed host diff. Run this block once with **camp** for #186/#191 with no sports overlays. Use **skating** instead only if the earlier #165 overlay is already applied to that host. Neither command writes into the candidate.

~~~powershell
py -3.12 "$Source/Tools/SportsDay/prepare.py" "$Stage" --repo "$Clone"
py -3.12 "$Stage/Tools/SportsDay/join_private.py" "$Candidate" "$Review" --host camp
~~~

3. Inspect the private diff, then apply it once from the isolated candidate root. Keep it off GitHub.

~~~powershell
git -C "$Candidate" apply --no-index --whitespace=nowarn "$Review"
~~~

4. Add the **six staged directories** from `$Stage/Source/ElasticBandManV2/` into the matching candidate module. They contain 35 C++ sources, headers and inline files together. Keep inline files under their original folders. If a module is already present, reconcile only its staged edits against the preserved local copy. Never compile a second copy of a provider. Retain the current module identity, build settings, generated-header convention, controls, Classic Coil skeleton and saves.
5. Use the private Development Editor build with Python and Geometry Script. Import or reuse the libraries below. Start with `-EBMSportsDay` on the existing standalone named adventure. This exposes the three portable clubs as their art and rig become available. No course or map edit is needed for them. Add the two site switches only when individually bound on a separate private successor. Leave the live and previous preview maps alone.

### What is staged

[STAGE.json](../../Tools/SportsDay/STAGE.json) pins 57 text outputs, including five module guides and their original importers. There are no generated packages or private inputs. With pre-collected pristine sources in their original relative paths, use `--tree "$Originals"` instead of `--repo`. With neither option the collector reads the pinned public URLs. It normalises UTF-8 BOM and CRLF, checks source identities, applies only listed joins and checks the joined identities before writing new files. The joined files in `$Stage` include the compatibility edits. Raw donor trees alone omit them.

| PR | Exact source | Module or dependency |
| --- | --- | --- |
| #165 | `1aa8ade0362b54eda8dd2aa463f9144f57d3fc03` | InlineSkates |
| #182 | `f82750ef5a6d721f0a51bb4a3b1e968ad19bf142` | HopStick |
| #184 | `6d8ee0155dea0adf8f6cbf12f771bbb6a3f37f70` | RideClub, including the shared bike balance solver and cycles.py |
| #185 | `143e5266a0f6cdf017360cbfc2b6082913850793` | MeadowGolf |
| #188 | `37ea598ede846311519691eb3f4662b8cbd690bf` | CopperMX |
| #104 | `3843b8a736fe376f4d3a74446e413ceb8fd020ef` | Only Tools/Meridian/forms.py and materials_editor.py |
| #189 | This handoff | SportsDay, host overlays, private patch generators and receipts |

The collector corrects the const journey parameter in #165’s read-only skating predicate. Portable installers accept the combined flag as well as their original flags. Activation guards cover wearing skates, mounting a pogo stick, taking a ride, borrowing the dirt bike and addressing the golf ball. The joined item hints, golf prompts and track sign route players to the visible pages. Match each importer with its own folder. Keep the two #104 helper files under the staged Tools/Meridian, separate from Dot’s city authoring tree.

## Native owners

The [camp](../../Tools/SportsDay/from_camp.patch) and [skating](../../Tools/SportsDay/from_skating.patch) overlays are alternatives. The generator uses **one** plus the golf prompt, for nine private host files in total. [JOINS.json](../../Tools/SportsDay/JOINS.json) records eight public reference identities before and after assembly. Differences elsewhere in a private file can be legitimate. The generator requires each changed context once, keeps untouched text and line endings, and stops on ambiguous edits.

If a later native edit changed an anchor, use the matching overlay as a guide and transfer only its affected lines. For the interaction file alone, `py -3.12 "$Stage/Tools/SportsDay/local_prompt.py" "$Candidate" "$OtherPrivatePatch"` emits a separate review diff. Use that only in the manual route. Never stack either overlay or the individual donor patches on a successful nine-file join.

| Existing host files under Source/ElasticBandManV2 | One joined contract |
| --- | --- |
| StretchTargeting/EBMPingMovement.h and .cpp | Keep one CalcVelocity and one PhysWalking. The former asks Roll for one scoped adjustment to walking. The latter asks Lift for a surveyed pogo or MX launch on the first iteration. A decline returns to normal walking. Preserve BeginPing, PhysFalling and all native flight checks. |
| CoilStretch/CoilStretchPose.h and CoilStretchPlayer.h | Add Skate, Pogo and BalanceRide to the same solver. After the native captures, use the unclaimed Working frame once. Only an ordinary eligible fall can carry a pogo or MX aerial pose. Keep firing, Field Hands, hang, stretch, reach, roll, wall spring, ski and seat ownership. The worker reads pose data only. |
| VillageJoin/EBMVillage.h and EBMShelves.cpp | Install the three portable components once on the same pawn. Require the actual course registry for site pages. Keep the Tug Gate entry and the existing Village and equipment guards. |
| Storybook/EBMStorybook.h and .cpp | Register one Sports Day desk on Out and about. Hide the five separate shelf rows when grouped. Descend to the original providers and return through topic, club, desk and shelf. Preserve confirmation checks, profile stamp and existing direct shortcuts. |
| EBMBuildingInteractions.cpp | Attach Meadow Golf to the existing prompt, verb, target and press dispatch. Arcade and optional Fire Practice keep priority. A second press in the same frame cannot strike twice. Preserve Rivercrest, ski counters and controller routing. |

Keep #145 Journey, Workshop and Storybook, #155 Village, #153/#166 Reach and Roll, #156/#176 Field Hands and Loop Flight, #186 Tug Gate and Bobbin, #191 P02 and all later accepted local fixes. Use the current unified stretch, `-EBMStartMenu -EBMJourneys` and the 47-bone Classic Coil pose. Do not set `-EBMNoStretchPose`. The existing CanFreeSwing predicate only checks eligibility. Leave free swing, city services, online and all held features off. Preserve #191’s atlas, lighting, M02 joins, Zermatt, the six shops and any separate #192 work.

## Private art and course bindings

With play stopped, execute each needed `$Stage/Tools/<module>/import_editor.py` once in the disposable editor. Each fresh root contains the listed original meshes and one material. Preserve any already imported accepted library and isolate incomplete imports. Include the selected roots in the cook. The full five libraries total 36 meshes and five materials.

| Module | Content root | Meshes | Admission |
| --- | --- | ---: | --- |
| InlineSkates | `/Game/Generated/InlineSkates/I01` | 6 | Sports Day or `-EBMInlineSkates` |
| HopStick | `/Game/Generated/HopStick/P01` | 4 | Sports Day or `-EBMHopStick` |
| RideClub | `/Game/Generated/RideClub/R01` | 14 | Sports Day or `-EBMRideClub` |
| MeadowGolf | `/Game/Generated/MeadowGolf/G01` | 4 | `-EBMMeadowGolf` plus the bound course |
| CopperMX | `/Game/Generated/CopperMX/MX01` | 8 | `-EBMCopperMX` plus the bound circuit |

**Meadow Golf.** On a separate private course copy add one `/Script/ElasticBandManV2.EBMMeadowGolf`. Set all three Holes rows in actual South Link order. Use six distinct, nonblocking Tee and Cup actors over real static ground, optional individual Pin actors and tight Sand bounds. Keep references loaded together. Required length is 27–120 m per lane. Never exclude a whole fairway or terrain mesh as the pin. Use the staged Design/MeadowGolf/DOT.md for placement and contact details.

**Copper MX.** On a separate private successor add one unscaled `/Script/ElasticBandManV2.EBMCopperMX` at Copper Works. Follow the existing dirt with the closed DirtCentre spline in travel order. Point zero is the line. Use 8–256 points, 170–520 m total, a 6 m clear approach and a measured HalfTrackCm of 220–600. Set 1–12 real crest indices in RampPoints, each with 19 cm rise over roughly 2.5 m, at least 6.85 m after the start, 14 m before the finish and 16 m from the next crest. The rider still needs real support and swept clearance. Keep RideClub/cycles.py in place for the MX importer. See the staged Design/CopperMX/DOT.md for details.

## Player progression and withdrawal

Open **Adventure Book → Out and about → Sports Day**. A 100 m skate, three verified pogo landings, one pair of opposite bends on any Ride Club model, a completed golf hole and a timed MX lap each earn one star. Any three give the champion title. All five give the all-rounder title. All three portable clubs can earn the first title without either private course.

The desk reads the original `skateclub`, `hopper`, `rideclub`, `meadow` and `coppermx` records. Original providers own purchases, recipes, contact, rewards and times. No sixth save page, additional payout or migration. The desk can pack a saved pair even if the meshes are unavailable. Pogo and street selection are session-local. Returning a borrowed bike asks for confirmation. Finish a live golf shot or record an unsaved result before switching.

Dot owns native import, contact and input acceptance, profile save and reload, course clearance, performance and deployment. The source has not been compiled, exercised or visually assessed by Astra. For withdrawal, remove the relevant flags and retain the validators for existing progress. For full rollback reopen the preserved project with its own original profile root. Never give a newer sports save to an older game missing its domains.

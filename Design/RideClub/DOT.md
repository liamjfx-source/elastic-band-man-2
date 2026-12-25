# Ride Club

**Source handover • V2-023I.** Take a fresh named-adventure copy to **Adventure Book → Out and about → Ride Club**. Each page shows where to get the kit and how to use it. Make one at the workbench, or buy one from the open shop. Choose Ride and move as usual on a clear path. Reverse to brake. Reopen the page to switch or pack it. Skates or pogo take precedence. Pack them before choosing a street ride.

| Ride | Price | Timber | Metal | Rubber | Crafting XP | Flat assist and ceiling |
|---|---:|---:|---:|---:|---:|---|
| Skateboard | £13 | 2 | 1 | 1 | 13 | 1.36×, 9.2 m/s |
| Push scooter | £21 | 1 | 2 | 1 | 18 | 1.53×, 10.1 m/s |
| BMX bike | £37 | 1 | 3 | 2 | 23 | 1.69×, 11.2 m/s |
| Mountain bike | £54 | 2 | 4 | 3 | 28 | 1.84×, 12.4 m/s |

The numbers are provisional. Buying gives no XP. Each item and its purchase or craft receipt live together in the existing Journey transaction. The current ride, partial bend, wheel phase and active pose are transient. A cold load starts on foot. The four sets of completed pairs stay in that named profile. Their one-time bronze, silver and gold medals pay £1, £3 and £5 at 1, 5 and 12 pairs **per model**. No new currency, save slot format, combat XP or loot channel.

## How it plays

Move along a clear path and make a wide S. The first bend prompts the opposite direction. Finish the second within six seconds. Each bend requires at least 2.45 m of motion and about 39 degrees of accumulated signed turn from actual displacement. Spinning on the spot, reverse braking, moving bases, free falls, overwritten poses, hitches, sudden reversals and position jumps outside the travel bound break the attempt. After gold the ride remains playable and challenge messages stop.

The usual character and walking component own speeds, steering, braking, gravity, ledges and collision. The temporary speed cap uses the selected walk/run speed and slope. Mountain tyres allow a greater grade on otherwise walkable surfaces. No mounted passenger, key, camera, collision shape, movement mode, input profile or actor position is added. Wheels are visual. On a step, wall overlap, missing wheel support or an incompatible action the player reverts to ordinary movement. The presentation can resume after regaining clear footing. This is ground riding, with no new airborne tricks.

While moving, real distance turns the wheels. Active acceleration drives the pedals or the pushing foot. Coasting lets the wheels turn without pedalling. The shorter BMX steers more quickly. The bar turns with the fork. The worker aims both palms at its moving grips and both feet at the pedals or footboard. The skateboard has a sideways stance and independent balance arms. Every active frame needs the actual final foot sockets and, where present, grip contacts to agree with the targets. Without those contacts the next acceleration request has no ride boost. The existing gameplay pose, shot, work, skates and hop poses keep priority.

## Native join

Use a new private project based on the actual #176 Field Flight source, including #145 named transactions, #155 Village shelves, the existing #153 pose, #156 hand tools and #135 movement. Keep the current controller and other native guards. A checkout of public main alone holds several of these as source archives.

1. Add the entire Source/ElasticBandManV2/RideClub directory. Keep balance.inl there. Pick **one** row and apply its Tools/RideClub diff at the root of the materialised host. REFERENCES.json lists LF before/after text hashes for each reference. Carry forward Dot’s later edits.

| Existing additions to Field Flight | Diff |
|---|---|
| Neither | field.patch |
| #165 InlineSkates on #156 | skates.patch |
| #182 HopStick on #156, no skates | pogo.patch |
| #165 first, then #182 on #165 | both.patch |

The edits add one pose frame, one capture, a single guarded CalcVelocity call and a shelf registration. With skates, the existing CalcVelocity owns the dispatch and calls the street assist only if skates declined it. Leave any #182 PhysWalking in place. Rebuild from the saved pre-join donor when later combining different rows. Avoid stacking alternate diffs.

2. Build the Editor target in the private copy. Keep Tools/RideClub/cycles.py and import_editor.py together. The importer expects the original Tools/Meridian/forms.py and materials_editor.py from #104 `3843b8a736fe376f4d3a74446e413ceb8fd020ef` as siblings under Tools. Execute the importer in a disposable editor with Geometry Script and Python and no PIE. It refuses an existing destination. Include `/Game/Generated/RideClub/R01` in the cook. Fourteen original meshes and one shared opaque material. The runtime uses at most seven movable components. No city, road, clock, ski content, external package or map installation.
3. Keep the ordinary standalone Journey, Village, unified stretch and Classic Coil setup. Add `-EBMRideClub`. The page stays hidden if the switch, rig or library is unavailable. To withdraw it remove the switch and keep module registration for saves that contain these items. For a full rollback reopen the earlier project and its matching isolated save root. Never open newer profiles in an older project lacking the item rules.

## Dot’s evidence still required

Source only. Native build, placement and contact, turns and gearing in motion, wall and ledge behaviour, handoff to shots, tools, skates and pogo, transactions and cold load belong to Dot. Authoring did not run a build, importer, game or tests. Preserve the last released build and all personal saves.

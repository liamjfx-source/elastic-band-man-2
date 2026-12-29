# An animated checkpoint patrol

Liam's #113 gameplay video shows a real fight on a placeholder Checkpoint Guard. This is an optional original design for that actor, pending his visual review. A painted metal drum hovers on two ducted fans. It watches through a moving camera, raises a shutter, winds back a pair of sprung pads and punches at a marked spot. The actor still owns its position, collision, pursuit, health, rewards and respawn. No licences, new third-party content or imported character meshes are needed.

## Dot's integration order

1. On a duplicate of the connected candidate, keep the freight population, its marker labels and the B1 and Prototype Overseer adapters from faf430d41a9d1222bc6cbefbf959d5f6b869dfa3. Keep #110 and #113 as accepted on main 4eab686dfe6c0051ff592fa7473aa848ee251b55. Do not stage a map, alter an approved creature or change the camera, weapon or controller.
2. Copy Source/ElasticBandManV2/Checkpoint. The class is a transient actor component. It groups articulated pieces on the original node by shape and finish. It uses the engine's existing basic mesh and colour material paths. Include those paths in any future cook that strips dynamic references. No module change is needed.
3. See Tools/Checkpoint/freight.inl for the two insertion sites. Add the header to the private EBMHostileFreightCombat.cpp and one Install call just before Units.Add(N) in Populate, using the existing Name from EnemyName. This location is published in Tools/HostileCity/overseer_adapter.json. The population file itself remains private. The named guard's old Shape is hidden with visibility only. If the private placeholder consists of several pieces, tag just those extra placeholder mesh components EBM_FREIGHT_PLACEHOLDER before Install. Never tag authored or shared scenery. Restrict calls to current placeholders if some markers already have final art.
4. Reconcile Tools/Checkpoint/contact.patch against the private existing melee branch. Keep the actual contact range, leash, visibility and next-attack checks. Call Release exactly once per eligible frame after those checks and before consuming the cooldown. False waits for the cue. True continues down the original attack branch with the original incoming damage or zero after a dodge. If the private owner adds any subsequent flat damage, skip that deduction when Incoming is zero. Keep the existing recovery guard. Leave the accepted attack animation, hit XP, money, healing and special logic alone.
5. Build the private UE 5.9 candidate and enable -EBMCheckpointPatrol for review. Without the flag, no Install succeeds and contact resolution passes through. For rollback return to the previous candidate or omit the source and two hooks. Never replace any live save, source project, actor marker or level.

## Readable combat

| Existing marker | Pose | Warning | Radius |
| --- | --- | --- | --- |
| Checkpoint Guard and named Sentinels | Red shell, alternating padded cuffs | 0.91 s | 91 cm |
| Pursuers and Containment Runner | Teal shell, swept fins | 0.70 s | 69 cm |
| Research Warden and Containment Overseer | Purple shell, paired shields | 1.12 s | 123 cm |

The ring stops following the player as soon as it is drawn. A move outside its radius or more than 60 cm vertically clears the mark. A lost contact cannot produce a delayed invisible attack. The old 1.4 s rest starts on release, making these attacks less frequent. The cue waits for an actual supported target position. Timing, reach and style are proposals. No forced order or skill gate. Prototype Overseer, custom #102 combat actors, unrelated enemies and peaceful residents are excluded.

The artwork and motion are source only. Dot owns compilation, performance checks, game footage and all native acceptance. In particular assess the private placeholder composition, height and ring on actual terrain, occlusion, original target selection, interruption by defeat, carried state across respawn, and frame cost of the grouped moving pieces. Local sampling drops to about 12 Hz beyond 20 m and holds the last silhouette beyond 46 m. No tests were run by Astra.

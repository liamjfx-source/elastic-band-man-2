# V2-012A: native character dynamics candidate

Source-only changes from the accepted Woodland main. The original Tanglewraith rig and textures are unchanged. The candidate uses static collision-backed anchors, line-of-sight revalidation, a bounded damped spring, tension-dependent launch that preserves existing momentum (capped), grounded charged bounce, cancellation on invalid geometry/recovery, and three coloured collisionless tether strands. The strands are provisional visual geometry, not actual skeletal arm deformation. At rest, airborne, hanging and attacking states request optional animations only if they use the imported hero skeleton. Missing clips hold the current pose; do not substitute another character. Walk/run assets remain the existing rig targets.

Provisional force, speed, recharge and XP tuning. Manual right-click hold/release or mobile grapple control retains existing mappings. Space or mobile jump charges while grounded. Cancel if the anchor is destroyed, blocked, invalid or out of range. Existing spring-arm camera collision remains; probe radius set to 16 cm. Native input edge handling, touch camera, controller mapping, real feet/hand placement and LOD must be checked.

Remaining abilities: skeletal deformation/IK, authored idle/jump/land/attack/hang clips, actual ledge grab and climb, wall bounce, rolling/squeezing, dual-anchor slingshot, remote tethers, movable objects, reaching switches, loose-band absorption and out-of-bounds recovery. Do not treat the physics spring or visual strands as completion of these distinct features.

Portable test:
    g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined -I Source/ElasticBandManV2 Tests/elastic_native_math.cpp -o /tmp/elastic
    /tmp/elastic

Native acceptance: verify compilation, imported skeleton/mesh identity and pose; test hold/release from ground/air, momentum conservation within speed cap, unobstructed and blocked anchors, enemy/resource rejection, death reset, world geometry collision and high/low level reach. Observe actual camera clipping, animation transitions, foot skating, jump landing, hand socket alignment and frame time. No engine or device claims from arithmetic tests. PR #10 local persistence remains independent; reconcile scoped EBMWorld edits before integration.

Portable execution: 112,000 force/release/bounce combinations plus edge assertions passed with GCC C++17, warnings-as-errors and UBSan against the exact accepted EBMProgression.h. Native testing remains outstanding.

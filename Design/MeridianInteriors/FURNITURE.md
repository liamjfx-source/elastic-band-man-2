# Private furniture fitting

Use the matching pack's `roles.json`. The six shop addresses come first. New furniture is separate from the original art, till, seats, room collision, lights and shop activity. Dot chooses the actual native assets. No game path, pack dimension, pivot or mesh is presumed.

## Where to look locally

| Role in the schedule | Candidate collection to review |
| --- | --- |
| Print, periodical, proof and map displays | NeighborhoodMarketRealistic PrintRack A–C with matching fill |
| Metal storage, grouped stock, service worktops | NeighborhoodMarketRealistic StorageRack, shelf-fill and ServiceCounter variants |
| Reading corners, lounge, work and tea tables | FreeFurniturePack tables, lamps, chairs, armchairs, TV or sofa, only where the complete arrangement fits |
| Lenses, instruments, sealed glassware and casework | Laboratory collections and approved local display fittings |
| Bread, produce, cutting boards and small service arrangements | AstraStorefronts or matching market stock |

Use the original P02 checkout. Keep lamps and store displays decorative. Do not introduce a light owner, trigger, service, NPC, new door or second checkout.

## Placement contract

Each row in `rooms` links the address, programme and new mesh group. Each `slots` entry contains a stable slot key, a role from `role_notes`, room-local XY in metres, a front direction relative to the room, a **bottom centre** in Unreal world centimetres, a world-facing yaw in degrees and an envelope in **depth, width, height** centimetres. The room origin is the centre of the original P02 lot. +X points into the room and +Y points right from the door. Depth runs along the display's front direction. The anchor is on the physical floor at local Z +5 cm. Allow for the thin decorative finish during final placement.

The requested envelopes stop 2.10 m from the outer room edges, avoid the projected 4 m central aisle and reserve at least 1.41 m from the original furniture rectangles and one another. The aisle rule is for new slots. It does not redefine the original layout. An unsatisfied request is omitted. Check actual collision, stock overhang, doors, camera, customer approach to the till and walking clearances on site.

## Optional bulk conversion

Dot can use `measured_plan.py` once the local stock is measured. The private input is a JSON object with an `items` array. For each approved static item or complete fixed arrangement, supply these fields.

| Field | Required value |
| --- | --- |
| `alias` | Private local identifier using letters, digits, underscores or hyphens |
| `role` | Exact role key from this pack's schedule |
| `approved_for_role` | Boolean true only after native review |
| `min_cm`, `max_cm` | Measured three-component bounds relative to the actual placement pivot at unit scale, including feet, stock, attachments and collision |
| `forward_degrees` | Measured local yaw of the face the visitor sees, +X at 0° and +Y at 90° |

~~~powershell
py -3.12 Tools/MeridianInteriors/measured_plan.py "$S1" "$Measured" "$NewPrivatePlan"
~~~

Use a fresh JSON output outside Git and Unreal. Repeat with C1 and its own role catalogue if desired. The result contains world pivot locations and yaw, selected aliases, unresolved roles and no paths. It accounts for offset pivots and projected width and depth, never rescales a mesh and does not import or spawn anything. Stock substitution is restricted to aliases approved for that exact role. An item that does not fit stays unresolved. Keep the placement review and any references to local assets off GitHub.

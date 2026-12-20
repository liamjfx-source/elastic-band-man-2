# Hostile City Freight Yard & Approach — V2 Handover

- **Branch:** `ai/grok/v2-hostile-freight-yard`
- **Target Separate Level:** `/Game/Generated/HostileCity/L_HostileCity_FreightYard`
- **Game Plan Pre-Development Read:** `GAME PLAN READ: YES` (Chapters 01, 02, 03, 10, 11, 12, 13 reviewed; Option D concept maps verified)
- **Isolation Guarantee:** Separate Unreal level only (`is_partitioned_world=False`, `default_game_mode=GameModeBase`). Zero edits to Friendly City, Woodland, V1, or any live build. Zero Friendly City furnishings.

## 1. Configurable Join Anchors & D3 Flooded Works Gate (NO Guessed Values)

None of the six Option D world-join parameters are confirmed in the Game Plan (Ch. 12 lists dimensions/road layout undecided) or concept maps (all marked *Not to scale*). Additionally, **D3 Flooded Works** has a map discrepancy:
- `Hostile-city-street-plan.png` & `Hostile-City-Building-Index.png` place D3 at **1 Pump House (B1, NW)**.
- `01-Regional-roads-and-dungeons.png` places D3 on the **north-east edge (D1)**.

Accordingly, **all six join values and `d3_location` default to `null` (`UNCONFIRMED_INPUT_REQUIRED`)** in `Design/HostileCity/freight_yard_layout.json`, and the generator **strictly gates connecting roads and D3 placement**:

| Configurable Input | Default | Expected Schema | Gated Behaviour When Missing |
|---|---|---|---|
| `world_origin` | `null` | `[x_cm, y_cm, z_cm]` | Internal blockout spawns in local space; **0 connecting roads placed** |
| `scale` | `null` | Positive `float` | Internal blockout uses local `1.0` cm proportions; **0 connecting roads placed** |
| `riverbank` | `null` | `{east_bank_x_cm, water_z_cm, quay_top_z_cm, channel_width_cm}` | Riverbank quay connecting road gated (**0 placed**) |
| `bridge_landing` | `null` | `{x_cm, y_cm, z_cm, deck_width_cm}` | Bridgehead-to-street connecting road gated (**0 placed**) |
| `road_height` | `null` | `float` (cm) | Internal streets use local `Z=0`; connecting roads gated (**0 placed**) |
| `rail_alignment` | `null` | `{entry_x_cm, entry_y_cm, z_cm, gauge_cm, heading_deg}` | External freight rail connector gated (**0 placed**) |
| `d3_location` | `null` | `"nw_pump_house_b1"` \| `"ne_industrial_belt"` \| `{"x", "y", "z"}` | **0 D3 Flooded Works entrance actors and 0 D3 connecting roads placed** |

See `Design/HostileCity/freight_yard_join_markup.png` for the full top-down & west-to-east join gate diagram.

## 2. How Dot Runs the Generator in Unreal Engine 5.9 (Windows)

### A. Default Unconfigured Preview (Local Blockout Only — 0 Connecting Roads, 0 D3)
In Unreal Editor 5.9: **File → Execute Python Script** → `Content/Python/generate_hostile_freight_yard.py`
- Creates `/Game/Generated/HostileCity/L_HostileCity_FreightYard`
- Spawns all 6 Building Index structures + readable entrances, B5 Freight Yard (main gate, Roaming Prototype surface boss arena, 2 freight sheds + docks, 2 overhead gantry cranes, 3 internal rail sidings, 3 rolling stock pieces, industrial props), internal yard streets, elevated rooftop shortcuts (`R1`, `R2` stopping short of B5, `R3`), and `UNCONFIRMED_JOIN_GATE` beacon pylons + `TextRenderActor` callouts.

### B. Configured Integration Run (Once Option D Anchors & D3 Location Are Confirmed)
Pass a JSON config file via environment variable `EBM_HOSTILE_JOIN_CONFIG=/path/to/hostile_join_config.json` or call from UE Python console:
```python
import generate_hostile_freight_yard as g
g.generate(config_path=r"C:\path\to\hostile_join_config.json", overwrite_existing=True)
```
When all 6 join inputs are supplied, the generator unlocks `06_Connecting_Roads_Configured`. When `d3_location` is supplied, it unlocks `07_D3_Flooded_Works_Configured`.

## 3. Asset List (Industrial-Only — Zero Friendly City Furnishings)

| Asset ID | UE Path / Class | Category | Usage |
|---|---|---|---|
| `SM_HC_Blockout_Cube` | `/Engine/BasicShapes/Cube.Cube` | Structural Blockout | Buildings, freight sheds, loading docks, blast walls, internal streets, catwalks, containers, rolling stock |
| `SM_HC_Blockout_Cylinder` | `/Engine/BasicShapes/Cylinder.Cylinder` | Industrial Cylinder | B5 surface boss arena pad, smokestacks, tank cars, cable reels, join gate beacons, D3 cistern (when configured) |
| `BP_TextRender_Signage` | `unreal.TextRenderActor` | Readability Signage | Building Index signs, B5 Main Gate & Boss Arena labels, `UNCONFIRMED_JOIN_GATE` callouts, D3 portal sign (when configured) |
| `P_PlayerStart_Inspection` | `unreal.PlayerStart` | Level Marker | Isolated inspection spawn at B5 Freight Yard main gate approach |
| `M_HC_Concrete_Industrial` | `PLACEHOLDER_BLOCKOUT_MATERIAL` | Planned Material Slot | Weathered poured concrete (sheds, docks, blast walls, arena pad, streets) |
| `M_HC_Corrugated_Steel` | `PLACEHOLDER_BLOCKOUT_MATERIAL` | Planned Material Slot | Warehouses, freight sheds, shipping containers, quay repair shed |
| `M_HC_Steel_Gantry_Catwalk` | `PLACEHOLDER_BLOCKOUT_MATERIAL` | Planned Material Slot | Overhead gantry cranes, rooftop shortcut catwalks, steam pipe bridges |
| `M_HC_Rail_Ballast_Steel` | `PLACEHOLDER_BLOCKOUT_MATERIAL` | Planned Material Slot | Internal B5 rail sidings and gated external rail connector |
| `M_HC_Unconfirmed_Gate_Beacon` | `PLACEHOLDER_BLOCKOUT_MATERIAL` | Join Gate Marker | High-visibility pylons marking unconfirmed Option D join inputs |

## 4. What Was Actually Tested & Honest Limitations

- **Tested offline (Linux box, Python 3.13):**
  - `Tests/test_hostile_freight_yard.py`: layout JSON schema & cm bounds, all 6 `UNCONFIRMED_INPUT_REQUIRED` null anchors, D3 unconfirmed dual-candidate schema, all 6 Building Index footprints, B5 Freight Yard contents, rooftop shortcut clearances & no-B5-bypass check, zero Friendly City forbidden terms, AND 4 mocked-`unreal` dry-runs (default unconfigured = 0 connecting roads & 0 D3; partial config = still gated; full config NW candidate; full config NE candidate + custom `{x,y,z}` + invalid input rejection).
  - Existing V2 Design Python test suites (`Design/Art/test_intake.py`, `Design/Woodland/**`) re-run with 0 regressions.
- **NOT tested (Native Unreal Verification PENDING):**
  - Native Unreal Engine 5.9 Editor script execution, live viewport rendering, physical Pawn/collision traversal, and live Option D world-join alignment against Friendly City are **PENDING** — Unreal Engine 5.9 is not installed on the Linux box and the Windows host is offline. Dot will run the generator in UE 5.9 and verify the live join.

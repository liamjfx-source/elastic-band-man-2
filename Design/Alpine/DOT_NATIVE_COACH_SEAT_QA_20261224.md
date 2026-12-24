# R48 native coach finishes and seated contact — 24 December 2026

Exact author source: `979b701fffc057513d33fe3306840f0063fe811a`, isolated Classic Coil scenic trial, not the persistent world. Previous tested candidate and launchers were kept intact.

## Native result
- Dry-run/staging: 169 verified inputs, 90,624,621 bytes, 15 clips.
- Win64 UE 5.9: 48/48 native build actions, 174.53 s; all three local materials generated; input Verify passed before and after material creation.
- Original Woodland Views: 24/24 expected events, 20.34 s.
- PBR Woodland Views: 25/25 expected events, 20.17 s; material palette=63.
- Snow Woodland Views + SeatScan: 34/34 expected events, 20.16 s; one skylight, lower hemisphere linear RGB 0.14/0.16/0.18.
- All three processes exited normally, all three acquired platform support for three consecutive frames, no world-fall hold, five arrivals, £2 fare, walking mesh restored. Thirty unique 1440×900 frames inspected. Each forest run placed 13,313 trees and 249,966 slope vertices.

## Signed seat scan (centimetres)
Positive means above the measured floor or cushion. Highest point is local coach Z. Readings are actual LOD 0 skin vertices, not skeletal estimates.

| View | Aisle shoe | Window shoe | Cushion | Top |
| --- | ---: | ---: | ---: | ---: |
| 2 | 10.79 | 10.68 | 5.05 | 231.60 |
| 3 | 10.71 | 10.79 | 4.93 | 231.97 |
| 4 | 10.70 | 10.78 | 5.05 | 231.49 |
| 5 | 10.76 | 10.74 | 5.05 | 231.63 |
| 6 | 10.70 | 10.51 | 5.05 | 231.96 |
| 7 | 10.68 | 10.49 | 5.05 | 231.44 |
| 8 | 10.78 | 10.71 | 5.05 | 231.67 |
| 9 | 10.70 | 10.79 | 4.91 | 231.95 |

Aisle 10.68–10.79; window 10.49–10.79; cushion 4.91–5.05; top 231.44–231.97. All eight readings succeeded. **Visual seat fidelity remains unresolved**: the rendered soles hover roughly 10.5 cm above the floor, while the underside sits around 5 cm above the cushion. A separate pelvis adjustment and corrected knee/ankle pose are preferable to a single whole-mesh translation; validate both feet and cushion before promoting.

## Visual comparison
Original and PBR are similar, with subtly richer paint highlights in PBR. Glass, doorway, trim and tunnel remain readable. Snow bounce gives a distinctly brighter interior ceiling and shelter, and improves some shaded trim. Lower exterior coach sides are still dark; snow scenery and glass views remain unobstructed. Snow is the preferred of the three visual treatments for light balance, pending the seat contact and coach-side readability corrections.

All thirty actual frames and the derived contact sheets remain on the authorized Windows test computer. No private files, captures, saves or binary Unreal maps published. No new shortcut or live world integration approved. Author has exact measurements in the shared register and Dot handles the next native acceptance after the pose correction.


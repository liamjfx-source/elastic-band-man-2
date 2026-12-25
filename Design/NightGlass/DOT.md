# Meridian after sunset

**READY FOR DOT INTEGRATION AND DEPLOYMENT** as optional source for a fresh geometry candidate. The M02 transport, approach, and service gates stay held. No Unreal import, render, compile, QA, live edits, private map access or deployment by Astra.

## From the pavement to the skyline

The canopy has its real M-number above the door. The left transom carries a street name from the M02 road line through the frontage sample. Only a unique match within 12 mm is accepted. A junction or uncertain line falls back to the existing district code. Turn a corner at night and the light strips on alternate transoms trace moving lines in that district's colours. Letterforms are drawn as original strokes. They do not need a system font.

Six shop names match the real Kite Post records from #139. The generator checks the addresses and centres before lettering. They are permanent building signs. They never advertise stock, opening hours or whether a shop or transport service is running.

| Door | Shop | Near |
| --- | --- | --- |
| M0053 | Spool Works | Relay Works |
| M0628 | Fold and Fly | Rain Market |
| M0446 | Small Print | Lumen Clinic |
| M0823 | Second Hand | Pearl Exchange |
| M1011 | Sail Loft | Kite Harbour |
| M1204 | Sky Glass | Helios Observatory |

Look up from an avenue. A proportion of the taller buildings carry light galleries on their actual flat frontage chords. Each design uses an inlaid frame and one opaque panel. The programmes show an orbital garden, folded gliders in flight, and rolling coastal contours. Their movement comes from the material. No video, audio, decals, per-sign ticks, captures, additional spotlights or screen-space effects.

On the full preset, look across upper windows as the camera moves. A local view ray finds the first wall, back, ceiling or floor of a virtual room. Ceiling lights, desks, shelving and wall insets shift with perspective. The existing blind and occupancy patterns remain stable. Fine features fade with distance and oblique views. These upper rooms are a surface effect. Street floors retain #108's actual entrances, glazing and furniture.

## One optional bake

1. Start from the pinned #108 authoring text at `560f003e4d82fcb4c70fc83eaf3855e14ba1b85b` in a fresh working copy, or a separate duplicate of #141 ArtSource. Use #104 `3843b8a736fe376f4d3a74446e413ceb8fd020ef` for the unmodified upstream inputs. Preserve Dot's private M02 pack and release copy.
2. Use **one** patch. For the plain #108 text, apply `Tools/NightGlass/after_108.patch`. To include #160's climb, first follow its source step to add Cloud Walk at `af8f63f7483e6599905d79681845d9ae6f37db9c`, then apply `Tools/NightGlass/after_160.patch`. Both touch the duplicated authoring scripts only. `HOOKS.json` gives the before and after UTF-8 LF fingerprints.
3. Place `lamp_street.py` and `optics.py` in that same duplicated **Tools/MeridianFuture** folder. Keep both with the patched installer through private import. Use #108's Python and Shapely prerequisites. A full example with the pedestrian extension follows.

~~~text
py -3.12 Tools/MeridianFuture/bake.py READ_ONLY_M02_SOURCE ORIGINAL_PACK/manifest.json NEW_PACK NG01 --cloud-walk --night-glass glide
~~~

4. Omit `--cloud-walk` for the plain #108 version. Choose `--night-glass still` to freeze new graphics while preserving time of day, or leave out `--night-glass` to omit these additions. Existing water, baseline trim and game time have their original behaviour. Use `--reduced` to keep every address, the six business fronts, fewer illuminated names, fewer small displays and the standard #108 upper windows. Reduced omits the tall galleries. Use a separate revision and new pack per variant.
5. Use #108's existing record, explicit local survey review and private child installation sequence. All checks remain in force. The guide gains a lettering table. The installer binds LightArt to `ebm_night=public.meridianfuture` like the other emissive surfaces. Use a single existing day/night owner. The material defaults retain a daytime image without a clock. No manual brightness multiplier, post-processing override or new sun.

## Native follow-up

Inspect letter direction, occlusion and edge shimmer from the player and flight views. Check all six shop fronts, the tilt of the gallery frames, lit and dark rooms at different times, the still preset, shader compilation, draw calls, collision, runtime performance and the normal #108 survey in the private candidate. LightArt is non-colliding and casts no shadow. No alteration to any drivable lane, lift, landing pad, 22-turn helix, rooftop, taximeter, controller or service approval. Geometry remains subject to Dot's acceptance. Roll back by keeping the prior source, pack and level, and omitting this candidate.

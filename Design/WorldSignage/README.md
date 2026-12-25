# V2-021S — Existing-world signage register

Scope: source audit after the V2-026B/C lighting source handoff. Native lighting placement remains the prior task for Dot. Read the EB2 Game Plan and the 24 December Lighting Plan and follow the live developer register. Main source baseline `367c34c01329a2dfeaf615b296ba3fa6fff36b4a`.

## Evidence and coverage

- 110 register rows, including 12 approved/protected shop signs, 20 known slide-route entries with exact names still pending, and 78 other venue/entrance/route rows. These are not 110 missing buildings or an exhaustive current-world count. {"APPROVED_PROTECTED":12,"EXISTING_FASCIA_REVIEW":8,"EXISTING_SIGN_REVIEW":12,"SURVEY_EXISTING":33,"EXACT_NAME_AND_ANCHOR_PENDING":20,"EXISTING_ROUTE_SIGN_REVIEW":17,"ANCHOR_PENDING":8}.
- PR #43 is merged and all twelve matching mesh receipts exist. Do not reauthor, duplicate, retitle or change these asset files. Their native import remains pending in the published receipt.
- Hostile City frontage signs, B1 room signs, hospital direction signs, piste boards and coaster signs already exist in source evidence; review and preserve when adequate. A map marker is not evidence of a physical sign.
- `reference_xyz_or_xy_cm` is a source reference point (sometimes XY only), never a mount transform. The native level is private and has changed after earlier receipts. `source_status` records what is established; `native_status` starts SURVEY_PENDING. No current-room or building-level completeness claim. Missing exact names are null rather than invented. 
- Do not use the superseded Option D freight layout coordinates. New Zermatt/POLARIS and Newbottle work is not counted as existing; follow the current built world.

Read `register.csv` for editable register and `register.json` for machine use. No assets or current map changes in this PR.

## Distinct visual treatments

Friendly City: large raised shop lettering, enamel, timber, brushed metal, varied silhouettes and modest halo/backlighting. Use each approved identity as supplied. Alpine: larch/stone bases, weatherproof dimensional typography, warm 2700–3500 K station/inn light and snow-readable trail grades. Hostile: bolted steel, restrained enamel, raised stencils, localized task/wayfinding light; no decorative shop glow. Rivercrest: distinct attraction silhouettes, readable queue/exit text and steady, shielded lighting. Hospital: diffuse 3500–4500 K panels, accessible icons, independent emergency route circuits.

All signs must be fit to real facade/bracket/support. 2.3 m walking clearance as the plan's starting point, no blocking doors/windows or existing routes, no floating boards; retain native capsule/camera/stretch clearance. Use physically modeled letters/housings, no camera-facing text. Emissive text alone is not actual illumination. Use bounded local spill tied to the existing sign light state, opening hours and switches, with emergency circuits independent. Preserve day/night clock and exposure. Test noon/dusk/night, normal/max zoom and device performance. Do not duplicate existing signage or relabel an unimplemented business. Use existing exact names and protect private memorial text.

## READY FOR DOT INTEGRATION AND DEPLOYMENT — audit tooling only

Once current lighting integration is completed/handed off and native slot is free:
1. Run PR43's approved `ue_import_survey.py` on isolated successor and the new read-only `Tools/WorldSignage/survey_world.py` on the **current loaded level**, with streaming districts loaded in separate surveys. It records every actor, label, transforms, bounds, tags, actual text components, mesh identities and local light components; candidates are hints, never an exhaustive building classifier. No save, map modification or placement. Keep raw reports private.
2. Walk the actual world and reconcile all records, including unmatched doors/facades, anonymous buildings and WP1–WP20 names. For each stable venue/entrance, record exact label/actor path, district, purpose, actual mounting transform, signs already present, circuit, screenshot, status (approved-existing/preserve, missing, replace, repair-light, not-applicable or blocked) and unique ID. Count buildings separately from entrances and route signs; don't count every prop or duplicate. Explicitly record all unresolved rows and streaming gaps. Resolve earlier receipts against actual successor. Publish sanitized register/receipt, not private actor inventory or personal inscriptions.
3. Import and place the 12 approved assets using PR43's own measured-only fitting scripts. Do not regenerate the 12. For other entries, only create a new asset after confirming an actual missing sign or inadequate old sign. Preserve adequate signs and existing fascia, routes and interiors. Return measured remaining count and native screenshot references to design owner. Fit original source-designed additions in scoped batches, no duplicate or blanket lighting.
4. Dot owns routine native fit, compile, lighting verification, performance, screenshots, test and deployment. Preserve existing map/shortcut and all active development; no native activation on this source merge. Record native receipt and publish before completion. This handoff does **not** claim finished signage assets beyond PR43, approval of proposed new designs, or readiness to deploy untested content.

Unresolved coverage list in JSON is mandatory; survey tool includes unfiltered inventory so unmatched labels cannot silently disappear. Exact counts and actual sign gaps require private map inspection.

Survey environment variables: `EBM_WORLD_SIGN_PROJECT` (authorised copy absolute path), `EBM_WORLD_SIGN_MAP` (exact loaded /Game package), `EBM_WORLD_SIGN_REPORT` (fresh private absolute JSON). Run outside PIE on a clean copy. Native UE API execution and full coverage are not verified from this source-only audit. The survey requires all available actor/component records; if an API fails, stop and adapt locally rather than skipping the affected objects.

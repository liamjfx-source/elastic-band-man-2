# Elastic Band Man V2 — developer instructions

Owner direction, 22 December 2026. Applies to every contributor and every task.

## Mandatory GitHub delivery

- Start by reading the current owner-approved Game Plan and live task register through authorized access. Confirm ownership, dependencies, branch and scope before edits.
- All meaningful development must be tracked remotely in this repository: code, Unreal maps/world edits, editor generators, assets and asset intake, animations, settings, tests, documentation, experiments and fixes. Push scoped commits at meaningful checkpoints and before handover; open or update a pull request. No local-only finished work.
- Each PR must identify its task, exact commit, affected level and file paths, dependencies, versioned asset manifest, reproduction/build/import instructions, tests or failure evidence, known limitations and rollback point. Update the live register with the verified remote branch, commit and PR. A failed upload is BLOCKED, not DONE; an uploaded candidate awaiting review is REVIEW.
- Commit all redistributable project sources and content. Use Git LFS for appropriate eligible large files within approved quotas. Licensed or private binaries and masters belong in access-controlled GitHub storage when the license permits; otherwise use approved private storage and commit a versioned manifest with exact file identifiers, hashes and authorized rebuild/import instructions. Do not publicly redistribute restricted Fab/Marketplace content or private masters, credentials, personal data or private URLs. Do not commit caches, Intermediate, DerivedDataCache, unnecessary generated build outputs or unsanitized logs. Publish approved packages as versioned release artifacts where appropriate.
- No direct main pushes, unreviewed merges, unapproved storage spending or visibility changes. Verify remote delivery and reproducibility before declaring completion. Review source and native evidence before promoting any candidate.
- Reconcile all existing local-only native changes since the last integrated baseline; never overwrite a newer working local build or erase an earlier tested rollback. Identify the actual native project and level before editing. Do not run conflicting simultaneous Editor sessions.

## World and design

- The earlier fixed concept-map layouts (including Option D and preset grid/join coordinates) are retired as requirements. Preserve the existing Unreal world and expand the real terrain organically; derive the atlas from actual built geography. No replacement with a template or forced return to the old Woodland map.
- Retain the original elastic-band character, its master assets, the native starter gameplay loop and useful existing world work. Build distinctive friendly and hostile areas and additional regions incrementally, surveying terrain, roads, seams and collision before promotion.
- The owner-approved current Game Plan governs scope and priorities. Do not invent changes to core mechanics, tuning or art approvals. Actively involve the owner in asset selection, visual approvals and meaningful native playtests.
- V2 is native Unreal Engine, not a sequel or browser port. Keep V1 untouched. Windows first; mobile follows with actual device testing. A screenshot, portable test, fixture, successful compile, full manual route and packaged release are different levels of evidence. Never claim completion from a weaker test.

## Immediate priority

Consolidate the current expanded native world and publish the outstanding backlog safely. Complete genuine elastic character animation, core movement and controls, tutorial, inventory/skills, combat/recovery and save/reload on one tested build before treating the larger landscape as a release.

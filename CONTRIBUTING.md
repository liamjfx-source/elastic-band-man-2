# EB2 development and GitHub handoff

GitHub delivery is required for every EB2 development task. A Windows-only change or an entry in the developer log is not a completed handoff.

1. Work on a task branch in this repository and push incremental commits. Preserve the existing change review and promotion process; don't commit directly to `main`.
2. Open a pull request against `main`. Include the reproducible source and editor generators, tests, build instructions, and an asset/dependency manifest. For work that is not implementation-ready, use a draft PR and clearly mark the status.
3. Verify the pushed commit and PR. Record their links, the intended test entry point, what passed, and what remains unverified in the shared developer register. Merge to `main` after the required review and verification, then record the merged SHA.
4. This repository is public. Do not commit private character masters, restricted or unlicensed third-party assets, locally imported packs, credentials, or bulky local build output. Keep those in approved private storage where permitted. The GitHub manifest must identify the dependency and give approved collaborators a reproducible acquisition or generation route. Do not include internal storage links or private data in the public manifest. Do not mark a build reproducible while an unresolved dependency remains.
5. For a playable handoff, distinguish a local preview from a release. Record the build/commit identifier, map and launch instructions, and verification status. If distribution is allowed, attach or reference the approved build through the appropriate release process. A source push is not a game publication.

For pre-policy local work, start with a catch-up branch and a manifest of what is on Windows versus what can be reproduced from GitHub. Leave protected assets, prior builds and existing branches intact.

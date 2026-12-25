# Meridian dressed native preview P02

Source-only integration snapshot, 2026-12-25. User requested full futuristic-city dressing with Astra help; Astra #190 at dd4bb727df18e73991c33a881bf2a91606f09eee was explicitly acknowledged for Dot integration.

## Reproducible inputs
- #104 3843b8a736fe376f4d3a74446e413ceb8fd020ef as read-only original M02 source. Pinned geometry source and atlas witness are retained in Tools/Meridian and Art/Meridian.
- #108 560f003e4d82fcb4c70fc83eaf3855e14ba1b85b, #160 af8f63f7483e6599905d79681845d9ae6f37db9c, #163 219f2b826ba4b1790313f6763292d57d44b0bca2, #173 8bfa8ed90862b3405377bead1d9d77a6498c5c4d (only decorative Pulse columns; no runtime service), #190 as above.
- Tools/MeridianFuture is the consolidated exact native P02 authoring root. Use the pinned #104 checkout, original native M02 manifest, and a fresh output directory: `python Tools/MeridianFuture/bake.py M02_ROOT ORIGINAL_PACK/manifest.json NEW_PACK P02 --cloud-walk --night-glass glide --pulse-stops --reduced`. Use the installer in the same directory and the original #108 lighting module. No parent overwrite. P02 shortens only the new child path by removing /TerrainTie/ to avoid UE's 260-character package limit.
- Native map and generated assets are private/local binary dependencies, not part of this source repository. Parent SHA 3356d55ead3f666fedbb51e9ed48206d3c673f15cfe2f581a8c168b193bf01af. Pack SHA fe981f019187794bd721e55fd56db8a4ab48e711b55667803d1a61411e6c20f2. Child SHA 95fc9fb18916e72cb8ef7ee96a0b428dc397307cb84ac101ba0d11ec67a5c102.

## Native preliminary evidence
125/125 native compile completed for original lighting; 963 mesh groups, 4,492,362 triangles, 964 new actors, 112 replaced in child, 8,082 light mounts; 1,271/1,271 doorway capsule sweeps and all six named shops; 2,537/2,538 helix ground probes, 2,536/2,536 adjacent links and 790/790 raised garden probes; Zermatt 8/8 static checks. Three native gallery screenshots delivered. Actual player movement first attempt blocked by first-run colour selection; opt-in witness revised. This is **not yet a live deployment**, and shop services, traffic, air transport, Pulse interaction and unverified upper route teleport remain disabled. No live save changes. Final shared-world index and walking verification still required.

## Opt-in witness
The isolated native QA uses Source/ElasticBandManV2/MeridianFuture/FutureNativeQA.inl and FutureGalleryPhotos.inl. In the provisional #104 native map runtime, add the lighting header near other includes, include FutureNativeQA.inl above PreviewMeridianPhotos, and call VerifyMeridianFuture(World) only under EBMFutureQA from VerifyStaticPreview, after local Zermatt setup. Run with EBMZermattStaticSmoke and EBMFutureQA in an isolated copy only. Do not include these flags in any player launcher. The geometry guide is the pack-generated future guide, kept outside the public repo. 

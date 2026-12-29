BEGIN;
GRANT SELECT,INSERT,UPDATE,DELETE ON ebm.tag_queue TO ebm_world;
GRANT SELECT,INSERT,UPDATE(state,expires) ON ebm.bout TO ebm_world;
GRANT SELECT,INSERT,UPDATE(accepted,ready) ON ebm.contestant TO ebm_world;
GRANT SELECT,INSERT,UPDATE(red_score,blue_score,winner) ON ebm.heat TO ebm_world;
GRANT SELECT,INSERT,UPDATE(paid) ON ebm.tag_result TO ebm_world;
GRANT SELECT,INSERT,UPDATE(points) ON ebm.rating TO ebm_world;
COMMIT;

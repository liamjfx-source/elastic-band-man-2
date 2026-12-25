-- Future private role only. No game or client database access.
BEGIN;
GRANT SELECT,INSERT,UPDATE ON ebm.encounter,ebm.shot_clock,ebm.contribution,
    ebm.boss_record,ebm.boss_drop TO ebm_world;
COMMIT;

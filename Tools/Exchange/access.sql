BEGIN;
GRANT SELECT,INSERT,UPDATE(buyer,sold,returned) ON ebm.listing TO ebm_world;
GRANT SELECT,INSERT,DELETE,UPDATE(id,expires) ON ebm.quote TO ebm_world;
GRANT SELECT,INSERT,UPDATE(status,expires,terms,left_offer,right_offer,
    read_a,read_b,final_a,final_b,settled) ON ebm.deal TO ebm_world;
COMMIT;

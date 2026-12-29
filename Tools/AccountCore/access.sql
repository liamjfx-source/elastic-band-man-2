-- Run only after provisioners have created distinct NOLOGIN group roles.
-- Private repository services receive membership. No player, UE client or
-- browser receives these roles. Keep role creation outside source control.
BEGIN;
GRANT USAGE ON SCHEMA ebm TO ebm_policy,ebm_identity,ebm_world;
GRANT SELECT,INSERT,UPDATE ON ebm.account TO ebm_policy;
GRANT SELECT(player),DELETE ON ebm.session TO ebm_policy;
-- PostgreSQL FOR UPDATE requires update privilege on at least one column.
GRANT SELECT,UPDATE(updated_at) ON ebm.account TO ebm_identity;
GRANT SELECT(player,until_at,caps),UPDATE(updated_at) ON ebm.account TO ebm_world;
GRANT SELECT,INSERT,UPDATE(changed_at) ON ebm.hero TO ebm_identity;
GRANT SELECT,INSERT,UPDATE,DELETE ON ebm.session TO ebm_identity;
GRANT SELECT,INSERT,DELETE ON ebm.used_grant TO ebm_identity;
GRANT SELECT,UPDATE(expires) ON ebm.session TO ebm_world;
GRANT SELECT,UPDATE(body,revision,changed_at) ON ebm.hero TO ebm_world;
GRANT SELECT,INSERT ON ebm.receipt TO ebm_world;
GRANT INSERT ON ebm.history TO ebm_world;
COMMIT;

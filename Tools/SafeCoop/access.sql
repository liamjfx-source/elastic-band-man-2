-- Run as migration owner. No raw client, direct moderator login or UE
-- database credentials. These roles are separate service group roles.
BEGIN;
GRANT SELECT(decision) ON ebm.account TO ebm_world;
GRANT SELECT,INSERT,DELETE ON ebm.shield,ebm.friendship,ebm.member TO ebm_world;
GRANT SELECT,INSERT,UPDATE,DELETE ON ebm.friend_pass,ebm.friend_request,
    ebm.room,ebm.invitation,ebm.cooldown,ebm.board_choice TO ebm_world;
GRANT SELECT,INSERT ON ebm.signal TO ebm_world;
GRANT SELECT ON ebm.present TO ebm_world;
GRANT EXECUTE ON FUNCTION ebm.skill_level(bigint) TO ebm_world;
GRANT INSERT,SELECT(reporter,subject,resolved) ON ebm.report TO ebm_world;
GRANT USAGE ON SCHEMA ebm TO ebm_review,ebm_decay;
GRANT SELECT,UPDATE(resolved) ON ebm.report TO ebm_review;
GRANT SELECT,UPDATE,DELETE ON ebm.friend_pass,ebm.friend_request,ebm.invitation,
    ebm.room,ebm.signal,ebm.cooldown TO ebm_decay;
COMMIT;

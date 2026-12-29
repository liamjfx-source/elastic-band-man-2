-- Operator-maintained bounded expiry batch. Never removes a report,
-- relationship, profile, entitlement, block, receipt or gameplay ledger.
BEGIN;
DELETE FROM ebm.signal WHERE id IN (SELECT id FROM ebm.signal
    WHERE sent<clock_timestamp()-interval '2 minutes' ORDER BY sent LIMIT 500 FOR UPDATE SKIP LOCKED);
DELETE FROM ebm.friend_pass WHERE owner IN (SELECT owner FROM ebm.friend_pass
    WHERE expires<=clock_timestamp() LIMIT 250 FOR UPDATE SKIP LOCKED);
DELETE FROM ebm.friend_request WHERE (sender,recipient) IN
    (SELECT sender,recipient FROM ebm.friend_request WHERE expires<=clock_timestamp()
     LIMIT 250 FOR UPDATE SKIP LOCKED);
DELETE FROM ebm.invitation WHERE (room,guest) IN
    (SELECT room,guest FROM ebm.invitation WHERE expires<=clock_timestamp()
     LIMIT 250 FOR UPDATE SKIP LOCKED);
DELETE FROM ebm.cooldown WHERE (player,feature) IN
    (SELECT player,feature FROM ebm.cooldown WHERE next_time<=clock_timestamp()
     LIMIT 250 FOR UPDATE SKIP LOCKED);
DELETE FROM ebm.room WHERE id IN
    (SELECT id FROM ebm.room WHERE expires<=clock_timestamp() LIMIT 50 FOR UPDATE SKIP LOCKED);
COMMIT;

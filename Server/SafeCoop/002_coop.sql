-- Requires 001_accounts.sql on an isolated server. Each room belongs
-- to a commissioned simulation pool in this database's environment.
BEGIN;
CREATE TABLE ebm.shield (
    actor uuid REFERENCES ebm.hero ON DELETE CASCADE,
    peer uuid REFERENCES ebm.hero ON DELETE CASCADE,
    PRIMARY KEY(actor,peer), CHECK(actor<>peer)
);
CREATE INDEX shield_peer ON ebm.shield(peer);
CREATE TABLE ebm.friend_pass (
    owner uuid PRIMARY KEY REFERENCES ebm.hero ON DELETE CASCADE,
    sid uuid UNIQUE NOT NULL REFERENCES ebm.session(sid) ON DELETE CASCADE,
    lookup bytea UNIQUE NOT NULL CHECK(octet_length(lookup)=32),
    expires timestamptz NOT NULL
);
CREATE TABLE ebm.friend_request (
    sender uuid REFERENCES ebm.hero ON DELETE CASCADE,
    recipient uuid REFERENCES ebm.hero ON DELETE CASCADE,
    expires timestamptz NOT NULL,
    PRIMARY KEY(sender,recipient), CHECK(sender<>recipient)
);
CREATE INDEX friend_inbox ON ebm.friend_request(recipient);
CREATE TABLE ebm.friendship (
    a uuid REFERENCES ebm.hero ON DELETE CASCADE,
    b uuid REFERENCES ebm.hero ON DELETE CASCADE,
    PRIMARY KEY(a,b), CHECK(a<b)
);
CREATE INDEX friends_by_b ON ebm.friendship(b);
CREATE TABLE ebm.room (
    id uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    pool varchar(80) NOT NULL,
    owner_sid uuid UNIQUE REFERENCES ebm.session(sid) ON DELETE CASCADE,
    expires timestamptz NOT NULL
);
CREATE INDEX open_rooms ON ebm.room(pool,expires) WHERE owner_sid IS NULL;
CREATE TABLE ebm.member (
    player uuid PRIMARY KEY REFERENCES ebm.hero ON DELETE CASCADE,
    sid uuid UNIQUE NOT NULL REFERENCES ebm.session(sid) ON DELETE CASCADE,
    room uuid NOT NULL REFERENCES ebm.room ON DELETE CASCADE,
    joined timestamptz NOT NULL DEFAULT clock_timestamp()
);
CREATE INDEX members_by_room ON ebm.member(room);
CREATE TABLE ebm.invitation (
    room uuid REFERENCES ebm.room ON DELETE CASCADE,
    guest uuid REFERENCES ebm.hero ON DELETE CASCADE,
    expires timestamptz NOT NULL,
    PRIMARY KEY(room,guest)
);
CREATE INDEX guest_inbox ON ebm.invitation(guest);
CREATE TABLE ebm.signal (
    id uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    room uuid NOT NULL REFERENCES ebm.room ON DELETE CASCADE,
    sender uuid NOT NULL REFERENCES ebm.hero ON DELETE CASCADE,
    phrase smallint NOT NULL CHECK(phrase BETWEEN 1 AND 8),
    sent timestamptz NOT NULL DEFAULT clock_timestamp()
);
CREATE INDEX signal_history ON ebm.signal(room,sent);
CREATE TABLE ebm.cooldown (
    player uuid REFERENCES ebm.hero ON DELETE CASCADE,
    feature varchar(32) NOT NULL,
    next_time timestamptz NOT NULL,
    PRIMARY KEY(player,feature)
);
CREATE TABLE ebm.report (
    id uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    reporter uuid REFERENCES ebm.hero ON DELETE SET NULL,
    subject uuid REFERENCES ebm.hero ON DELETE SET NULL,
    room uuid,
    reason text NOT NULL CHECK(reason IN ('unkind','unsafe','spam','cheating')),
    signals jsonb NOT NULL DEFAULT '[]',
    made timestamptz NOT NULL DEFAULT clock_timestamp(),
    resolved timestamptz
);
CREATE INDEX report_queue ON ebm.report(made) WHERE resolved IS NULL;
CREATE TABLE ebm.board_choice (
    player uuid PRIMARY KEY REFERENCES ebm.hero ON DELETE CASCADE,
    decision bigint NOT NULL
);

CREATE VIEW ebm.present AS
SELECT m.*, r.owner_sid, r.pool, h.label, h.body->'palette' AS palette, a.caps
FROM ebm.member m JOIN ebm.room r ON r.id=m.room
JOIN ebm.session s ON s.sid=m.sid AND s.player=m.player
JOIN ebm.account a ON a.player=m.player JOIN ebm.hero h ON h.player=m.player
WHERE r.expires>clock_timestamp() AND s.expires>clock_timestamp() AND a.until_at>clock_timestamp()
AND a.caps @> ARRAY['cloud','coop']::text[]
AND ((r.owner_sid IS NULL AND 'public_world'=ANY(a.caps)) OR
     (r.owner_sid IS NOT NULL AND 'friends'=ANY(a.caps) AND EXISTS (
        SELECT 1 FROM ebm.session owner JOIN ebm.account parent ON owner.player=parent.player
        JOIN ebm.member seat ON seat.sid=owner.sid AND seat.player=owner.player AND seat.room=m.room
        WHERE owner.sid=r.owner_sid AND owner.expires>clock_timestamp()
        AND parent.until_at>clock_timestamp() AND parent.caps @> ARRAY['cloud','coop','friends']::text[]
        AND (owner.player=m.player OR EXISTS (
            SELECT 1 FROM ebm.friendship f WHERE f.a=least(owner.player,m.player)
            AND f.b=greatest(owner.player,m.player))))));

-- Inverse of EBMProgression's integer interpolation, including the floor
-- inside RequiredXp. Level one is zero XP, level 1000 is 3,600,000.
CREATE FUNCTION ebm.skill_level(amount bigint) RETURNS integer
LANGUAGE sql IMMUTABLE STRICT PARALLEL SAFE AS $$
    SELECT CASE WHEN amount=3600000 THEN 1000 ELSE (
        SELECT (lo+((amount-x+1)*(hi-lo)-1)/(y-x))::integer
        FROM (VALUES (1,10,0,1200),(10,25,1200,4500),(25,50,4500,12000),
            (50,100,12000,36000),(100,250,36000,180000),(250,500,180000,720000),
            (500,750,720000,1800000),(750,1000,1800000,3600000)) AS curve(lo,hi,x,y)
        WHERE amount>=x AND amount<y) END
$$;
REVOKE ALL ON FUNCTION ebm.skill_level(bigint) FROM PUBLIC;
REVOKE ALL ON ALL TABLES IN SCHEMA ebm FROM PUBLIC;
COMMIT;

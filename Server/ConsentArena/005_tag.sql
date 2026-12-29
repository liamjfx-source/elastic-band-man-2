BEGIN;
CREATE TABLE ebm.tag_queue (
    player uuid PRIMARY KEY REFERENCES ebm.hero ON DELETE CASCADE,
    sid uuid UNIQUE NOT NULL REFERENCES ebm.member(sid) ON DELETE CASCADE,
    mode text NOT NULL CHECK(mode IN ('ranked','pairs','cup')),
    style text NOT NULL CHECK(style IN ('equal','open')),
    queued timestamptz NOT NULL DEFAULT clock_timestamp(),
    expires timestamptz NOT NULL,
    CHECK(mode<>'ranked' OR style='equal')
);
CREATE TABLE ebm.bout (
    id uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    room uuid REFERENCES ebm.room ON DELETE SET NULL,
    court varchar(80) NOT NULL,
    mode text NOT NULL CHECK(mode IN ('duel','ranked','pairs','cup')),
    style text NOT NULL CHECK(style IN ('equal','open')),
    state text NOT NULL DEFAULT 'invited' CHECK(state IN ('invited','live','finished','void')),
    created timestamptz NOT NULL DEFAULT clock_timestamp(),
    expires timestamptz NOT NULL,
    CHECK(mode<>'ranked' OR style='equal')
);
CREATE INDEX current_bouts ON ebm.bout(room,expires) WHERE state IN ('invited','live');
CREATE UNIQUE INDEX one_court ON ebm.bout(room,court) WHERE state='live';
CREATE TABLE ebm.contestant (
    bout uuid REFERENCES ebm.bout,
    player uuid REFERENCES ebm.hero ON DELETE CASCADE,
    sid uuid REFERENCES ebm.member(sid) ON DELETE SET NULL,
    seat smallint NOT NULL CHECK(seat BETWEEN 0 AND 3),
    accepted boolean NOT NULL DEFAULT false,
    ready timestamptz,
    PRIMARY KEY(bout,player), UNIQUE(bout,seat)
);
CREATE INDEX player_bouts ON ebm.contestant(player);
CREATE TABLE ebm.heat (
    id uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    bout uuid NOT NULL REFERENCES ebm.bout,
    stage smallint NOT NULL CHECK(stage BETWEEN 1 AND 3),
    red smallint[] NOT NULL,
    blue smallint[] NOT NULL,
    red_score integer NOT NULL DEFAULT 0 CHECK(red_score>=0),
    blue_score integer NOT NULL DEFAULT 0 CHECK(blue_score>=0),
    opens timestamptz NOT NULL,
    winner smallint[],
    UNIQUE(bout,stage), CHECK(NOT (red && blue))
);
CREATE TABLE ebm.tag_result (
    player uuid REFERENCES ebm.hero ON DELETE CASCADE,
    bout uuid REFERENCES ebm.bout,
    won boolean NOT NULL,
    rating_delta smallint NOT NULL,
    trophy boolean NOT NULL,
    prize integer NOT NULL CHECK(prize BETWEEN 0 AND 30),
    at_time timestamptz NOT NULL DEFAULT clock_timestamp(),
    paid timestamptz,
    PRIMARY KEY(player,bout)
);
CREATE TABLE ebm.rating (
    player uuid PRIMARY KEY REFERENCES ebm.hero ON DELETE CASCADE,
    points integer NOT NULL DEFAULT 1000 CHECK(points>=0)
);
REVOKE ALL ON ALL TABLES IN SCHEMA ebm FROM PUBLIC;
COMMIT;

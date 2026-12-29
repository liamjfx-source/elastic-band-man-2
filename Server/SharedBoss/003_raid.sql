BEGIN;
CREATE TABLE ebm.encounter (
    life uuid PRIMARY KEY,
    room uuid REFERENCES ebm.room ON DELETE SET NULL,
    spawn varchar(80) NOT NULL,
    boss varchar(32) NOT NULL,
    hp integer NOT NULL CHECK (hp>=0),
    started timestamptz NOT NULL DEFAULT clock_timestamp(),
    defeated timestamptz,
    retired timestamptz,
    CHECK ((hp=0)=(defeated IS NOT NULL)),
    CHECK (defeated IS NULL OR retired IS NULL)
);
CREATE UNIQUE INDEX one_spawn ON ebm.encounter(room,spawn) WHERE hp>0 AND retired IS NULL;
CREATE TABLE ebm.contribution (
    life uuid REFERENCES ebm.encounter,
    player uuid REFERENCES ebm.hero ON DELETE CASCADE,
    applied integer NOT NULL CHECK(applied>0),
    PRIMARY KEY(life,player)
);
CREATE TABLE ebm.boss_record (
    player uuid REFERENCES ebm.hero ON DELETE CASCADE,
    boss varchar(32) NOT NULL,
    wins bigint NOT NULL CHECK(wins>0),
    finds bigint NOT NULL CHECK(finds BETWEEN 0 AND wins),
    dry integer NOT NULL CHECK(dry BETWEEN 0 AND 7),
    PRIMARY KEY(player,boss)
);
CREATE TABLE ebm.boss_drop (
    player uuid REFERENCES ebm.hero ON DELETE CASCADE,
    life uuid REFERENCES ebm.encounter,
    boss varchar(32) NOT NULL,
    pounds integer NOT NULL CHECK(pounds>0),
    rare boolean NOT NULL,
    created timestamptz NOT NULL DEFAULT clock_timestamp(),
    delivered timestamptz,
    PRIMARY KEY(player,life)
);
CREATE INDEX pending_boss ON ebm.boss_drop(player,created) WHERE delivered IS NULL;
CREATE TABLE ebm.shot_clock (
    player uuid PRIMARY KEY REFERENCES ebm.hero ON DELETE CASCADE,
    ready timestamptz NOT NULL
);
REVOKE ALL ON ALL TABLES IN SCHEMA ebm FROM PUBLIC;
COMMIT;

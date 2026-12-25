-- V2-030A. New, private PostgreSQL 16+ database per environment.
-- Run once as the schema owner. No grants to a game process or to PUBLIC.
BEGIN;
CREATE SCHEMA ebm;
REVOKE ALL ON SCHEMA ebm FROM PUBLIC;
CREATE TABLE ebm.account (
    subject_key bytea PRIMARY KEY CHECK (octet_length(subject_key)=32),
    player uuid UNIQUE NOT NULL DEFAULT gen_random_uuid(),
    decision bigint NOT NULL CHECK (decision>0),
    until_at timestamptz NOT NULL,
    caps text[] NOT NULL DEFAULT '{}',
    updated_at timestamptz NOT NULL DEFAULT clock_timestamp(),
    CHECK (array_position(caps,NULL) IS NULL AND caps <@
      ARRAY['cloud','coop','public_world','friends','phrases','board','exchange','duel','arena']::text[])
);
CREATE TABLE ebm.hero (
    player uuid PRIMARY KEY REFERENCES ebm.account(player) ON DELETE CASCADE,
    label varchar(24) UNIQUE NOT NULL,
    revision bigint NOT NULL DEFAULT 0 CHECK (revision>=0),
    body jsonb NOT NULL CHECK (jsonb_typeof(body)='object' AND body ? 'format'),
    changed_at timestamptz NOT NULL DEFAULT clock_timestamp()
);
CREATE TABLE ebm.session (
    token_key bytea PRIMARY KEY CHECK (octet_length(token_key)=32),
    player uuid NOT NULL UNIQUE REFERENCES ebm.hero ON DELETE CASCADE,
    sid uuid NOT NULL UNIQUE DEFAULT gen_random_uuid(),
    expires timestamptz NOT NULL
);
CREATE INDEX session_expiry ON ebm.session (expires);
CREATE TABLE ebm.used_grant (
    grant_key bytea PRIMARY KEY CHECK (octet_length(grant_key)=32),
    expires timestamptz NOT NULL
);
CREATE INDEX grant_expiry ON ebm.used_grant (expires);

-- Only small, service-defined responses may be saved for retry. No bearer
-- tokens, platform or policy assertions, position trails or display text.
CREATE TABLE ebm.receipt (
    owner uuid NOT NULL REFERENCES ebm.hero ON DELETE CASCADE,
    origin text NOT NULL CHECK (origin IN ('client','world','scheduler')),
    event uuid NOT NULL,
    operation varchar(60) NOT NULL,
    request_key bytea NOT NULL CHECK (octet_length(request_key)=32),
    outcome jsonb NOT NULL CHECK (jsonb_typeof(outcome)='object'),
    at_time timestamptz NOT NULL DEFAULT clock_timestamp(),
    PRIMARY KEY(owner,origin,event)
);
CREATE TABLE ebm.history (
    player uuid NOT NULL REFERENCES ebm.hero ON DELETE CASCADE,
    revision bigint NOT NULL CHECK (revision>0),
    event uuid NOT NULL,
    operation varchar(60) NOT NULL,
    pounds_before integer NOT NULL CHECK (pounds_before>=0),
    pounds_after integer NOT NULL CHECK (pounds_after>=0),
    at_time timestamptz NOT NULL DEFAULT clock_timestamp(),
    PRIMARY KEY(player,revision)
);
REVOKE ALL ON ALL TABLES IN SCHEMA ebm FROM PUBLIC;
COMMIT;

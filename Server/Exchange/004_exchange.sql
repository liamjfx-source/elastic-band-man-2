BEGIN;
-- A listed stack lives in this table until exactly one transfer or return.
-- Never expire by deleting rows. Keep this ledger across deployments.
CREATE TABLE ebm.listing (
    id uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    seller uuid NOT NULL REFERENCES ebm.hero,
    decision bigint NOT NULL,
    item varchar(80) NOT NULL,
    units integer NOT NULL CHECK(units>0),
    price integer NOT NULL CHECK(price>0),
    posted timestamptz NOT NULL DEFAULT clock_timestamp(),
    expires timestamptz NOT NULL,
    buyer uuid REFERENCES ebm.hero,
    sold timestamptz,
    returned timestamptz,
    CHECK(buyer IS NULL OR buyer<>seller),
    CHECK((buyer IS NULL)=(sold IS NULL)),
    CHECK(sold IS NULL OR returned IS NULL)
);
CREATE INDEX live_listings ON ebm.listing(item,price,posted)
    WHERE returned IS NULL AND sold IS NULL;
CREATE INDEX my_listings ON ebm.listing(seller,posted);
CREATE TABLE ebm.quote (
    id uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    listing uuid NOT NULL REFERENCES ebm.listing,
    sid uuid NOT NULL REFERENCES ebm.session(sid) ON DELETE CASCADE,
    expires timestamptz NOT NULL,
    UNIQUE(listing,sid)
);
CREATE TABLE ebm.deal (
    id uuid PRIMARY KEY DEFAULT gen_random_uuid(),
    room uuid REFERENCES ebm.room ON DELETE SET NULL,
    a uuid NOT NULL REFERENCES ebm.hero,
    b uuid NOT NULL REFERENCES ebm.hero,
    sid_a uuid REFERENCES ebm.member(sid) ON DELETE SET NULL,
    sid_b uuid REFERENCES ebm.member(sid) ON DELETE SET NULL,
    link_a uuid,
    link_b uuid,
    FOREIGN KEY(link_a,link_b) REFERENCES ebm.friendship(a,b) ON DELETE SET NULL,
    invited timestamptz NOT NULL DEFAULT clock_timestamp(),
    expires timestamptz NOT NULL,
    status text NOT NULL DEFAULT 'invited' CHECK(status IN ('invited','open','done','cancelled')),
    terms bigint NOT NULL DEFAULT 1 CHECK (terms>0),
    left_offer jsonb NOT NULL DEFAULT '{"goods":{},"pounds":0}',
    right_offer jsonb NOT NULL DEFAULT '{"goods":{},"pounds":0}',
    read_a boolean NOT NULL DEFAULT false,
    read_b boolean NOT NULL DEFAULT false,
    final_a boolean NOT NULL DEFAULT false,
    final_b boolean NOT NULL DEFAULT false,
    settled timestamptz,
    CHECK(a<>b), CHECK((status='done')=(settled IS NOT NULL)),
    CHECK((NOT final_a AND NOT final_b) OR (read_a AND read_b)),
    CHECK(status<>'done' OR (final_a AND final_b))
);
CREATE INDEX deals_a ON ebm.deal(a,status);
CREATE INDEX deals_b ON ebm.deal(b,status);
REVOKE ALL ON ALL TABLES IN SCHEMA ebm FROM PUBLIC;
COMMIT;

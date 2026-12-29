from Server.AccountCore.state import count, require
from Server.SafeCoop.access import blocked, limit
from .common import Catalogue, identifier


class Market:
    def __init__(self, catalogue: Catalogue):
        self.catalogue = catalogue
        self.store = catalogue.store

    def list_stack(self, token, event, version, item, quantity, total):
        terms = self.catalogue.listing(item, quantity, total)

        def apply(u, h):
            limit(u, h.player, "list_stack", 3)
            h.take(item, quantity)
            row = u.db.execute("""
                INSERT INTO ebm.listing(seller,decision,item,units,price,expires)
                SELECT player,decision,%s,%s,%s,clock_timestamp()+interval '24 hours'
                FROM ebm.account WHERE player=%s RETURNING id
            """, (item, quantity, total, h.player)).fetchone()
            require(row)
            return {"listing": str(row["id"]), **terms}
        return self.store.change(token, event, version, "market.list", terms, apply, "exchange")

    def mine(self, token, page=0):
        count(page, 0, 9999)

        def read(u, h):
            # A lapsed policy can always reclaim unspent escrow after
            # returning to a valid account, even without Exchange access.
            rows = u.db.execute("""
                SELECT l.*, (l.decision=a.decision AND l.expires>clock_timestamp()
                    AND 'exchange'=ANY(a.caps)) AS eligible FROM ebm.listing l
                JOIN ebm.account a ON l.seller=a.player WHERE l.seller=%s
                AND l.returned IS NULL AND l.sold IS NULL ORDER BY l.posted,l.id LIMIT 25 OFFSET %s
            """, (h.player, page * 25)).fetchall()
            return [{"listing": str(r["id"]), "item": r["item"], "quantity": r["units"],
                     "total_pounds": r["price"],
                     "active": r["eligible"] and r["item"] in self.catalogue.values} for r in rows]
        return self.store.view(token, read)

    def history(self, token, page=0):
        count(page, 0, 9999)

        def read(u, h):
            rows = u.db.execute("""
                SELECT id,item,units,price,seller=%s AS outgoing,returned IS NOT NULL AS reclaimed
                FROM ebm.listing WHERE %s IN (seller,buyer) AND (returned IS NOT NULL OR sold IS NOT NULL)
                ORDER BY coalesce(sold,returned) DESC,id LIMIT 25 OFFSET %s
            """, (h.player, h.player, page * 25)).fetchall()
            return [{"listing": str(r["id"]), "item": r["item"], "quantity": r["units"],
                     "pounds": 0 if r["reclaimed"] else r["price"],
                     "action": "returned" if r["reclaimed"] else "sold" if r["outgoing"] else "bought"}
                    for r in rows]
        return self.store.view(token, read)

    def withdraw(self, token, event, version, listing):
        identifier(listing)

        def apply(u, h):
            row = u.db.execute("""
                UPDATE ebm.listing SET returned=clock_timestamp()
                WHERE id=%s AND seller=%s AND sold IS NULL AND returned IS NULL RETURNING item,units
            """, (listing, h.player)).fetchone()
            require(row, "already_closed")
            h.give(row["item"], row["units"])
            return {"returned": row["item"], "quantity": row["units"]}
        return self.store.change(token, event, version, "market.withdraw", [str(listing)], apply)

    def browse(self, token, item, page=0):
        self.catalogue.product(item)
        count(page, 0, 9999)

        def read(u, h):
            rows = u.db.execute("""
                SELECT l.id,l.units,l.price FROM ebm.listing l JOIN ebm.account a ON a.player=l.seller
                WHERE l.item=%s AND l.seller<>%s AND l.sold IS NULL AND l.returned IS NULL
                AND l.expires>clock_timestamp() AND l.decision=a.decision AND a.until_at>clock_timestamp()
                AND a.caps @> ARRAY['cloud','exchange']::text[]
                AND l.price BETWEEN l.units::bigint*%s AND l.units::bigint*%s
                AND NOT EXISTS(SELECT 1 FROM ebm.shield s WHERE
                    (s.actor=l.seller AND s.peer=%s) OR (s.actor=%s AND s.peer=l.seller))
                ORDER BY l.price::numeric/l.units,l.price,l.posted,l.id LIMIT 25 OFFSET %s
            """, (item, h.player, self.catalogue.values[item], 3 * self.catalogue.values[item],
                  h.player, h.player, page * 25)).fetchall()
            return [{"listing": str(r["id"]), "item": item, "quantity": r["units"],
                     "total_pounds": r["price"]} for r in rows]
        return self.store.view(token, read, "exchange")

    def _open(self, u, h, listing):
        row = u.db.execute("""
            SELECT l.* FROM ebm.listing l JOIN ebm.account a ON l.seller=a.player
            WHERE l.id=%s AND l.seller<>%s AND l.sold IS NULL AND l.returned IS NULL
            AND l.decision=a.decision AND l.expires>clock_timestamp()
            AND a.until_at>clock_timestamp() AND a.caps @> ARRAY['cloud','exchange']::text[]
            FOR UPDATE OF l
        """, (listing, h.player)).fetchone()
        require(row and not blocked(u, h.player, row["seller"]), "listing_unavailable")
        self.catalogue.listing(row["item"], row["units"], row["price"])
        return row

    def review(self, token, event, version, listing):
        identifier(listing)

        def apply(u, h):
            row = self._open(u, h, listing)
            result = u.db.execute("""
                INSERT INTO ebm.quote(listing,sid,expires)
                VALUES(%s,%s,clock_timestamp()+interval '45 seconds')
                ON CONFLICT(listing,sid) DO UPDATE SET id=gen_random_uuid(),expires=EXCLUDED.expires
                RETURNING id
            """, (listing, u.sessions[h.player])).fetchone()
            return {"quote": str(result["id"]), "listing": str(listing), "item": row["item"],
                    "quantity": row["units"], "total_pounds": row["price"],
                    "balance": h.pounds, "can_afford": h.pounds >= row["price"]}
        return self.store.change(token, event, version, "market.review", [str(listing)], apply, "exchange")

    def purchase(self, token, event, version, listing, quote, item, quantity, total):
        identifier(listing)
        identifier(quote)
        terms = self.catalogue.listing(item, quantity, total)

        def apply(u, h):
            row = self._open(u, h, listing)
            require((row["item"], row["units"], row["price"]) == (item, quantity, total),
                    "quote_changed")
            seller = u.load(row["seller"], "exchange")
            valid = u.db.execute("""
                DELETE FROM ebm.quote WHERE listing=%s AND id=%s AND sid=%s
                AND expires>clock_timestamp() RETURNING id
            """, (listing, quote, u.sessions[h.player])).fetchone()
            require(valid, "review_again")
            h.pay(total)
            h.give(item, quantity)
            seller.earn(total)
            u.touch(seller)
            sold = u.db.execute("""
                UPDATE ebm.listing SET sold=clock_timestamp(),buyer=%s
                WHERE id=%s AND sold IS NULL AND returned IS NULL
                AND expires>clock_timestamp() RETURNING id
            """, (h.player, listing)).fetchone()
            require(sold, "listing_unavailable")
            return {"received": terms, "balance": h.pounds}
        return self.store.change(token, event, version, "market.buy",
                                 [str(listing), str(quote), terms], apply, "exchange")


"""Only permissioned public aliases and levels. No inventory or presence."""
from Server.AccountCore.state import count, require


class Rankings:
    def __init__(self, store):
        self._store = store

    def publish(self, token, event, version, enabled):
        require(type(enabled) is bool)

        def apply(u, h):
            if enabled:
                u.load(h.player, "board")
                u.db.execute("""
                    INSERT INTO ebm.board_choice(player,decision)
                    SELECT player,decision FROM ebm.account WHERE player=%s
                    ON CONFLICT(player) DO UPDATE SET decision=EXCLUDED.decision
                """, (h.player,))
            else:
                u.db.execute("DELETE FROM ebm.board_choice WHERE player=%s", (h.player,))
            return {"listed": enabled}
        return self._store.change(token, event, version, "rank.choice", [enabled], apply)

    def leaders(self, token, skill=0, page=0):
        # 0 is total and 1-6 the native skill order. Re-granting policy
        # does not resurrect a previously published score automatically.
        count(skill, 0, 6)
        count(page, 0, 9999)

        def read(u, h):
            rows = u.db.execute("""
                WITH entries AS (
                    SELECT p.player,p.label,sum(ebm.skill_level(n.xp::bigint)) AS score
                    FROM ebm.board_choice b JOIN ebm.hero p USING(player)
                    JOIN ebm.account a USING(player)
                    CROSS JOIN LATERAL jsonb_array_elements_text(p.body->'xp')
                        WITH ORDINALITY AS n(xp,idx)
                    WHERE a.decision=b.decision AND a.until_at>clock_timestamp()
                    AND a.caps @> ARRAY['cloud','board']::text[]
                    AND p.body->>'format'='1' AND (%s=0 OR n.idx=%s)
                    AND NOT EXISTS (SELECT 1 FROM ebm.shield s WHERE
                        (s.actor=p.player AND s.peer=%s) OR (s.actor=%s AND s.peer=p.player))
                    GROUP BY p.player,p.label HAVING count(*)=CASE WHEN %s=0 THEN 6 ELSE 1 END
                )
                SELECT player,label,score,rank() OVER(ORDER BY score DESC) AS place
                FROM entries WHERE score IS NOT NULL ORDER BY score DESC,label LIMIT 25 OFFSET %s
            """, (skill, skill, h.player, h.player, skill, page * 25)).fetchall()
            return [{"name": p["label"], "level": int(p["score"]), "place": p["place"],
                     "you": h.player == p["player"]} for p in rows]
        return self._store.view(token, read, "board")


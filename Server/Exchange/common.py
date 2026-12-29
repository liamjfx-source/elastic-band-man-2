"""Only plain, secured and spare stack units can be offered."""
from uuid import UUID
from Server.AccountCore.state import count, require

# Reference values are the workshop's shop sell prices in earned pounds.
# The launch catalogue must be reviewed as a server setting.
WOODLAND = {"Logs": 1, "Timber": 2, "Stone": 2, "Scrap metal": 2, "Healing bundle": 1}


def identifier(value):
    require(type(value) is UUID and value.int, "not_available")
    return value


class Catalogue:
    def __init__(self, store, values=None):
        self.store = store
        self.values = {name: count(n, 1) for name, n in (values or {}).items()}
        require(set(self.values) <= store.items, "bad_catalogue")

    def product(self, product):
        require(type(product) is str and product in self.values, "not_tradeable")
        return product

    def listing(self, product, units, price):
        base = self.values[self.product(product)] * count(units, 1)
        require(base <= count(price, 1) <= 3 * base, "check_total")
        return {"item": product, "quantity": units, "total_pounds": price}

    def offer(self, goods, pounds):
        require(type(goods) is dict and len(goods) <= 6, "split_the_offer")
        return {"goods": {self.product(k): count(n, 1) for k, n in goods.items()},
                "pounds": count(pounds)}

    def value(self, offer):
        return offer["pounds"] + sum(self.values[item] * n for item, n in offer["goods"].items())

    def fair(self, left, right):
        a, b = self.value(left), self.value(right)
        # Disallow a meaningless or circular leg that inflates a quote.
        return (min(a, b) > 0 and max(a, b) <= 3 * min(a, b)
                and not (left["pounds"] and right["pounds"])
                and not (set(left["goods"]) & set(right["goods"])))


def available(hero, offer):
    require(hero.pounds >= offer["pounds"], "insufficient_pounds")
    for item, units in offer["goods"].items():
        spare = hero.bag.get(item, 0) - list(hero.equipped.values()).count(item)
        require(spare >= units, "not_spare")


"""Reconcile the station-area reference against public geometry only."""
import argparse
from collections import Counter
from copy import deepcopy
import json
from pathlib import Path
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'Tools/Alpine'))
from findelbach import BUILDING, CONTEXT, LIFTS, STATION, layout, relief


def verify(height):
    data = json.loads(CONTEXT.read_bytes())
    points, rail, stop, label = layout(data)
    assert rail.shape[1] == 2 and np.isfinite(rail).all()
    assert np.allclose(stop, (438.688, -198.723), rtol=0., atol=.001)
    assert np.linalg.norm(points[STATION]-stop) < 12.4
    assert np.allclose(label, (67.60, 7.395), atol=.001)
    assert len({row[0] for row in data['ways']}) == len(data['ways']) == 682
    assert set(Counter(t for _, t, _ in data['ways'])) == {'building','foot','street','cable','river','stream'}
    for ident, shape, nodes in data['ways']:
        assert len(nodes) >= 2 and np.isfinite(nodes).all()
        if ident == BUILDING:
            assert shape == 'building' and nodes[0] == nodes[-1]
    ends = [end for _, kind, nodes in data['ways'] if kind == 'cable' for end in [nodes[0], nodes[-1]]]
    for lift in LIFTS:
        assert points[lift] in ends
    for kind in ('wrong_station', 'lift_moved', 'hotel_moved', 'missing_lift', 'expired'):
        altered = deepcopy(data)
        if kind == 'missing_lift':
            altered['points'].pop(0)
        elif kind == 'expired':
            altered['timestamp'] = ''
        elif kind == 'hotel_moved':
            altered['origin_m'][1] += 97.
        else:
            key = STATION if kind == 'wrong_station' else LIFTS[0]
            next(row[1] for row in altered['points'] if row[0] == key)[1] += 100.
        try:
            layout(altered)
        except ValueError:
            continue
        raise AssertionError(kind)
    x, y, z, colours = relief(height, data['origin_m'])
    assert z.shape == (len(y), len(x)) and colours.shape == z.shape+(3,)
    assert np.all(np.diff(x) == 5.) and np.all(np.diff(y) == -5.)
    assert np.isfinite(z).all() and np.isfinite(colours).all()
    assert np.min(colours) >= 0. and np.max(colours) <= 1.
    assert abs(z[np.argmin(abs(y-stop[1])), np.argmin(abs(x-stop[0]))] - 1770.78) < 1.
    print('PASS 682 mapped ways, station projection, both lift origins, 5 rejected changes, shaded height grid.')


if __name__ == '__main__':
    cli = argparse.ArgumentParser()
    cli.add_argument('height', type=Path)
    verify(cli.parse_args().height)

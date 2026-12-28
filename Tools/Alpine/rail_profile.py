"""Fit the playable R48 centreline in metres and publish railhead coordinates in cm.

Only the derived route changes. The guide, OSM extract and all Landscape
vertices are inputs. See Design/Alpine/PROFILE.md for the assumptions.
"""
import argparse
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path

import numpy as np
from scipy import sparse
from scipy.optimize import linprog
from scipy.sparse.linalg import spsolve

import landscape
import route_guides
from staging import ground


OUTPUT = route_guides.DATA / "rail_profile.json"
STEP = 5.5
BASE = 2800.
BALLAST = .42
MAX_GRADE = .1996
MAX_BEND = .0039
MAX_CHANGE = .000225
# Constant model grades at each boarding face. The mapped uphill platforms
# are sloping. Forcing every stop level would breach the rack grade limit.
PLATFORMS = {"Zermatt GGB": 0., "Findelbach": .065, "Riffelalp": .065,
             "Riffelberg": .060, "Rotenboden": .110, "Gornergrat": .080}


def _chain(points):
    return np.r_[0., np.linalg.norm(np.diff(points, axis=0), axis=1).cumsum()]


def _differences(chain):
    """First through third derivatives on successive chord midpoints."""
    operators = []
    for _ in range(3):
        inv = 1. / np.diff(chain)
        d = sparse.diags((-inv, inv), (0, 1), (len(inv), len(chain)), format="csr")
        operators.append(d @ operators[-1] if operators else d)
        chain = (chain[1:] + chain[:-1]) / 2
    return operators


def _sample_chain(end, marks):
    # The guide starts ~33 m before the first stop. The final way stops only
    # 9 m beyond the summit marker, so continue its tangent for the overhang.
    knots = np.r_[0., marks, max(end, marks[-1]+33.)]
    if knots[1] < 30 or marks[-1] > end or np.any(np.diff(knots) < 30):
        raise ValueError("Check stop order and terminal clearances")
    legs = [np.linspace(a, b, 1+round((b-a)/STEP))
            for a, b in zip(knots, knots[1:])]
    samples = np.r_[np.concatenate([leg[:-1] for leg in legs]), knots[-1]]
    return samples, np.searchsorted(samples, marks)


def _plan(source, chain, samples, stops):
    """Smooth plan curvature while pinning all six stop positions.

    The first block minimises squared displacement from the guide plus
    changes of tangent and curvature. Lagrange multipliers in the second
    block enforce zero curvature across each platform and fix its centre.
    """
    target = np.column_stack([np.interp(samples, chain, axis) for axis in source.T])
    past = samples > chain[-1]
    tangent = (source[-1]-source[-2]) / (chain[-1]-chain[-2])
    target[past] += (samples[past, None]-chain[-1])*tangent
    identity = sparse.eye(len(samples), format="csr")
    _, d2, d3 = _differences(samples)
    objective = identity + 18.**4 * (d2.T @ d2) + 18.**6 * (d3.T @ d3)
    straight = np.min(abs(samples[:, None]-samples[stops]), axis=1)[1:-1] < 23.
    straight[:stops[0]] = True
    straight[stops[-1]-1:] = True
    constraints = sparse.vstack([d2[straight], identity[stops]])
    system = sparse.bmat([[objective, constraints.T], [constraints, None]], format="csc")
    rhs = np.vstack([target, np.zeros((np.count_nonzero(straight), 2)), target[stops]])
    result = spsolve(system, rhs)[:len(samples)]
    # Round before measuring chord lengths, grades and DEM contacts.
    return np.rint(result*1000)/1000


def _mapped_spans(rail, source, chain, samples):
    """Recover tags from every ordered relation member, including reversed ways."""
    ways = {w: (tags, path) for w, tags, path in source["lines"]}
    spans = []
    cursor = 0
    for way in rail["source_ways"]:
        tags, path = ways[way]
        way_xy = route_guides.compact(path)
        part = rail["xy_cm"][cursor:cursor+len(way_xy)]
        if part != way_xy and part != way_xy[::-1]:
            raise ValueError(f"Way {way} does not follow R48")
        start = chain[cursor]
        cursor += len(part)-1
        if tags.get("bridge") == "yes":
            kind = "bridge"
        elif tags.get("tunnel") == "avalanche_protector":
            kind = "gallery"
        elif tags.get("tunnel") == "yes":
            kind = "tunnel"
        else:
            continue
        first, after = np.searchsorted(samples, [start, chain[cursor]])
        if after == first:
            raise ValueError(f"Sampling skipped mapped structure {way}")
        spans.append(dict(way=way, mapped=kind, first_index=int(first), last_index=int(after-1)))
    if cursor != len(chain)-1:
        raise ValueError("Incomplete R48 way coverage")
    return spans


def _mapped_flags(spans, terrain, chain):
    labels = np.full(len(chain), "surface", dtype="<U7")
    for span in spans:
        labels[span["first_index"]:span["last_index"]+1] = span["mapped"]
    # A long mapped tunnel near Riffelberg has a sampled surface which
    # follows the line, like a snow shed. Keep the mapping provenance but
    # do not force a deep bore through the exposed slope.
    for run in _runs(labels == "tunnel"):
        span = chain[run[-1]] - chain[run[0]]
        chord = np.interp(chain[run], chain[run[[0, -1]]], terrain[run[[0, -1]]])
        if span > 300. and np.max(terrain[run]-chord) < 5.:
            labels[run] = "gallery"
    return labels


def _elevation(chain, terrain, mapped, stops, grades):
    """Bound grade, vertical curvature and curvature change along true plan length.

    A sparse linear program fits the terrain in L1. This is robust to isolated
    ravines and rock ridges. Absolute bending and change of bending are also
    penalised to prevent chasing quantisation noise on the 5 m raster.
    """
    n = len(chain)
    target = terrain + BALLAST
    # Optimise about the straight line joining consecutive stations.
    baseline = np.interp(chain, chain[stops], target[stops])
    low = np.full(n, -np.inf)
    high = np.full(n, np.inf)
    min_grade = np.where(chain[1:] < 350., -.013, 0.)
    max_grade = np.full(n-1, MAX_GRADE)
    for i, grade in zip(stops, grades, strict=True):
        # Four chords cover each half of a 42 m platform. Continue straight
        # through the buffer clearances beyond the outermost stops.
        first = 0 if i == stops[0] else i-4
        end = n-1 if i == stops[-1] else i+4
        min_grade[first:end] = max_grade[first:end] = grade
        reach = slice(i-4, i+5)
        ref = target[i]+grade*(chain[reach]-chain[i])
        low[reach] = np.maximum(ref-.26, terrain[reach]+.14)-baseline[reach]
        high[reach] = ref+.26-baseline[reach]

    # Scale each difference operator by nominal sample spacing for conditioning.
    slope, bend, change = _differences(chain)
    physical = sparse.vstack([slope*STEP, bend*STEP**2, change*STEP**3], format="csr")
    bend_cap = np.full(n-2, MAX_BEND*STEP**2)
    change_cap = np.full(n-3, MAX_CHANGE*STEP**3)
    upper = np.r_[max_grade*STEP, bend_cap, change_cap]
    lower = np.r_[min_grade*STEP, -bend_cap, -change_cap]

    # The bed of a gorge or the crest over a tunnel is a poor rail datum.
    weight = np.ones(n)
    weight[np.isin(mapped, ["bridge", "tunnel"])] = .01
    weight[mapped == "gallery"] = .12
    residual = sparse.vstack([sparse.eye(n), bend*STEP**2, change*STEP**3], format="csr")
    desired = np.r_[target, np.zeros(2*n-5)]
    slack = sparse.eye(residual.shape[0])
    # Each pair of opposite residual inequalities bounds an absolute error
    # by a nonnegative slack variable with its own objective weight.
    matrix = sparse.bmat([[physical, None], [-physical, None],
                          [residual, -slack], [-residual, -slack]], format="csr")
    limits = np.r_[upper-physical@baseline, physical@baseline-lower,
                   desired-residual@baseline, residual@baseline-desired]
    cost = np.r_[np.zeros(n), weight, np.full(n-2, 125./STEP**2), np.full(n-3, 7000./STEP**3)]
    bounds = np.vstack([np.column_stack([low, high]), np.tile([0., np.inf], (len(desired), 1))])
    solved = linprog(cost, matrix, limits, bounds=bounds, method="highs")
    if not solved.success:
        raise ValueError(f"Infeasible vertical alignment. {solved.message}")
    return np.rint((baseline + solved.x[:n])*1000)/1000


def _runs(mask):
    indices = np.flatnonzero(mask)
    if indices.size:
        yield from np.split(indices, np.flatnonzero(np.diff(indices) > 1)+1)


def _structures(mapped, gap):
    out = mapped.copy()
    # Match the published coordinates exactly, especially at 140 mm clearance.
    mm = np.rint(1000*gap).astype(int)
    # Extend mapped bridge decks to abutments where the gorge continues.
    for run in _runs(mm >= 2400):
        if "bridge" in mapped[run] or (len(run) >= 3 and max(mm[run]) > 5000):
            out[run[mapped[run] == "surface"]] = "bridge"
    # Additional short buried stretches require lined passages. They are
    # gameplay inferences, kept distinct from the OSM records in mapped_spans.
    for run in _runs(mm < -3000):
        if min(mm[run]) < -5000:
            out[run] = "tunnel"
    open_air = out == "surface"
    out[open_air & (mm < 140)] = "cut"
    out[open_air & (mm > 950)] = "fill"
    return out


def _radius(points):
    a = np.diff(points, axis=0)
    b, c = a[:-1], a[1:]
    cross = abs(b[:, 0]*c[:, 1]-b[:, 1]*c[:, 0])
    lengths = np.linalg.norm(a, axis=1)
    opposite = np.linalg.norm(b+c, axis=1)
    return 1./np.max(2*cross/(lengths[1:]*lengths[:-1]*opposite))


def build(raw, guides, source):
    if guides != route_guides.build(source):
        raise ValueError("R48 guide and locked source differ")
    rail, = [r for r in guides["features"] if r["kind"] == "rack" and r["ref"] == "R48"]
    stations = guides["rack_stops"]
    labels = [s["station"] for s in stations]
    if labels != list(PLATFORMS):
        raise ValueError("Review station grades for changed route")
    original = np.array(rail["xy_cm"], dtype=float)/100.
    guide_s = _chain(original)
    samples, stops = _sample_chain(guide_s[-1], np.array([s["chainage_m"] for s in stations]))
    xy = _plan(original, guide_s, samples, stops)
    chain = _chain(xy)
    xy_cm = np.rint(xy*1000)/10
    terrain_cm = [int(ground(raw, float(x), float(y))) for x, y in xy_cm]
    terrain = np.asarray(terrain_cm)/100.
    spans = _mapped_spans(rail, source, guide_s, samples)
    mapped = _mapped_flags(spans, terrain, chain)
    z = _elevation(chain, terrain, mapped, stops, PLATFORMS.values())
    structures = _structures(mapped, z-terrain)
    xyz = np.column_stack([xy, z])
    distances = _chain(xyz)
    grades = np.diff(z)/np.diff(chain)
    radius = _radius(xy)
    if (max(abs(grades)) > .2 or radius < 69 or min(np.diff(chain)) < 4
            or max(np.diff(distances)) > 8 or min(chain[stops[0]], chain[-1]-chain[stops[-1]]) < 30):
        raise ValueError("Inspect grade, radius, spacing and terminal margins before export")
    marks = [dict(station=name, index=int(i), distance_m=round(float(distances[i]), 3),
                  altitude_m=round(float(z[i]+BASE), 3), grade_percent=round(100*PLATFORMS[name], 2))
             for name, i in zip(labels, stops, strict=True)]
    return dict(schema=1, route=rail["id"], ref=rail["ref"], source=guides["source"],
                timestamp=guides["timestamp"], terrain_sha256=sha256(raw.tobytes()).hexdigest(),
                terrain_source="Federal Office of Topography swisstopo. See Design/Alpine/SOURCES.md.",
                frame="cm, +X east, +Y south, +Z up at railhead. EPSG:2056 horizontal origin.",
                centre_m=[*guides["centre_m"], BASE],
                use="Original simulation profile. No native terrain edits or surveyed railway elevations.",
                horizontal_m=round(float(chain[-1]), 3), length_m=round(float(distances[-1]), 3),
                minimum_radius_m=round(float(radius), 3),
                maximum_grade_percent=round(float(max(grades)*100), 4),
                stops=marks, mapped_spans=spans, points_cm=(np.rint(xyz*1000)/10).tolist(),
                ground_z_cm=terrain_cm, structures=structures.tolist())


def generate():
    return build(landscape.verify(), json.loads(route_guides.GUIDES.read_bytes()),
                 json.loads(route_guides.SOURCE.read_bytes()))


def plot(profile, path):
    """Optional offline inspection sheet drawn from the published numbers."""
    from matplotlib.figure import Figure

    xyz = np.asarray(profile["points_cm"])/100.
    km = _chain(xyz)/1000.
    grade = 100*np.diff(xyz[:, 2])/np.diff(_chain(xyz[:, :2]))
    altitude = xyz[:, 2]+profile["centre_m"][2]
    ground_delta = xyz[:, 2]-np.asarray(profile["ground_z_cm"])/100.
    flags = np.asarray(profile["structures"])
    marks = [s["index"] for s in profile["stops"]]
    start, end = marks[0], marks[-1]
    paper, ink = "#f6f5ef", "#17364a"
    fig = Figure(figsize=(14, 8), dpi=115, facecolor=paper)
    axes = fig.subplots(3, 1, sharex=True, height_ratios=(1.5, 1, 1),
                        gridspec_kw=dict(hspace=.21, top=.83, left=.072, bottom=.13, right=.96))
    for axis in axes:
        axis.set_facecolor(paper)
        axis.spines[:].set_visible(False)
        axis.set_axisbelow(True)
        axis.grid(axis="y", linewidth=.7, color="#d1d6d3")
        axis.tick_params(length=0, labelcolor="#435665")
        axis.set_xlim(-.07, km[-1]+.07)
        for i in marks:
            axis.axvline(km[i], color="#bbc5c8", ls="--", lw=.8)
    fig.text(.072, .931, "R48     /     GORNERGRAT BAHN     ·     SIMULATED VERTICAL PROFILE",
             color="#bc5426", fontsize=11, fontweight="bold")
    fig.text(.072, .873, "Zermatt to Gornergrat", color=ink, fontsize=22, fontweight="bold")
    fig.text(.96, .873, f"{1000*(km[end]-km[start]):,.0f} m between termini      ·      "
             f"{altitude[end]-altitude[start]:,.0f} m climb      ·      {max(grade):.2f}% peak grade",
             ha="right", color="#3c5f72")
    height, slope, gaps = axes
    height.plot(km, altitude, lw=2.5, color="#1a6673")
    height.fill_between(km, 1500, altitude, facecolor="#cee2df")
    height.set(ylim=(1500, 3300), yticks=[1600, 2000, 2400, 2800, 3200], ylabel="Altitude (m)")
    for stop in profile["stops"]:
        i = stop["index"]
        left = km[i] < km[-1]/2
        height.annotate(stop["station"], (km[i], altitude[i]), xytext=(8, 16) if left else (-8, 11),
                        ha="left" if left else "right", textcoords="offset points",
                        fontsize=10, color=ink, fontweight="bold")
    slope.plot((km[:-1]+km[1:])/2, grade, color="#aa4c22", lw=1.8)
    slope.set(ylim=(-2, 22), yticks=[0, 5, 10, 15, 20], ylabel="Grade (%)")
    gaps.plot(km, ground_delta, color="#355765", lw=1)
    boundaries = np.r_[km[0], (km[:-1]+km[1:])/2, km[-1]]
    for kind, colour in (("bridge", "#bb5220"), ("gallery", "#5c8a7c"), ("tunnel", "#513675")):
        for j, run in enumerate(_runs(flags == kind)):
            gaps.axvspan(boundaries[run[0]], boundaries[run[-1]+1], color=colour, alpha=.28,
                         lw=0, label=kind.capitalize() if j == 0 else None)
    gaps.legend(frameon=False, ncols=3, loc="upper right")
    gaps.set(ylabel="Rail minus terrain (m)", yticks=[-20, 0, 20, 40],
             xticks=np.arange(10), xlabel="Distance along fitted track (km)")
    fig.text(.072, .022, "Model study, rail and ground samples only. Route © OpenStreetMap "
             "contributors (ODbL 1.0). Terrain from the Federal Office of Topography swisstopo. "
             "See Design/Alpine/SOURCES.md.", color="#657685", fontsize=8.2)
    fig.savefig(path)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--check", action="store_true", help="Compare with the published profile without writing")
    cli.add_argument("--output", type=Path, default=OUTPUT)
    cli.add_argument("--plot", type=Path, help="Write an inspection PNG or PDF using Matplotlib")
    args = cli.parse_args()
    profile = generate()
    if args.check:
        if json.loads(args.output.read_bytes()) != profile:
            raise SystemExit("The fitted route differs from the stored profile")
    else:
        route_guides.write(args.output, profile)
    if args.plot:
        plot(profile, args.plot)
    print(len(profile["points_cm"]), "points", profile["length_m"], "metres", Counter(profile["structures"]))
    print(profile["stops"])

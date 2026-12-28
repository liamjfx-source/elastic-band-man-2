"""Local orientation sheet. No effect on maps or gameplay.

The extract is from the same public Geofabrik source as the R48 alignment.
The named accommodation node and a separate building disagree. Keep the
area identifiable without selecting a building or guessing a public path.
"""
from argparse import ArgumentParser
from collections import defaultdict
from hashlib import file_digest, sha256
import json
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
DATA = ROOT / 'Art/Alpine/Data'
CONTEXT = DATA / 'findelbach.json'
HOTEL = 5467465952
BUILDING = 295840016
STATION = 3110648194
LIFTS = (240240207, 240287130)
VALLEY = (903540909, 22338264)
SOURCE = 'f49b99e01ce3153df243d66d84f948fe2dcedef98691dd68c9d68932415c60ca'
# Local east and north measured from the accommodation POI, metres.
LIMITS = (-446., 766., -440., 548.)
DARK, PAPER = '#102938', '#fbfbf4'
GOLD, PLUM, RED = '#ffcb4d', '#774093', '#bd3739'


def subset(extract, source):
    """Retain just the geometry and categories needed to rebuild the sheet."""
    import osmium as osm
    from pyproj import Transformer

    raw = json.loads(extract.read_bytes())
    with source.open('rb') as src:
        if file_digest(src, 'sha256').hexdigest() != SOURCE or raw['sha256'] != SOURCE:
            raise ValueError('Use the locked Swiss survey snapshot')
    projection = Transformer.from_crs(4326, 2056, always_xy=True)
    point = None
    named = False
    ids = osm.filter.IdFilter([HOTEL, BUILDING])
    for item in osm.FileProcessor(source).with_filter(ids):
        if item.is_node() and item.id == HOTEL and item.tags.get('tourism') == 'hotel':
            place = item.location
            point = [round(v, 2) for v in projection.transform(place.lon, place.lat)]
        if item.is_way() and item.id == BUILDING and item.tags.get('name') == 'Hemizeus Hotel':
            named = True
    if point is None or not named:
        raise ValueError('Check both hotel features against the source')
    out = dict(source=raw['source'], timestamp=raw['timestamp'], sha256=SOURCE,
               crs='EPSG:2056', hotel_node=HOTEL, origin_m=point, named_way=BUILDING,
               note='Offsets in metres east and north. Location references only.',
               points=[], ways=[])

    def xy(points):
        return np.round(np.asarray(points)-point, 2)

    for ident, _, p in raw['points']:
        if ident in (*LIFTS, STATION):
            out['points'].append([ident, xy(p).tolist()])
    left, right, bottom, top = LIMITS
    for ident, tags, coords in raw['context']+raw['lines']:
        nominal = None
        if ident in VALLEY:
            nominal = 'cable'
        elif 'building' in tags:
            nominal = 'building'
        elif tags.get('waterway') in ('river', 'stream'):
            nominal = tags['waterway']
        elif 'highway' in tags:
            if tags['highway'] in ('steps', 'path', 'track', 'footway', 'bridleway'):
                nominal = 'foot'
            elif tags['highway'] in ('residential', 'pedestrian', 'service', 'living_street', 'unclassified'):
                nominal = 'street'
        if not nominal:
            continue
        pts = xy(coords)
        x, y = pts.T
        if x.max() < left or x.min() > right or y.min() > top or y.max() < bottom:
            continue
        out['ways'].append([ident, nominal, pts.tolist()])
    for key in ('points', 'ways'):
        out[key].sort()
    return out


def layout(data):
    if data['sha256'] != SOURCE or data['hotel_node'] != HOTEL or data['named_way'] != BUILDING:
        raise ValueError('Unknown reference features')
    pins = dict(data['points'])
    if set(pins) != {STATION, *LIFTS}:
        raise ValueError('Keep both lift terminals and the public railway station point')
    rail = json.loads((DATA/'rail_profile.json').read_bytes())
    origin = np.asarray(data['origin_m'])
    if rail['timestamp'] != data['timestamp'] or rail['ref'] != 'R48' or rail['stops'][1]['station'] != 'Findelbach':
        raise ValueError('Railway source has changed')
    points = np.asarray(rail['points_cm'])
    track = points[:, :2]*[.01, -.01]+np.asarray(rail['centre_m'][:2])-origin
    stop = track[rail['stops'][1]['index']]
    named = next(np.asarray(v) for i, _, v in data['ways'] if i == BUILDING)
    marker = np.mean(named[:-1], axis=0)
    dist = np.linalg.norm
    if not (65. < dist(marker) < 71. and dist(pins[STATION]-stop) < 15.):
        raise ValueError('Re-evaluate building ambiguity and station offsets')
    if not (round(dist(pins[LIFTS[0]])) == 352 and round(dist(stop)) == 482 and round(dist(marker)) == 68):
        raise ValueError('Update the rounded straight-line distances')
    return pins, track, stop, marker


def relief(height_file, origin):
    from PIL import Image
    from scipy.ndimage import gaussian_filter
    # Use the quantised game terrain. LV95 coordinates match the frozen
    # passenger survey, +X east, +Y south on the 5 m input grid.
    file = np.asarray(Image.open(height_file))
    if file.shape != (4033, 4033):
        raise ValueError('Use the fitted 4033 x 4033 passenger surface')
    bed = json.loads((ROOT / 'Design/Alpine/rail_bed.json').read_bytes())
    if sha256(file.astype('<u2').tobytes()).hexdigest() != bed['height_sha256']:
        raise ValueError('Mismatched fitted surface')
    x = np.arange(4033)*5.+2614000.-origin[0]
    y = 1104500.-np.arange(4033)*5.-origin[1]
    left, right, bottom, top = LIMITS
    cols = (x > left-60.) & (x < right+60.)
    rows = (y > bottom-60.) & (y < top+60.)
    z = 2800.+(file[np.ix_(rows,cols)].astype(float)-32768.)*.071875
    slope, east = np.gradient(gaussian_filter(z, 1.6), 5.)
    light = (.66+.59*east+.43*slope) / np.sqrt(1+east**2+slope**2)
    shade = np.clip(light*.48+.66, .50, 1.07)
    colour = np.array((.832, .881, .799))*shade[..., None]
    return x[cols], y[rows], z, np.clip(colour, 0., 1.)

def render(data, height, path, dpi=140):
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    from matplotlib.collections import PolyCollection, LineCollection
    from matplotlib.lines import Line2D
    import matplotlib.patheffects as effects

    pins, line, stop, marker = layout(data)
    cx, cy, z, rgb = relief(height, data['origin_m'])
    left, right, bottom, top = LIMITS
    canvas = plt.figure(figsize=(14., 13.85), facecolor=DARK)
    field = canvas.add_axes([.0, .101, 1., (top-bottom)/(right-left)*14./13.85])
    field.set_xlim(left, right)
    field.set_ylim(bottom, top)
    field.axis('off')
    field.set_aspect('equal')
    field.imshow(rgb, extent=(cx[0]-2.5, cx[-1]+2.5, cy[-1]-2.5, cy[0]+2.5),
                 origin='upper', interpolation='bicubic', zorder=0)
    field.contour(cx, cy, z, levels=np.arange(1550., 2320., 25.), colors=['#344f4e'],
                  alpha=.24, linewidths=.52, zorder=1)
    paths = defaultdict(list)
    for ident, kind, coords in data['ways']:
        paths[kind].append(coords)

    def runs(rows, tint, width, layer, style='solid'):
        field.add_collection(LineCollection(rows, colors=tint, linewidths=width, linestyles=style,
                                             capstyle='round', joinstyle='round', zorder=layer))

    runs(paths['street'], '#88988e', 3.85, 2)
    runs(paths['street'], '#fff8dc', 2.9, 2.1)
    runs(paths['foot'], '#ffffef', 1.25, 2.2, (0, (2, 2)))
    runs(paths['river'], '#538d9b', 5.7, 2.4)
    runs(paths['river'], '#9de1eb', 3.5, 2.5)
    runs(paths['stream'], '#5ba9be', 1.2, 2.6)
    field.add_collection(PolyCollection(paths['building'], facecolors='#52606a',
                                        edgecolors='#36454b', linewidths=.38, zorder=3))
    runs(paths['cable'], PAPER, 3.75, 4)
    runs(paths['cable'], PLUM, 1.9, 4.1)
    runs([line], DARK, 6.6, 5)
    runs([line], GOLD, 3.6, 5.1)
    for i in LIFTS:
        field.scatter(*pins[i], s=115, edgecolors=PAPER, linewidths=1.7, color=PLUM, zorder=6)
    field.scatter(*stop, s=230, facecolors=GOLD, linewidths=2.4, edgecolors=DARK, zorder=6)
    field.scatter(0., 0., s=154, facecolors=RED, edgecolors=PAPER, linewidths=2.2, zorder=7)
    field.scatter(*marker, s=142, marker='s', facecolors='none', edgecolors=PAPER, linewidths=4., zorder=7)
    field.scatter(*marker, s=142, marker='s', facecolors='none', edgecolors=RED, linewidths=2., zorder=7.1)
    halo = [effects.Stroke(linewidth=3.6, foreground=PAPER), effects.Normal()]

    def callout(place, title, detail, label, background=DARK, align='left'):
        anchor = np.array(place)
        end = np.array(label)
        field.plot([anchor[0], end[0]], [anchor[1], end[1]], lw=1.65, color=background,
                   path_effects=halo, zorder=5.8)
        field.text(*end, title+'\n'+detail, ha=align, va='center', linespacing=1.4,
                   color=PAPER, fontsize=13.3, weight='bold', zorder=9,
                   bbox=dict(boxstyle='round,pad=.55', facecolor=background, edgecolor='none'))

    callout((0., 0.), 'Hotel Hemizeus', 'Accommodation pin', (-74., -123.), '#962834', 'right')
    callout(marker, 'Hemizeus Hotel', 'Building label  •  68 m east', (170., 70.), '#962834')
    callout(stop, 'Findelbach', 'R48 platform', (510., -275.))
    callout(pins[LIFTS[0]], 'Matterhorn Express', 'Zermatt to Furi', (-138., 426.), '#603577', 'right')

    def note(x, y, title, rotation=0., colour=DARK):
        field.text(x, y, title, color=colour, fontsize=11.8, ha='center', va='center',
                   weight='bold', rotation=rotation, path_effects=halo, zorder=8)

    note(44., 49., 'Untere Tuftra', 5.)
    note(260., 228., 'Winkelmatten', 0.)
    note(-123., 278., 'Matter Vispa', 49., '#225765')
    note(395., 487., 'To Zermatt GGB', 0.)
    note(180., -366., 'To Riffelalp', 0.)
    field.annotate('', xy=(689., 492.), xytext=(689., 438.),
                   arrowprops=dict(facecolor=DARK, width=3.2, headwidth=14., edgecolor=PAPER), zorder=8)
    note(689., 511., 'N')
    field.plot([-394., -294., -194.], [-386.]*3, lw=5., color=DARK, solid_capstyle='butt', zorder=8)
    field.plot([-394., -294.], [-386.]*2, lw=2.8, color=PAPER, solid_capstyle='butt', zorder=9)
    for x, title in ((-394., '0'), (-294., '100'), (-194., '200 m')):
        note(x, -410., title)

    def text(x, y, msg, size, tint=PAPER, bold=False, align='left'):
        canvas.text(x, y, msg, color=tint, fontsize=size, weight='bold' if bold else 'normal',
                    ha=align, va='center')

    text(.035, .966, 'South Zermatt', 27., bold=True)
    text(.035, .937, 'Hotel Hemizeus and the Gornergrat railway', 14.)
    text(.966, .964, 'R48   /   FINDELBACH', 15., GOLD, True, 'right')
    text(.966, .938, 'Survey reference   •   23 Dec 2026', 11., align='right')
    for x, width, colour, msg, style in ((.035, 5., GOLD, 'Railway', '-'),
            (.21, 4., '#caa2df', 'Lifts', '-'), (.34, 4., '#fff8dc', 'Streets', '-'),
            (.50, 2., PAPER, 'Mapped paths', '--'), (.743, 4., '#9de1eb', 'River', '-')):
        canvas.add_artist(Line2D([x,x+.034], [.077,.077], transform=canvas.transFigure, color=colour,
                                 solid_capstyle='round', lw=width, ls=style))
        text(x+.046, .077, msg, 12., bold=True)
    text(.035, .048, 'From the hotel pin in a straight line     •     352 m to the gondola     •     482 m to the game platform',
         12., GOLD, True)
    text(.035, .021, 'Location reference only. Hotel and paths are absent from the rail trial.   © OpenStreetMap contributors  •  ODbL 1.0  •  Elevation © swisstopo  •  Contours 25 m',
         8.9)
    canvas.savefig(path, dpi=dpi, facecolor=canvas.get_facecolor(), metadata={'Title':'South Zermatt  |  Findelbach'})
    plt.close(canvas)


if __name__ == '__main__':
    cli = ArgumentParser(description=__doc__)
    cli.add_argument('height', type=Path, help='Zermatt_R48_4033.png')
    cli.add_argument('output', type=Path, help='Reference PNG')
    cli.add_argument('--dpi', type=int, default=140)
    cli.add_argument('--extract', type=Path, nargs=2, metavar=('ROUTES', 'PBF'))
    args = cli.parse_args()
    if args.extract:
        computed = subset(*args.extract)
        layout(computed)
        if json.loads(CONTEXT.read_bytes()) != computed:
            raise ValueError('Source differs from the frozen reference sheet')
    render(json.loads(CONTEXT.read_bytes()), args.height, args.output, args.dpi)

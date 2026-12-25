"""Synthetic projection, panel, walking, screens and fare parser tests."""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from PIL import Image

from test_rail_controls_log import HERE, example
from test_rail_cab_log import UP, DOWN

STEMS = ('01-A-Lower', '02-A-Upper', '03-B-Upper', '04-B-Lower')
PREFIX = 'SYNTHETIC TEST ONLY | EBM_R48_'


def receipt(coil, signals):
    # Detailed public and fitted private test variants have different
    # startup logs. Neither fixture is evidence of an actual launch.
    raw = example(True)[0].split(PREFIX + 'INPUT step=1')[0]
    if not coil:
        raw = ''.join(row for row in raw.splitlines(keepends=True)
                      if not any(token in row for token in ('COIL active', 'INITIAL', 'GROUNDED')))
    if signals:
        raw = raw.replace(PREFIX+'CABIN', PREFIX+UP[8:]+'\n'+PREFIX +
                          'SIGNALS covers=1416 ends=2 active=2 palette=65\n'+PREFIX+'CABIN')
    events = []
    for i, name in enumerate(STEMS):
        car, sign, target, cash = ('A', 1, 5, 10) if i < 2 else ('B', -1, 0, 8)
        if i == 2:
            events.append('PAN_WALK stop=5 from=A via=gap to=B distance_cm=970.34 samples=872')
        if i in (0, 2):
            if coil:
                events.append('SEAT coil=1 attached=1 fitted=1')
            events.append(f'BOARD start={5-target} target={target} money={cash} car={car}')
        calls = [2, 3, 6, 7][i]
        d = (534000, 664000, 689000, 552000)[i]
        section = int(i in (1, 2))
        where = f'section={section} car={car} way={sign} target={target} calls={calls} distance={d:.1f}'
        events.extend([f'PANORAMA mode=seek {where}',
                       f'PAN_SHOT id={i+1} x=0.5000 y=0.3615 eye_cm=0.000 cash={cash} file={name}.png',
                       f'PANORAMA mode=watch {where}'])
        if i in (1, 3):
            if signals:
                events.append((DOWN if i == 1 else UP)[8:])
            events.append(f'SKIP stop={target} arrivals={5 if i == 1 else 10}')
            if coil:
                events.append('UNSEAT restored=1')
            events.append(f'EXIT stop={target} money={cash} at=(test)')
    events.append('PAN_PASS frames=4 panel=16 drag=4 live=4 arrivals=10 paid=4 money=8 restored=1')
    return raw + ''.join(PREFIX + row + '\n' for row in events)


def main(pwsh):
    with TemporaryDirectory() as tmp:
        folder = Path(tmp)
        log = folder/'synthetic.log'
        total = 0
        photos = [folder/(s+'.png') for s in STEMS]
        for n, path in enumerate(photos):
            Image.new('RGB', (640, 360), (n*50, 71, 165)).save(path, compress_level=0)

        def check(text, ok=False, coil=True, signals=True, extra=()):
            nonlocal total
            log.write_text(text, encoding='utf-8')
            args = ['-Mode', 'Panorama', '-LogPath', str(log), '-ViewFolder', str(folder),
                    '-Stock', 'Polaris', '-Glass', '-Forest', '-Finish', 'Snow']
            if coil:
                args.extend(['-Coil', '-Pose', 'Train'])
            if signals:
                args.append('-Signals')
            p = subprocess.run([pwsh, '-NoProfile', '-NonInteractive', '-File', str(HERE/'Check-R48Log.ps1'),
                                *args, *extra], capture_output=True, text=True, timeout=35)
            if (p.returncode == 0) != ok:
                raise AssertionError(f'Panorama case {total} {p.stdout}{p.stderr}')
            if ok:
                expected = 29 + 6 * coil + signals
                assert f'matches all {expected} expected events' in p.stdout, p.stdout
                assert 'Four unique Matterhorn PNG' in p.stdout
            total += 1

        for coil in [False, True]:
            for signals in [False, True]:
                check(receipt(coil, signals), True, coil, signals)
        good = receipt(True, True)
        for before, after in (
                ('mode=seek', 'mode=watch'), ('mode=watch', 'mode=seek'), ('section=0', 'section=2'),
                ('way=-1', 'way=1'), ('target=0 calls=', 'target=5 calls='), ('calls=2', 'calls=3'),
                ('money=10 car=A', 'money=10 car=B'), ('car=B way=-1', 'car=A way=-1'),
                ('x=0.5000', 'x=0.6500'), ('y=0.3615', 'y=0.1280'), ('y=0.3615', 'y=0.4780'),
                ('eye_cm=0.000', 'eye_cm=2.010'), ('y=0.3615', 'y=nan'), ('cash=8', 'cash=6'),
                ('970.34', '942.60'), ('970.34', '1100.01'), ('samples=872', 'samples=6'),
                ('via=gap', 'via=skip'), ('panel=16', 'panel=14'), ('drag=4', 'drag=3'),
                ('live=4', 'live=0'), ('restored=1', 'restored=0'), ('paid=4', 'paid=8'),
                ('arrivals=10', 'arrivals=9'), ('03-B-Upper', '01-A-Lower'), (DOWN, '')):
            assert before in good
            check(good.replace(before, after, 1))
        for d in (534000, 664000, 689000, 552000):
            check(good.replace(f'distance={d}.0', f'distance={d}.1'))
        for row in good.splitlines():
            if 'EBM_R48_PAN' in row:
                check(good.replace(row, '', 1))
        check(good + 'EBM_R48_FAIL')
        check(good + 'EBM_WORLD_FALL')
        check(good, extra=('-SeatScan',))
        photos[0].unlink()
        check(good)
        photos[0].write_bytes(photos[1].read_bytes())
        check(good)
        photos[0].write_bytes(photos[1].read_bytes()[:-12])
        check(good)
        Image.new('RGB', (720, 360)).save(photos[0], compress_level=0)
        check(good)
        print('PASS', total, 'synthetic panorama receipt and image checks. No UE run.')


if __name__ == '__main__':
    cli = argparse.ArgumentParser()
    cli.add_argument('--pwsh', required=True)
    main(cli.parse_args().pwsh)

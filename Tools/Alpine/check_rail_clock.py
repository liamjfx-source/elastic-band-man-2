"""Cross-check a complete portable --wall-clock transcript against the 3D survey.

This is a consistency check on recorded text. It cannot prove provenance,
render rate, an engine playthrough, or the use of a particular input device.
"""
from argparse import ArgumentParser
from dataclasses import dataclass
from hashlib import sha256
import json
from math import dist, isfinite
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
PROFILE = ROOT / 'Art/Alpine/Data/rail_profile.json'
SAMPLE = re.compile(r'Measured host (\d+\.\d{2}) s leg (-?\d+\.\d{2}) s chainage (\d+\.\d{2}) m')
CALL = re.compile(r'Portable stop (\d), call (\d+), calculated (\d+\.\d{3}) s, observed '
                  r'(\d+\.\d{3}) s, frames (\d+), (\d+\.\d{3}) cm/s')
FINAL = re.compile(r'Live portable monotonic return PASS steps (\d+), complete time (\d+\.\d{6}) s, fare 4')
TURN, DWELL, DOOR, RAMP, ONE_WAY = 24., 15., 1.6, 12., 1980.


def require(condition, detail):
    if not condition:
        raise ValueError(detail)


@dataclass(frozen=True)
class Journey:
    positions: tuple
    names: tuple
    speed: float

    @classmethod
    def load(cls, source=PROFILE):
        data = json.loads(source.read_bytes())
        survey = data['points_cm']
        lengths = [0.]
        for a, b in zip(survey, survey[1:]):
            lengths.append(lengths[-1] + dist(a, b) / 100.)
        stations = data['stops']
        stops = tuple(lengths[s['index']] for s in stations)
        require(data['ref'] == 'R48' and len(stops) == 6 and
                all(isfinite(b) and b > a for a, b in zip(stops, stops[1:])), 'Unknown stop geometry')
        require(all(abs(p - s['distance_m']) <= .000501 for p, s in zip(stops, stations)), 'Survey mismatch')
        cruise = (stops[5] - stops[0]) / (ONE_WAY - 4 * DWELL - 5 * (2 * DOOR + RAMP))
        return cls(stops, tuple(s['station'] for s in stations), cruise)

    def sections(self, down):
        places = self.positions[::-1] if down else self.positions
        clock = 0.
        for a, b in zip(places, places[1:]):
            start = clock + DOOR
            end = start + abs(b - a) / self.speed + RAMP
            yield a, b, start, end
            clock = end + DOOR + DWELL

    def metres(self, down, elapsed):
        """Integrate the two speed ramps and cruise separately at each stop."""
        for a, b, start, end in self.sections(down):
            if elapsed <= start:
                return a
            if elapsed >= end:
                continue
            direction = -1. if down else 1.
            edge = min(elapsed - start, end - elapsed)
            if edge >= RAMP:
                return a + direction * self.speed * (elapsed - start - .5 * RAMP)
            ramp_distance = self.speed * (edge**3 / RAMP**2 - .5 * edge**4 / RAMP**3)
            if elapsed < start + RAMP:
                return a + direction * ramp_distance
            return b - direction * ramp_distance
        return self.positions[0 if down else 5]


def check(text, route):
    lines = text.splitlines()
    end = FINAL.fullmatch(lines[-1]) if lines else None
    require(end, 'Missing final return or wrong fare')
    steps, full_time = int(end[1]), float(end[2])
    calls, observations = [], [[], []]
    totals = [0, 0]
    last_host = -1.
    max_error = 0.
    for line_no, line in enumerate(lines[:-1], 1):
        at = f'Line {line_no}'
        sample = SAMPLE.fullmatch(line)
        if sample:
            host, leg, position = map(float, sample.groups())
            require(last_host < host <= full_time + .0051, f'{at} host clock reversed')
            last_host = host
            # When call five happens on the 1,200-step boundary, the same
            # tick can also print the final uphill position after that call.
            down = int(host - leg > 1000.)
            require((5 if down else 0) <= len(calls) <= (10 if down else 5), f'{at} misplaced leg')
            origin = TURN if not down else 2 * TURN + calls[4]['observed']
            require(abs(host - leg - origin) <= .01051 and -TURN <= leg <= ONE_WAY + .506,
                    f'{at} inconsistent terminal dwell')
            history = observations[down]
            previous = history[-1][0] if history else -TURN
            require(19.189 <= leg - previous <= 600.011, f'{at} inconsistent integration cadence')
            expected = route.metres(down, leg)
            residual = abs(position - expected)
            # Both coordinates are printed to two places. Allow half a
            # time unit at maximum speed and half a distance unit.
            require(residual <= .00501 * (1. + route.speed), f'{at} wrong chainage by {residual:.4f} m')
            max_error = max(max_error, residual)
            history.append((leg, position))
            continue
        item = CALL.fullmatch(line)
        require(item and len(calls) < 10, f'{at} unknown record')
        stop, ordinal = int(item[1]), int(item[2])
        planned, observed, frames, peak = float(item[3]), float(item[4]), int(item[5]), float(item[6])
        require(ordinal == len(calls) + 1 and stop == min(ordinal, 10 - ordinal), f'{at} wrong station')
        down = int(ordinal > 5)
        arrival = list(route.sections(down))[(ordinal - 1) % 5][3] + DOOR
        require(abs(planned - arrival) <= .000501 and arrival - .000501 <= observed <= arrival + .50051,
                f'{at} impossible arrival')
        require(abs(peak - route.speed * 100.) <= .000501, f'{at} wrong cruise speed')
        require(frames > totals[down] and (frames - 1) // 1200 == len(observations[down]),
                f'{at} frame count or progress records disagree')
        previous = calls[-1]['observed'] if totals[down] else -TURN
        count = frames - totals[down]
        require(.016 * count - .00101 <= observed - previous <= .5 * count + .00101,
                f'{at} impossible clock rate')
        totals[down] = frames
        calls.append(dict(call=ordinal, station=route.names[stop], planned=planned, observed=observed,
                          delta_ms=round(1000 * (observed - planned)), steps=frames))
    require(len(calls) == 10 and sum(totals) == steps, 'Incomplete cycle or mismatched steps')
    require(all(len(samples) == n // 1200 for samples, n in zip(observations, totals)),
            'Incomplete position history')
    elapsed = calls[4]['observed'] + calls[9]['observed'] + 2 * TURN
    require(abs(elapsed - full_time) <= .001001 and 4008. <= full_time < 4009., 'Wrong final time')
    return dict(seconds=full_time, steps=steps, samples=sum(map(len, observations)),
                max_error_m=round(max_error, 5), worst_ms=max(r['delta_ms'] for r in calls), calls=calls)


if __name__ == '__main__':
    cli = ArgumentParser(description=__doc__)
    cli.add_argument('logs', type=Path, nargs='+')
    cli.add_argument('--json', action='store_true')
    args = cli.parse_args()
    survey = Journey.load()
    for path in args.logs:
        raw = path.read_bytes()
        result = check(raw.decode('ascii'), survey)
        result.update(file=path.name, sha256=sha256(raw).hexdigest())
        if args.json:
            print(json.dumps(result, ensure_ascii=False, sort_keys=True))
        else:
            print('{file} PASS 10 calls, {seconds:.6f} s, {steps} steps, {samples} positions, '
                  'peak residual {max_error_m:.5f} m, worst call {worst_ms} ms'.format(**result))

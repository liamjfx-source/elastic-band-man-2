"""Exercise platform timing evidence. Only synthetic data is created here."""
import argparse
from pathlib import Path
import subprocess
import tempfile

from test_rail_delivery import fixture

HERE=Path(__file__).resolve().parents[2]/'Tools/Alpine/NativeTrial'


def sample():
    raw=fixture('RoundTrip').replace('accelerated','timetable').replace('seconds=8.90','seconds=4008.63')
    due=(350.950,842.268,1349.780,1661.334,1980.000,303.666,615.220,1122.732,1614.050,1980.000)
    for n,target in enumerate(due,1):
        station=n if n<=5 else 10-n
        mark=f'EBM_R48_OPEN stop={station} arrivals={n} '
        stamp=(f'EBM_R48_TIME id={n} stop={station} game={target+.01:.3f} wall={target+.02:.3f} '
               f'frames={round(60.*(target+21.))} peak=509.398')
        raw=raw.replace(mark,stamp+'\nSYNTHETIC FIXTURE | '+mark)
    return raw


def main(pwsh):
    raw=sample()
    with tempfile.TemporaryDirectory() as tmp:
        file=Path(tmp)/'synthetic.log'

        def check(data,expected,mode='Timetable'):
            file.write_text(data)
            result=subprocess.run([pwsh,'-NonInteractive','-NoProfile','-File',
                str(HERE/'Check-R48Log.ps1'),'-Mode',mode,'-LogPath',str(file)],
                capture_output=True,text=True,timeout=30)
            if (result.returncode==0)!=expected:
                raise AssertionError(result.stdout+result.stderr)
            if expected:assert 'matches all 30 expected events' in result.stdout

        check(raw,True)
        check(raw,False,'RoundTrip')
        check(fixture('RoundTrip'),False)
        for key,change in (('id=5 stop=5','id=5 stop=2'),('id=7','id=6'),
                           ('speed=0.000','speed=0.001'),('game=350.960','game=347.824'),
                           ('game=350.960','game=352.000'),('wall=350.970','wall=5.849'),
                           ('frames=22317','frames=7'),('frames=120060','frames=5000'),
                           ('peak=509.398','peak=912.017'),('4008.63','68.76'),
                           ('paid=4','paid=2'),('mode=timetable','mode=accelerated')):
            assert key in raw,key
            check(raw.replace(key,change),False)
        print('Timetable parser PASS 15 checks. No engine evidence.')


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--pwsh',default='pwsh')
    main(cli.parse_args().pwsh)

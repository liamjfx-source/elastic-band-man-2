"""Use the C++ replay contract and synthetic log fragments to test parsing."""
import argparse
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory

from test_rail_delivery import fixture

HERE=Path(__file__).resolve().parents[2]/'Tools/Alpine/NativeTrial'


def example(player):
    plan=(HERE/'R48Controls.h').read_text(encoding='utf-8')
    steps=re.findall(r'^\s*{Action::([A-Za-z]+),\s*(.*?)\}',plan,re.MULTILINE)
    assert len(steps)==35
    events=[s.split('EBM_R48_')[1] for s in fixture('Smoke').splitlines()[:3]]
    if player:
        events[0]=events[0].replace('train=1176','train=0')
        events=['SURFACE setup=PBR palette=63','CABIN setup=Aisle lights=8 intervals=5',
                'STOCK unit=3091 groups=27 faces=329224 glass=1 paint=1',events[0],
                'FOREST instances=13313 variants=6 proxies=13313',
                'REFLECT lower=14,16,18 skylights=1',
                'SLOPE blend=1 vertices=249966 skylights=1 gain=142',*events[1:],
                'INITIAL stop=0 root_cm=280000 gap_cm=2.15','GROUNDED stop=0 stable=3 platform=1 coil=1']
    prior=0
    for n,(event,row) in enumerate(steps,1):
        values=[int(i.strip().replace('true','1')) for i in row.split(',')]
        p,d,c,a,held,view,hidden=values+[-1,0,0][len(values)-4:]
        if prior>=0 and p<0:
            if player:events.append('SEAT coil=1 attached=1 fitted=1')
            events.append(f'BOARD start={prior} target={d} money={c}')
        if prior<0 and p>=0:
            if event.endswith('Skip'):events.append(f'SKIP stop={p} arrivals={a}')
            if player:events.append('UNSEAT restored=1')
            if held>0:events.append(f'CONTINUE held={held} cash={c}')
            events.append(f'EXIT stop={p} money={c} at=(fixture)')
        if event.endswith('Call'):
            events.append(f'CALL stop={4 if a==6 else a} target={d} arrivals={a} door=1.00 speed=0.00')
        if event=='KeyHome':events.append('RECOVER stop=0 money=0')
        method=('key' if event.startswith('Key') else 'pad' if event.startswith('Pad')
                else 'clock' if event=='Depart' else 'panel')
        events.append(f'INPUT step={n} via={method} platform={p} selected={d} cash={c} calls={a} '
                      f'credit={held} view={view} hidden={hidden}')
        prior=p
    events.append('INPUT_PASS keys=17 pad=10 panel=7 clock=1 calls=10 paid=4 money=0 restored=1 seconds=20.91')
    raw=('SYNTHETIC COIL active bones=47 clips=15\n' if player else '')
    return raw+''.join('SYNTHETIC TEST ONLY | EBM_R48_'+e+'\n' for e in events),len(events)


def main(pwsh):
    with TemporaryDirectory() as folder:
        path=Path(folder)/'fixture.log'
        count=0

        def check(raw,expected,player=False):
            nonlocal count
            path.write_text(raw,encoding='utf-8')
            args=['-Mode','Controls','-LogPath',str(path)]
            if player:args+=['-Stock','Polaris','-Coil','-Forest','-Glass','-Finish','Snow','-Pose','Train']
            result=subprocess.run([pwsh,'-NoProfile','-NonInteractive','-File',str(HERE/'Check-R48Log.ps1'),
                                   *args],text=True,capture_output=True,timeout=30)
            if (result.returncode==0)!=(expected>0):
                raise AssertionError(result.stdout+result.stderr+f' {count}')
            if expected:assert f'matches all {expected} expected events' in result.stdout
            count+=1
        public,num=example(False)
        private,native=example(True)
        check(public,num)
        check(private,native,True)
        for token,replacement in (
                ('step=1 via=key','step=1 via=panel'),('step=2 via=pad','step=2 via=key'),
                ('step=3 via=panel','step=3 via=clock'),('step=4 via=panel','step=3 via=panel'),
                ('hidden=1','hidden=0'),('view=1','view=0'),('credit=4','credit=-1'),
                ('EXIT stop=0 money=4','EXIT stop=0 money=2'),('held=4 cash=0','held=4 cash=2'),
                ('CONTINUE held=4','MISSING held=4'),('calls=6','calls=5'),
                ('SKIP stop=0','SKIP stop=2'),('RECOVER stop=0','RECOVER stop=5'),
                ('step=35','step=34'),('restored=1','restored=0'),('keys=17','keys=15'),
                ('CALL stop=1','CALL stop=5'),('CALL stop=4 target=0','CALL stop=4 target=4'),
                ('door=1.00','door=0.00'),('speed=0.00','speed=6.60'),('arrivals=2','arrivals=1'),
                ('INPUT_PASS','UNVERIFIED')):
            assert token in public
            check(public.replace(token,replacement,1),0)
        check(private.replace('fitted=1','fitted=0',1),0,True)
        check(private.replace('UNSEAT','no_event',1),0,True)
        check(private+'EBM_R48_FAIL input timeout',0,True)
        print('PASS',count,'synthetic controller log checks. Light',num,'events, fitted',native,'events.')


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--pwsh',default='pwsh')
    main(cli.parse_args().pwsh)

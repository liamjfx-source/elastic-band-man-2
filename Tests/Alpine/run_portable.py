"""Compile and run the R48 portable fixtures with the public passenger data.

Use Python 3.11+ and a C++17 compiler on a development host. Assets, UE,
external services and the private player project are never modified. The
optional JSON file is a host receipt and cannot establish Unreal acceptance.
"""
from argparse import ArgumentParser
from concurrent.futures import ThreadPoolExecutor
from hashlib import file_digest
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
TOOLS=ROOT/'Tools/Alpine'
INCLUDES=[ROOT/'Source/ElasticBandManV2/AlpineRail',*(TOOLS/name for name in
          ('NativeTrial','WoodlandTrial','CoilTrial','AccessTrial','SiteTrial','WalkTrial','TransferTrial'))]
# Explicit list. A newly added fixture may require a file or switch.
BASIC=('access boards call camera coach controls deck entrance fast film footing gate infrastructure lighting '
       'motion platforms protection route_ui site_runtime tickets timetable transfer views walk').split()
FILES={'R48Ground.r48':['chart','ends','entry','ramp','scree','surface','vista'],
       'POLARIS.r48v':['cab','vehicle'],'R48Forest.r48f':['forest','run_profile']}
ARGS={case:key for key,names in FILES.items() for case in names}
CASES=['fixture','survey','infrastructure_survey',*sorted(BASIC+list(ARGS))]
FLAGS=['-std=c++17','-O2','-Wall','-Wextra','-Wpedantic','-Werror','-UNDEBUG']


def digest(path):
    with path.open('rb') as f:
        return file_digest(f,'sha256').hexdigest()


def source_file(case):
    if case in ('fixture','survey'):return HERE/'test_alpine_run.cpp'
    return HERE/('test_rail_'+case.removesuffix('_survey')+'.cpp')


def inputs(tasks):
    paths={source_file(test) for test in tasks}
    paths.update(file for folder in INCLUDES for file in folder.iterdir()
                 if file.suffix in ('.h','.inl') and file.is_file())
    return {p.relative_to(ROOT).as_posix():digest(p) for p in sorted(paths)}


def revision():
    # An unpacked, read-only copy without Git is supported too. SHA-256 of
    # the tested inputs identifies local edits independent of checkout HEAD.
    try:
        return subprocess.run(['git','rev-parse','--verify','HEAD'],cwd=ROOT,text=True,
                              capture_output=True,timeout=10,check=True).stdout.strip()
    except (OSError,subprocess.SubprocessError):
        return None


def run(options):
    surface=options.passenger.resolve(strict=True)
    data={k:digest(surface/k) for k in FILES}
    version=subprocess.run([options.cxx,'--version'],capture_output=True,check=True,
                           text=True).stdout.splitlines()[0]
    tasks=options.case or CASES
    if len(tasks)!=len(set(tasks)):raise ValueError('Repeated test selection')
    source_digests=inputs(tasks)
    commit=revision()
    inc=[f'-I{folder}' for folder in INCLUDES]
    print(version,flush=True)
    with TemporaryDirectory(prefix='r48-qa-') as tmp:
        def build(case):
            source=source_file(case)
            extra=['-DEBM_SURVEY=1'] if case in ('survey','infrastructure_survey') else []
            args=[str(surface/ARGS[case])] if case in ARGS else []
            binary=Path(tmp)/case
            for step,cmd in [('compile',[options.cxx,*FLAGS,*extra,*inc,str(source),'-o',str(binary)]),
                             ('run',[str(binary),*args])]:
                try:
                    proc=subprocess.run(cmd,cwd=tmp,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,
                                        text=True,timeout=480,check=False)
                except (OSError,subprocess.TimeoutExpired) as exc:
                    print(f'FAIL {case} {step} {exc}',flush=True)
                    return dict(test=case,result='fail',step=step)
                if proc.returncode:
                    print(f'FAIL {case} {step} exit {proc.returncode}\n{proc.stdout[-2000:]}',flush=True)
                    return dict(test=case,result='fail',step=step,exit=proc.returncode)
            last=proc.stdout.strip().splitlines()
            note=last[-1][:240] if last else 'exit code 0'
            print(f'PASS {case} | {note}',flush=True)
            return dict(test=case,result='pass',source=source.name,sha256=digest(source),
                        argument=ARGS.get(case),defines=extra,last_line=note)

        with ThreadPoolExecutor(max_workers=options.jobs) as pool:
            results=list(pool.map(build,tasks))
    if data!={k:digest(surface/k) for k in FILES}:raise RuntimeError('Input changed during run')
    if inputs(tasks)!=source_digests or revision()!=commit:
        raise RuntimeError('Source or revision changed during run')
    passes=sum(x['result']=='pass' for x in results)
    print(f'{passes}/{len(tasks)} portable C++ checks. No Unreal or hardware claim.')
    if options.receipt:
        info=dict(kind='portable-r48-cxx',engine_run=False,compiler=version,flags=FLAGS,
                  checkout=commit,inputs=source_digests,data=data,tests=results,passed=passes)
        with options.receipt.open('x',encoding='utf-8',newline='\n') as f:
            f.write(json.dumps(info,indent=2,sort_keys=True)+'\n')
    return 0 if passes==len(tasks) else 1


if __name__=='__main__':
    cli=ArgumentParser(description=__doc__)
    cli.add_argument('passenger',type=Path,help='public scenic Passenger directory')
    cli.add_argument('--cxx',default='g++')
    cli.add_argument('--jobs',type=int,choices=range(1,9),default=1)
    cli.add_argument('--receipt',type=Path,help='a new JSON path')
    cli.add_argument('--case',action='append',choices=CASES,help='one or more named fixtures')
    args=cli.parse_args()
    if args.receipt and args.receipt.exists():cli.error('Choose a new receipt name')
    raise SystemExit(run(args))

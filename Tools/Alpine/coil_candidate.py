"""Build a private, extracted-only trial using the existing player's movement code.

The source project is read-only. The normal candidate excludes maps. A
separate verified transfer can add one local survey map. No saves, raw masters, key
files, launcher changes, network operations or compression of private assets.
Dry run unless --stage is explicit. Use a fresh local scratch destination.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil

import package_rail as trial

ROOT=trial.ROOT
MODULE=Path(trial.MODULE)
CHAR=Path('Content/Characters/ClassicCoil')
STATES='Idle Walk Run Jump Fall Land Grab Hang Climb Stretch Grapple Release Lift Coaster Ski'.split()
PALETTES='Classic Candy Ocean Galaxy Sunset Forest'.split()
REQUIRED={'SK_Coil','SK_Coil_Skeleton',*('AN_Coil_'+s for s in STATES),
          *('M_'+s for s in PALETTES),*('T_'+s for s in PALETTES),'T_Rubber_R','T_Rubber_N'}
SOURCE_EXT={'.cs','.h','.c','.cpp','.hpp','.inl','.inc','.ipp'}
ASSET_EXT={'.uasset','.ubulk','.uexp','.uptnl'}
REPARSE=0x400


def plain(p):
    """Reject linked roots and Windows junctions at every level."""
    if p.is_symlink() or (p.exists() and getattr(p.lstat(),'st_file_attributes',0)&REPARSE):
        raise ValueError('Use plain local files and directories without links or junctions')
    if os.name=='nt' and (str(p).startswith('\\\\') or any(c in str(p) for c in '&|<>^%!;"\r\n')):
        raise ValueError('Unsupported path for a Windows build')
    return p


def local(p):
    p=Path(os.path.abspath(p))
    for item in (p,*p.parents):plain(item)
    return p.resolve()


def files(root,where,ext):
    start=local(root/where)
    if not start.is_dir():raise ValueError('Missing private '+str(where))
    def collect(folder):
        for entry in sorted(folder.iterdir()):
            plain(entry)
            if entry.is_dir():
                if entry.name in {'.git','.vs','Saved','Binaries','Intermediate','AlpineRail'}:continue
                yield from collect(entry)
            elif entry.is_file() and entry.suffix.lower() in ext:
                if entry.stat().st_size<=0 and ext==ASSET_EXT:raise ValueError('Empty character package')
                yield entry.relative_to(root).as_posix(),entry
    yield from collect(start)


def normal(path):
    return path.read_text(encoding='utf-8-sig').replace('\r\n','\n').strip()


def alter_rules(raw,scenic=False):
    # Keep every existing native dependency and change only this copy.
    pattern=r'public\s+ElasticBandManV2\s*\(\s*ReadOnlyTargetRules\s+(\w+)\s*\)\s*:\s*base\s*\(\s*\1\s*\)\s*{'
    match=list(re.finditer(pattern,raw))
    if len(match)!=1 or 'EBM_RAIL_' in raw:raise ValueError('Unexpected module rule or existing railway trial')
    blocks=['PrivateDefinitions.Add("EBM_RAIL_TRIAL=1");',
            'PrivateDefinitions.Add("EBM_RAIL_COIL=1");']
    if '"ProceduralMeshComponent"' not in raw:
        blocks.append('PrivateDependencyModuleNames.Add("ProceduralMeshComponent");')
    if scenic:
        blocks.append('PrivateDefinitions.Add("EBM_RAIL_FOREST=1");')
        for dep in ('MeshDescription','StaticMeshDescription'):
            if '"'+dep+'"' not in raw:
                blocks.append('PrivateDependencyModuleNames.Add("'+dep+'");')
    pos=match[0].end()
    return (raw[:pos]+'\n        '+'\n        '.join(blocks)+'\n'+raw[pos:]+'\n').encode('utf8')


def inspect(source):
    src=local(source)
    descriptor=json.loads(plain(src/'ElasticBandManV2.uproject').read_text(encoding='utf-8-sig'))
    if not any(m['Name']=='ElasticBandManV2' for m in descriptor.get('Modules',())):
        raise ValueError('Expected the ElasticBandManV2 module')
    paths=dict(files(src,'Source',SOURCE_EXT))
    for name in ['EBMCoilAnim.h','EBMCoilAnim.cpp']:
        prop=(MODULE/name).as_posix()
        if prop not in paths:
            raise ValueError('Reviewed Classic Coil source is required. Check '+name)
        expected=normal(ROOT/'Tools/ClassicCoil'/name)
        allowed={expected}
        # Exact public native_smoke_adapter.py header transform from reviewed main.
        # No other changes or private source replacement are permitted.
        if name=='EBMCoilAnim.h':
            anchor='    void Drive(AEBMCharacter& Hero, float Dt, bool bSki);'
            if expected.count(anchor)!=1:raise ValueError('Unexpected reviewed smoke anchor')
            allowed.add(expected.replace(anchor,anchor+'\n    FName GetSmokeState() const { return Current; }\n    int32 GetSmokeClipCount() const { return Clips.Num(); }'))
        if normal(paths[prop]) not in allowed:
            raise ValueError('Reviewed Classic Coil source is required. Check '+name)
    for name in ['EBMWorld.cpp','EBMWorld.h','ElasticBandManV2.Build.cs']:
        if (MODULE/name).as_posix() not in paths:raise ValueError('Missing private module source '+name)
    if 'UEBMCoilAnim::Install' not in normal(paths[(MODULE/'EBMWorld.cpp').as_posix()]):
        raise ValueError('No approved character installer')
    if 'class ELASTICBANDMANV2_API AEBMCharacter' not in normal(paths[(MODULE/'EBMWorld.h').as_posix()]):
        raise ValueError('No approved native pawn')
    assets=dict(files(src,CHAR,ASSET_EXT))
    required={str((CHAR/(n+'.uasset')).as_posix()) for n in REQUIRED}
    missing=required-set(assets)
    if missing:raise ValueError('Missing character packages: '+', '.join(sorted(missing)))
    for f in assets.values():
        with f.open('rb') as handle:
            if handle.read(4)!=b'\xc1\x83\x2a\x9e' and f.suffix.lower()=='.uasset':
                raise ValueError('Expected loose Win64 Unreal asset data. Check '+f.name)
    return {**paths,**assets}


def digest(p):
    with p.open('rb') as stream:
        return hashlib.file_digest(stream,'sha256').hexdigest()


def derive(source,surface,destination,stage=False,scenic=False,seat=None,transfer=None):
    src,terrain,dst=map(local,(source,surface,destination))
    if dst.exists():raise ValueError('Destination must be new')
    if any(dst.is_relative_to(p) for p in (src,ROOT,terrain)):
        raise ValueError('Use an empty sibling folder outside both projects and the passenger data')
    if not dst.parent.is_dir():raise ValueError('Select an existing scratch parent')
    if any((parent/'.git').is_file() or (parent/'.git/HEAD').is_file() for parent in dst.parents):
        raise ValueError('No private trial in a source-controlled directory')
    if any((parent/'ElasticBandManV2.uproject').is_file() for parent in dst.parents):
        raise ValueError('Never nest a trial in an existing game project')
    private=inspect(src)
    rules=(MODULE/'ElasticBandManV2.Build.cs').as_posix()
    updated=alter_rules(normal(private.pop(rules)),scenic)
    public=trial.gather(terrain,polaris=True,scenic=scenic)
    public.pop('R48-FILES.json')
    # The public project supplies the trial configuration, mesh loader,
    # guarded launch scripts and game mode. Only the donor supplies the game
    # module implementation, targets and player. Never use mixed definitions.
    for name in list(public):
        if name.startswith('Source/') and '/AlpineRail/' not in name:
            if name not in private and name!=rules:raise ValueError('Missing donor target '+name)
            public.pop(name)
    public[rules]=updated
    for name in ('R48Coil.h','R48Footing.h'):
        public[(MODULE/'AlpineRail'/name).as_posix()]=(ROOT/'Tools/Alpine/CoilTrial'/name).read_bytes()
    public['PRIVATE-TEST.md']=(ROOT/'Tools/Alpine/CoilTrial/PRIVATE-TEST.md').read_bytes()
    if seat is not None:
        clip=local(seat)
        if (clip.name!='AN_Coil_R48Seat.fbx' or not clip.is_file() or clip.stat().st_nlink!=1 or
            not 90000<clip.stat().st_size<3000000 or clip.is_relative_to(src) or clip.is_relative_to(ROOT)):
            raise ValueError('Use only the new private AN_Coil_R48Seat.fbx export')
        data=clip.read_bytes()
        if (not data.startswith(b'Kaydara FBX Binary') or b'Geometry' in data or
            not all(key in data for key in (b'Armature',b'thigh_l',b'foot_r',b'AN_Coil_R48Seat'))):
            raise ValueError('Missing train-only animation identity')
        public['Pose/AN_Coil_R48Seat.fbx']=data
        public['prepare_seat.py']=(ROOT/'Tools/Alpine/CoilTrial/prepare_seat.py').read_bytes()
    if transfer is not None:transfer.augment(src,dst,public,private)
    sources={**public,**private}
    if len(sources)!=len(public)+len(private) or len({k.lower() for k in sources})!=len(sources):
        raise ValueError('Ambiguous staged file names')
    receipt=[]
    for name,content in sorted(sources.items()):
        if '..' in name or ':' in name or '\\' in name or name.startswith('/'):
            raise ValueError('Unsafe staged file name')
        if isinstance(content,Path):
            file=transfer.read_path(content) if transfer else content
            checksum=digest(file)
            size=file.stat().st_size
        else:
            checksum=trial.sha(content)
            size=len(content)
        receipt.append(dict(path=name,bytes=size,sha256=checksum))
    measure=sum(r['bytes'] for r in receipt)
    if shutil.disk_usage(dst.parent).free<measure+64*1024*1024:
        raise ValueError('Not enough space for the source trial')
    result=dict(schema=1,build=trial.FOLDER,engine='5.9',private=True,files=receipt)
    if scenic:result['scenic']=True
    if seat is not None:result['seat']='AN_Coil_R48Seat'
    if transfer is not None:result['transfer']=transfer.metadata
    if stage:
        dst.mkdir(mode=0o700,exist_ok=False)
        for item in receipt:
            content=sources[item['path']]
            target=dst/item['path']
            if transfer:target=transfer.write_path(target)
            target.parent.mkdir(parents=True,exist_ok=True)
            with target.open('xb') as out:
                if isinstance(content,Path):
                    input_file=transfer.read_path(content) if transfer else plain(content)
                    with input_file.open('rb') as inp:shutil.copyfileobj(inp,out)
                else:out.write(content)
            if digest(target)!=item['sha256']:raise IOError('Staging mismatch for '+item['path'])
        # Publish the local verification manifest only after the whole copy.
        with (dst/'R48-FILES.json').open('xb') as out:out.write(trial.encode(result))
    print('PRIVATE LOCAL TRIAL',('STAGED' if stage else 'DRY RUN'),len(receipt),'inputs',measure,
          'bytes and',len(STATES),'locomotion clips. No native launch.')
    return result


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('source',type=Path,help='Read-only private Classic Coil game project')
    cli.add_argument('surface',type=Path,help='Derived Passenger terrain directory')
    cli.add_argument('destination',type=Path,help='A new private local scratch directory')
    cli.add_argument('--stage',action='store_true',help='Create a new extracted local test folder')
    cli.add_argument('--scenic',action='store_true',
                     help='Include the independent woodland option and terrain finish')
    cli.add_argument('--seat',type=Path,help='Private animation-only FBX from rail_pose.py')
    args=cli.parse_args()
    derive(args.source,args.surface,args.destination,args.stage,args.scenic,args.seat)

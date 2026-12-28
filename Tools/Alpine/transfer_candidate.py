"""Stage one private copy for the existing High Ridge to R48 return trial.

No live project, external transfer, editing or elevation is needed. Only the
separate measurement copy supplies the fixed level and its local packages.
"""
import argparse
import json
import os
from pathlib import Path
import re
import sys

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import coil_candidate as candidate
import runtime_site as primary
import walk_site as walk
from capture_high_ridge import plain,sha
from runtime_site import regular

SOURCES=('R48Transfer.h','R48Transfer.cpp','R48LinkState.h')
MODULE=candidate.MODULE



def level_settings(text):
    """Reuse map-related collision and name redirects, never project startup settings."""
    allow={'/Script/Engine.CollisionProfile':{'Profiles','EditProfiles','DefaultChannelResponses',
                 'ProfileRedirects','CollisionChannelRedirects','EditProfile'},
           '/Script/Engine.Engine':{'ActiveGameNameRedirects','ActiveClassRedirects'},
           'CoreRedirects':{'ClassRedirects','StructRedirects','EnumRedirects','PropertyRedirects',
                            'FunctionRedirects','PackageRedirects'}}
    rows,section,header=[],'',False
    for line in text.splitlines():
        entry=line.strip()
        if entry.startswith('['):
            section=entry[1:-1] if entry.endswith(']') else ''
            header=False
        elif section in allow and '=' in entry and entry.split('=',1)[0].lstrip('+-!.').strip() in allow[section]:
            if not header:rows+=['','['+section+']']
            header=True
            rows.append(entry)
    return ('\n'.join(rows)+'\n').encode('utf-8')


def local_plugins(description,source):
    """Copy the enabled flags for the donor's known engine editor plugins."""
    allowed={'PythonScriptPlugin','EditorScriptingUtilities','ProceduralVegetationEditor'}
    project=json.loads(description)
    for entry in source.get('Plugins',[]):
        if entry.get('Name') in allowed and entry.get('Enabled') is True:
            project['Plugins'].append(dict(Name=entry['Name'],Enabled=True))
            allowed.remove(entry['Name'])
    return candidate.trial.encode(project)


class Connection:
    read_path=staticmethod(regular)
    write_path=staticmethod(primary.winio)

    def __init__(self,reference,copy,level,expected,walk_id,atlas=False):
        self.atlas=atlas
        if not re.fullmatch('[0-9a-f]{32}',walk_id):raise ValueError('Use the verified walk ID')
        self.copy=plain(copy)
        self.reference=plain(reference)
        path=regular(self.copy/f'Saved/R48/Walk-{walk_id}.seal')
        old=json.loads(path.read_bytes())
        if old['classification'] not in ('steeper_walk_diagnostic_only','gentle_inspection'):
            raise ValueError('Unknown approach')
        env=dict(EBM_R48_COPY=str(self.copy),EBM_R48_REFERENCE=str(self.reference),
                EBM_R48_LEVEL=level,EBM_R48_HASH=expected.lower(),EBM_R48_ID=walk_id,
                EBM_R48_ACCESS=old['access'],EBM_R48_PARENT=old['parent'],
                EBM_R48_CHOICE=str(old['choice']),EBM_R48_STEEP=str(int(
                    old['classification']=='steeper_walk_diagnostic_only')))
        previous={k:os.environ.get(k) for k in env}
        try:
            os.environ.update(env)
            source,_,data,seal,paths=walk.preflight()
        finally:
            for key,value in previous.items():
                if value is None:os.environ.pop(key,None)
                else:os.environ[key]=value
        if (not source.is_dir() or seal!=old or data!=regular(paths['path']).read_bytes() or
                walk.receipt(seal,paths)!=json.loads(regular(paths['json']).read_bytes())):
            raise ValueError('Keep the actual successful two-way walk intact')
        self.relative='Content/'+level[len('/Game/'):]+'.umap'
        self.metadata=dict(level=level,map_sha256=seal['map'],walk=walk_id,
            walk_sha256=sha(paths['json']),control=seal['control'],points=seal['points'],
            length_cm=seal['length_cm'],grade_pct=seal['max_grade_pct'],trial_only=True,
            accessible_walk_approved=False,placement_authorised=False)
        self.route=(f'R48C1 {level} {seal["map"]} {walk_id}\n'.encode('ascii')+
                    data.split(b'\n',1)[1])

    def augment(self,donor,destination,public,private):
        for root in (self.copy,self.reference):
            if destination==root or destination.is_relative_to(root) or root.is_relative_to(destination):
                raise ValueError('Use a new separate test destination')
        if donor==self.copy or donor.is_relative_to(self.copy):
            raise ValueError('Use the clean Classic Coil donor only, never a survey module')
        existing=regular(self.copy/self.relative)
        if sha(existing)!=self.metadata['map_sha256']:raise ValueError('Changed measured level')
        # The map can reference assets from different game regions. Retain
        # loose runtime dependencies only on this machine. Never include
        # another map, license file, key, raw export or personal settings.
        for path in primary.tree(self.copy/'Content'):
            name=path.relative_to(self.copy).as_posix()
            if name.startswith(('Content/Developers/','Content/Collections/','Content/RailTrial/')):
                continue
            if name!=self.relative and path.suffix.lower() not in candidate.ASSET_EXT:continue
            if name.startswith('Content/Characters/ClassicCoil/'):
                if name in private and candidate.digest(private[name])!=sha(path):
                    raise ValueError('The two Classic Coil donors differ. Do not overwrite either.')
                continue
            if name in public or name in private:raise ValueError('Conflicting package '+name)
            private[name]=path
        if self.relative not in private:raise ValueError('No verified level')
        if len([p for p in private if p.lower().endswith('.umap')])!=1:
            raise ValueError('Unexpected second map')
        rule=(MODULE/'ElasticBandManV2.Build.cs').as_posix()
        token=b'PrivateDefinitions.Add("EBM_RAIL_TRIAL=1");'
        if public[rule].count(token)!=1:raise ValueError('Missing native trial guard')
        public[rule]=public[rule].replace(token,token+b'\n        PrivateDefinitions.Add("EBM_RAIL_TRANSFER=1");')
        config='Config/DefaultEngine.ini'
        token=b'[/Script/EngineSettings.GameMapsSettings]\n'
        if public[config].count(token)!=1 or b'GameInstanceClass=' in public[config]:
            raise ValueError('Expected clean trial config')
        public[config]=public[config].replace(token,
            token+b'GameInstanceClass=/Script/ElasticBandManV2.R48TransferInstance\n')
        public[config]+=level_settings(regular(self.copy/config).read_text(encoding='utf-8-sig'))
        descriptor='ElasticBandManV2.uproject'
        public[descriptor]=local_plugins(public[descriptor],json.loads(
            regular(self.copy/descriptor).read_text(encoding='utf-8-sig')))
        for name in SOURCES:
            public[(MODULE/'AlpineRail'/name).as_posix()]=regular(HERE/'TransferTrial'/name).read_bytes()
        public[(MODULE/'AlpineRail/R48Pedestrian.h').as_posix()]=regular(
            HERE/'WalkTrial/R48Pedestrian.h').read_bytes()
        if self.atlas:
            import village_atlas
            self.metadata['atlas']=village_atlas.stage(MODULE,public,private)
        public['Content/RailTrial/R48Transfer.path']=self.route
        public['PRIVATE-TEST.md']=regular(HERE/'TransferTrial/PRIVATE-TEST.md').read_bytes()


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    for name in ('source','surface','destination'):cli.add_argument(name,type=Path)
    cli.add_argument('--reference',required=True,type=Path)
    cli.add_argument('--copy',required=True,type=Path)
    cli.add_argument('--level',required=True)
    cli.add_argument('--map-sha256',required=True)
    cli.add_argument('--walk',required=True)
    cli.add_argument('--seat',type=Path)
    cli.add_argument('--atlas',action='store_true',help='Use the reviewed #33 atlas in this High Ridge copy')
    cli.add_argument('--stage',action='store_true')
    args=cli.parse_args()
    link=Connection(args.reference,args.copy,args.level,args.map_sha256,args.walk,atlas=args.atlas)
    candidate.derive(args.source,args.surface,args.destination,stage=args.stage,
                     scenic=True,seat=args.seat,transfer=link)
    print('One private level,',link.metadata['points'],'walk points, max sampled grade',
          link.metadata['grade_pct'],'%. No source save or launch.')


if __name__=='__main__':main()

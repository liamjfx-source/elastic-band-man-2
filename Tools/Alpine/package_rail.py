"""Assemble a standalone UE 5.9 passenger test project, without private assets."""
import argparse
import hashlib
import json
from pathlib import Path
from zipfile import ZipFile,ZipInfo,ZIP_DEFLATED
from embed_rail import INCLUDE, PROFILE, ROOT, convert, profile_bytes

TRIAL=Path(__file__).parent/'NativeTrial'
MODULE='Source/ElasticBandManV2'
FOLDER='R48-Train-Trial'
RUNTIME=('AlpineRun.h','EBMGornergratRail.h','EBMGornergratRail.cpp','RailCoach.h',
         'RailData.h','RailInfrastructure.h','RailProfile.inl','RailMotion.h','RailJourneys.h','RailJourneys.inl',
         'RailCamera.h','RailVista.h','RailBoards.h','RailPlatforms.h','RailEntrance.h','RailEnds.h','RailProtection.h','RailTickets.h','RailEntry.h','RailTimetable.h')
GROUND=('R48Ground.h','R48Ground.cpp','R48SurfaceFormat.h','R48Stock.cpp','R48Stock.h','R48StockFormat.h','R48Finishes.h',
        'R48Lighting.h','R48ViewTour.h','R48ViewTour.inl','R48RunProfile.h','R48RunProfile.inl',
        'R48Controls.h','R48Controls.inl','R48Cab.h','R48Film.h','R48Film.inl','R48Deck.h','R48Deck.inl',
        'R48Chart.h','R48RouteUI.h','R48RouteUI.inl','R48ChartViews.inl','R48Panorama.inl')


def sha(data):
    return hashlib.sha256(data).hexdigest()


def encode(obj):
    return (json.dumps(obj,indent=2,ensure_ascii=False)+'\n').encode('utf-8')


def canonical(name,content):
    """Normalise public text before hashing. Preserve binary inputs exactly."""
    suffix=Path(name).suffix.lower()
    if suffix not in {'.h','.cpp','.cs','.inl','.ini','.md','.py','.ps1','.json','.uproject'}:
        return content
    lf=content.replace(b'\r\n',b'\n')
    return lf.replace(b'\n',b'\r\n') if suffix=='.ps1' else lf


def gather(base,polaris=False,scenic=False):
    if INCLUDE.read_text(encoding='ascii')!=convert():
        raise ValueError('Stale compiled profile. Review before shipping.')
    if any((TRIAL/f).is_symlink() for f in GROUND):
        raise ValueError('Unexpected symlink in surface loader')
    mesh=(base/'R48Ground.r48').read_bytes()
    report=json.loads((base/'R48Ground.json').read_bytes())
    if sha(mesh)!=report['digest'] or sha(profile_bytes(PROFILE))!=report['profile_sha256']:
        raise ValueError('Mismatched operating mesh or profile')
    if report['source_sha256']!=json.loads((ROOT/'Design/Alpine/rail_bed.json').read_bytes())['height_sha256']:
        raise ValueError('Unexpected operating surface')
    files={}
    for name in RUNTIME:
        rel=MODULE+'/AlpineRail/'+name
        files[rel]=(ROOT/rel).read_bytes()
    for name in GROUND:
        files[MODULE+'/AlpineRail/'+name]=(TRIAL/name).read_bytes()
    files[MODULE+'/ElasticBandManV2.Build.cs']=(TRIAL/'ElasticBandManV2.Build.cs').read_bytes()
    for name in ['Source/ElasticBandManV2Editor.Target.cs','Source/ElasticBandManV2.Target.cs',
                 MODULE+'/ElasticBandManV2.cpp']:
        files[name]=(ROOT/name).read_bytes()
    files['ElasticBandManV2.uproject']=encode({
        'FileVersion':3,'EngineAssociation':'5.9','Category':'Games',
        'Description':'R48 passenger railway trial. Isolated from the main game.',
        'Modules':[dict(Name='ElasticBandManV2',Type='Runtime',LoadingPhase='Default')],
        'Plugins':[dict(Name='ProceduralMeshComponent',Enabled=True),
                   # Prevent the Android file server editor writing per-host
                   # settings into the previously signed desktop trial config.
                   dict(Name='AndroidFileServer',Enabled=False)]})
    files['Config/DefaultEngine.ini']=(
        '[/Script/EngineSettings.GameMapsSettings]\n'
        'GameDefaultMap=/Engine/Maps/Entry\n'
        'GlobalDefaultGameMode=/Script/ElasticBandManV2.EBMGornergratMode\n\n'
        '[/Script/Engine.RendererSettings]\n'
        'r.DefaultFeature.AutoExposure=True\n'
        'r.DefaultFeature.MotionBlur=False\n'
        'r.DefaultFeature.Bloom=True\n'
        'r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=True\n'
    ).encode('ascii')
    files['Config/DefaultGame.ini']=(
        '[/Script/EngineSettings.GeneralProjectSettings]\n'
        'ProjectName=R48 Gornergrat Trial\n'
        'ProjectID=EA481BA2CB48AF37EC90EEA02C213748\n'
        'Description=Isolated Unreal passenger service trial\n').encode('ascii')
    files['Config/DefaultInput.ini']=(
        '[/Script/Engine.InputSettings]\n'
        'bCaptureMouseOnLaunch=False\n'
        'DefaultViewportMouseCaptureMode=CaptureDuringRightMouseDown\n'
    ).encode('ascii')
    files['Content/RailTrial/R48Ground.r48']=mesh
    if scenic:
        if not polaris:raise ValueError('The scenic comparison requires --polaris')
        from pack_forest import encode as forest,STAND,MASK,WOOD
        files['Content/RailTrial/R48Forest.r48f']=forest(mesh)
        for table in STAND,MASK:
            files['Provenance/'+table.name]=profile_bytes(table)
        for name in ('R48Forest.h','R48Forest.cpp','R48ForestFormat.h','R48Canopy.h','R48Scree.h'):
            if (WOOD/name).is_symlink():raise ValueError('Unexpected linked woodland code')
            files[MODULE+'/AlpineRail/'+name]=(WOOD/name).read_bytes()
        rules=MODULE+'/ElasticBandManV2.Build.cs'
        key=b'PrivateDefinitions.Add("EBM_RAIL_TRIAL=1");'
        if files[rules].count(key)!=1:raise ValueError('Check the scenic module rules')
        files[rules]=files[rules].replace(key,key+b'\n'
            b'        PrivateDependencyModuleNames.AddRange(new string[] { "MeshDescription", "StaticMeshDescription" });\n'
            b'        PrivateDefinitions.Add("EBM_RAIL_FOREST=1");')
    if polaris:
        from rail_finishes import verify as verify_finishes
        from rail_vehicle import encode as vehicle
        verify_finishes()
        payload,description=vehicle()
        files['Content/RailTrial/POLARIS.r48v']=payload
        files['Provenance/POLARIS.json']=encode(description)
        files['prepare_finishes.py']=(TRIAL/'prepare_finishes.py').read_bytes()
        files['Provenance/POLARIS.md']=(ROOT/'Design/Alpine/POLARIS.md').read_bytes()
    files['ride_movie.py']=(TRIAL/'ride_movie.py').read_bytes()
    files['START-HERE.md']=(TRIAL/'START-HERE.md').read_bytes()
    for name in ('Run-R48.ps1','Check-R48Log.ps1'):
        files[name]=(TRIAL/name).read_text(encoding='ascii').replace('\n','\r\n').encode('ascii')
    files['SOURCES.md']=(ROOT/'Design/Alpine/SOURCES.md').read_bytes()
    # Supply all ingredients of the ODbL derivative as machine-readable files.
    for name in ('routes_osm.json','route_guides.json','rail_profile.json'):
        files['Provenance/'+name]=profile_bytes(ROOT/'Art/Alpine/Data'/name)
    for name in ('rail_bed.json','PROFILE.md','SERVICE.md','STRUCTURES.md','COACH.md','WOODLAND.md'):
        files['Provenance/'+name]=(ROOT/'Design/Alpine'/name).read_bytes()
    files['Provenance/R48Ground.json']=encode(report)
    files={name:canonical(name,data) for name,data in files.items()}
    files['R48-FILES.json']=encode(dict(schema=1,build=FOLDER,engine='5.9',files=[
        dict(path=name,bytes=len(content),sha256=sha(content)) for name,content in sorted(files.items())]))
    return files


def package(base,output,polaris=False,scenic=False):
    if output.resolve().is_relative_to(ROOT):
        raise ValueError('Keep generated ZIPs and launch folders outside Git')
    files=gather(base,polaris,scenic)
    output.mkdir(parents=True,exist_ok=True)
    path=output/('R48-Scenic-Trial.zip' if scenic else 'R48-POLARIS-Trial.zip' if polaris else FOLDER+'.zip')
    with ZipFile(path,'w') as z:
        for name,content in sorted(files.items()):
            member=ZipInfo(FOLDER+'/'+name,(2026,12,24,0,0,0))
            member.create_system=3
            member.external_attr=0o100644<<16
            member.compress_type=ZIP_DEFLATED
            z.writestr(member,content)
    with ZipFile(path) as z:
        if z.testzip() is not None: raise ValueError('ZIP CRC failure')
        for name,content in files.items():
            if z.read(FOLDER+'/'+name)!=content: raise ValueError(name)
    print(path,len(files),'files',path.stat().st_size,'bytes',sha(path.read_bytes()))
    return path


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('surface',type=Path)
    parser.add_argument('output',type=Path)
    parser.add_argument('--polaris',action='store_true',help='Add the detailed LFS train and finishing tools')
    parser.add_argument('--scenic',action='store_true',help='Package forest and original tree geometry in a separate detailed build')
    args=parser.parse_args()
    package(args.surface,args.output,args.polaris,args.scenic)

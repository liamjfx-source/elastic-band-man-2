"""Build the optional High Ridge transfer view from the approved #33 atlas.

The existing controller, HUD and map data are read only. Project just the
normal atlas view into a transient controller so no live input, developer
travel, menus, character saves or historical map modes become active.
"""
from hashlib import sha256
from pathlib import Path

HERE=Path(__file__).resolve().parent
ORIGINAL=HERE.parent/'NativeQA/UnifiedAtlas'
ATLAS_REVISION='4958fb0d2f37279d66b9b61790e2f483eb1e662b'
VIEW='caccc9fe5baddc5a7d66053fca5f6ddbf040afa9c7a049e3fe35f299a12fbdfc'
PROJECTION='6f7235a0e8e2bde5f437f2b543c31a6e81852fb4fa56ed69ef5cfabc45dea603'
REQUIRED=('EBMUnifiedAtlas.h','EBMUnifiedAtlas.cpp','EBMMiniMapTravel.h','EBMCityCartography.h',
          'EBMDevAtlas.h','EBMMiniMapOverview.h')


def reviewed(path,digest):
    text=path.read_text(encoding='utf-8-sig')
    if sha256(text.encode()).hexdigest()!=digest:
        raise ValueError(f'Unreviewed atlas file {path.name}. Reconcile with #33 first.')
    return text


def once(text,token,patch):
    if text.count(token)!=1:raise ValueError('Unexpected atlas anchor '+token)
    return text.replace(token,patch)


def build():
    source=reviewed(ORIGINAL/'EBMUnifiedAtlas.cpp',VIEW)
    reviewed(ORIGINAL/'EBMUnifiedAtlas.h',PROJECTION)
    stub=(HERE/'TransferTrial/R48AtlasContext.inl').read_text(encoding='utf-8')
    # Source is hash-pinned. Only take helpers, transforms and the map.
    # The private player controller keeps its own unchanged input routing.
    includes,source=source.split('namespace {\n',1)
    includes=includes.replace('#include "EBM','#include "../EBM')
    colours,source=source.split('\n}\n\nvoid AEBMController::ResetUnifiedAtlas',1)
    camera='void AR48TransferController::ResetUnifiedAtlas'+source.split('void AEBMController::ClickUnifiedAtlas',1)[0]
    camera=camera.replace('AEBMController::','AR48TransferController::')
    camera=camera.replace('(P Delta)','(FVector2D Delta)').replace('Steps,P Pointer','Steps,FVector2D Pointer')
    camera=camera.replace('DevAtlasTarget.Reset();DevAtlasNotice.Reset();','AtlasNotice.Reset();')
    camera=camera.replace('\n{\n','\n{\n using namespace R48VillagePlot;\n')
    hud='void AR48TransferHUD::DrawUnifiedAtlas'+source.split('void AEBMHUD::DrawUnifiedAtlas',1)[1]
    hud=hud.split(' FString Bottom=',1)[0]
    hud=once(hud,'Cast<AEBMController>','Cast<AR48TransferController>')
    hud=once(hud,'\n{\n auto* PC=', '\n{\n using namespace R48VillagePlot;\n auto* PC=')
    bar='Button(V.Control(O,3),TEXT("ME"),Gold);'
    hud=once(hud,bar,bar+'\n if(O.Width>=292.)Button(railButton(O),TEXT("R48"),Gold);')
    before,after=hud.split(' TArray<const FEBMCityMapFeature*> Pins;',1)
    for key,value in [('includes',includes),('colours',colours),('camera',camera),
                      ('hud_start',before),('hud_end',' TArray<const FEBMCityMapFeature*> Pins;'+after)]:
        stub=once(stub,'// @atlas_'+key,value.rstrip())
    forbidden=('@atlas_', 'DevAtlasTarget','TickUnifiedAtlasSmoke','ClickDeveloperAtlas','DEV TELEPORT',
               'OpenLevel(', 'AddMovementInput(', 'SetActorLocation','UseTransfer(', 'RequestExit(',
               'AEBMController::','AEBMHUD::')
    if any(action in stub for action in forbidden) or stub.count('using namespace R48VillagePlot;')<7:
        raise ValueError('Unexpected behaviour in the isolated map')
    return ('// Rebuilt from #33 '+ATLAS_REVISION+'\n'+stub).encode()


def stage(module,public,private):
    """Add only new trial code and a local compile definition."""
    for name in REQUIRED:
        key=(module/name).as_posix()
        if key not in private:raise ValueError('Missing unified atlas dependency '+name)
        if name in ('EBMUnifiedAtlas.h','EBMUnifiedAtlas.cpp'):
            reviewed(private[key],PROJECTION if name.endswith('.h') else VIEW)
    script=build()
    rule=(module/'ElasticBandManV2.Build.cs').as_posix()
    token=b'PrivateDefinitions.Add("EBM_RAIL_TRANSFER=1");'
    updated=once(public[rule].decode('utf-8'),token.decode(),token.decode()+
                 '\n        PrivateDefinitions.Add("EBM_RAIL_ATLAS=1");').encode()
    names={'R48VillageAtlas.inl':script,'R48GateGuide.h':(HERE/'TransferTrial/R48GateGuide.h').read_bytes()}
    names['R48VillageReview.inl']=(HERE/'TransferTrial/R48VillageReview.inl').read_bytes()
    folder=module/'AlpineRail'
    extra={(folder/k).as_posix():v for k,v in names.items()}
    if set(extra)&(set(public)|set(private)):raise ValueError('Staged atlas files already present')
    public.update(extra)
    public[rule]=updated
    return dict(source=ATLAS_REVISION,view=VIEW,projection=PROJECTION,overlay=sha256(script).hexdigest())

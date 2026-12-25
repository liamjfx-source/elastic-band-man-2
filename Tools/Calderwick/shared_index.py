"""Export the placed city to Dot's existing shared atlas and minimap.

The C++ include is private to a verified package. It contains literal data
tables and short iteration loops so scene size does not grow the code block.
No editor work, additional map widget, fast travel or service activation.
"""
from pathlib import Path
import argparse
import hashlib
import json
import math
import re

ROOT=Path(__file__).resolve().parents[2]
ART=ROOT/'Art'/'Calderwick'
PREFIX='/Game/Maps/WoodlandScenery/Calderwick/AssetShowroomHostileCity_Calderwick_'

def read(path):return json.loads(path.read_text(encoding='utf-8-sig'))

def sha(path):
    h=hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda:stream.read(1048576),b''):h.update(block)
    return h.hexdigest()

def require(condition,why):
    if not condition:raise ValueError(why)

def verified(pack,record,review,level):
    work=pack.parent
    m=read(pack/'manifest.json')
    rev=m['revision']
    require(re.fullmatch('[A-Za-z0-9_]{2,22}',rev),'Unexpected revision')
    after=read(record)
    sign=read(review)
    require(bool(sign['reviewer'].strip()) and all(sign[k] is True for k in
        ('persistent_world_checked','geometry_verified','runtime_zermatt_clear','meridian_retained')),
        'Review current connected world, terrain, Zermatt, Meridian and geometry first')
    require(sign['receipt_sha256']==sha(record),'Changed placement receipt')
    require(m['layout_sha256']==sha(ART/'Calderwick.json') and m['route_sha256']==sha(ART/'Below.json'),
            'Expected the layout used to generate this package')
    require(after['manifest_sha256']==sha(pack/'manifest.json') and
            after['atlas_sha256']==m['atlas_sha256']==sha(pack/'atlas_cm.json'),'Mismatched atlas')
    for filename,key in [('request','request'),('survey','survey'),('probe','probe'),('runtime','runtime'),
                         ('live_profile','live_profile'),('site','fit')]:
        require(sha(work/(filename+'.json'))==m[key+'_sha256'],'Stale '+filename)
    root=work/('import_'+rev+'.json')
    initial=read(root)
    require(initial['manifest_sha256']==after['manifest_sha256'] and
            initial['source_sha256']==after['source_sha256']==m['source_sha256'] and
            initial['mesh_groups']==after['mesh_groups'] and all(after['mesh_groups'].get(k,0)>0 for k in
              ('Structure','Road','Ground')),'Placement does not correspond to import')
    lineage={root.name:sha(root)}
    package=PREFIX+rev
    require(initial['new_map']==package,'Unexpected import level')
    if initial['geometry_only']:
        file=work/('services_'+rev+'.json')
        second=read(file)
        require(second['geometry']==package and second['new_map']==package+'_Services','Wrong service overlay')
        package=second['new_map']
        lineage[file.name]=sha(file)
    require(lineage==after['lineage'],'Missing placement records')
    require(after['new_map']==sign['new_map']==package and
            level.as_posix().endswith('/Content/'+package[6:]+'.umap') and
            after['new_map_sha256']==sign['new_map_sha256']==sha(level),'Review the current saved map bytes')
    active=sign.get('services_verified') is True
    require(not active or after['host_enabled'] is True,'No active host for service pins')
    data=read(pack/'atlas_cm.json')
    require(data['schema']==2 and data['units']=='UE cm' and len(data['buildings'])==1277
            and len(data['roads'])==39 and len(data['districts'])==12
            and len(data['pins'])==after['pins'] and len(data['transport'])==10,'Incomplete district atlas')
    data.update(new_map=package,new_map_sha256=after['new_map_sha256'],manifest_sha256=after['manifest_sha256'],
                service_active=active)
    if not active:data['transport']=[]
    return data

def native(data):
    def label(text):return 'TEXT('+json.dumps(text,ensure_ascii=True)+')'
    def pt(p):
        require(len(p)==3 and all(math.isfinite(v) for v in p),'Invalid world point')
        return '{'+','.join(f'{v:.3f}' for v in p)+'}'
    lines=['// Calderwick. Exact recorded map SHA-256 '+data['new_map_sha256'],
     'static void CalderwickIndex(UWorld& World)', '{',
     '    if (World.GetPackage()->GetName() != '+label(data['new_map'])+') return;',
     '    bool Ground=false, Structures=false, Roads=false;',
     '    for (TActorIterator<AActor> It(&World); It; ++It)', '    {',
     '        if (!It->ActorHasTag(TEXT("EBM_CALDERWICK_WORLD"))) continue;',
     '        Ground |= It->ActorHasTag(TEXT("EBM_CALDERWICK_GROUND"));',
     '        Structures |= It->ActorHasTag(TEXT("EBM_CALDERWICK_STRUCTURE"));',
     '        Roads |= It->ActorHasTag(TEXT("EBM_CALDERWICK_ROAD"));',
     '        if (Ground && Structures && Roads) break;',
     '    }', '    if (!Ground || !Structures || !Roads) return;',
     '    struct FCWPoint { double X,Y,Z; FVector Position() const { return FVector(X,Y,Z); } };',
     '    struct FCWPlot { const TCHAR* Name; FCWPoint Corners[4]; };',
     '    static const FCWPlot Plots[] = {']
    for b in data['buildings']:
        require(len(b['points'])==4,'Missing corner')
        lines.append('        {'+label(b['label'])+',{'+','.join(pt(p) for p in b['points'])+'}},')
    lines.extend(['    };','    for (const auto& Plot : Plots)','    {',
        '        auto& E=Entries.AddDefaulted_GetRef();',
        '        E.Kind=Kind::Building; E.Category=TEXT("CalderwickBuilding"); E.Label=Plot.Name;',
        '        E.Center=FVector::ZeroVector;',
        '        for (int32 I=0; I<4; ++I) { E.Corners[I]=Plot.Corners[I].Position(); E.Center+=E.Corners[I]*.25; }',
        '    }',
        '    struct FCWLine { FCWPoint Point; double HalfWidth; };',
        '    struct FCWStreet { const TCHAR* Name; int32 First; int32 Count; };',
        '    static const FCWLine Nodes[] = {'])
    spans=[]
    first=0
    for road in data['roads']:
        points=road['points']
        require(len(points)>1 and len(points)==len(road['half_cm']),'Incomplete road')
        for p,w in zip(points,road['half_cm']):
            require(math.isfinite(w) and 300<=w<=430,'Invalid carriageway width')
            lines.append('        {'+pt(p)+','+f'{w:.4f}'+'},')
        spans.append('        {'+label(road['label'])+f',{first},{len(points)}'+'},')
        first+=len(points)
    lines.extend(['    };','    static const FCWStreet Streets[] = {',*spans,'    };',
        '    for (const auto& Street : Streets)','    {',
        '        for (int32 I=Street.First+1; I<Street.First+Street.Count; ++I)','        {',
        '            const auto& A=Nodes[I-1]; const auto& B=Nodes[I];',
        '            if (A.Point.X==B.Point.X && A.Point.Y==B.Point.Y) continue;',
        '            Ribbon(A.Point.Position(), B.Point.Position(), (A.HalfWidth+B.HalfWidth)*.5,',
        '                   Kind::Road, Street.Name, TEXT("CalderwickRoad"));',
        '        }','    }'])
    # Existing landmark actors already supply the 12 institutions and rim.
    existing={pin[0] for pin in data['pins']}
    for name,p,category in [*((n,q,'City') for n,q in data['districts']),*data['transport']]:
        if name in existing:continue
        lines.append('    Pin('+label(name)+','+label(category)+',FVector('+pt(p)[1:-1]+'));')
        existing.add(name)
    lines.append('}')
    return '\n'.join(lines)+'\n'

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ('pack','record','review','level','out'):parser.add_argument(name,type=Path)
    a=parser.parse_args()
    dest=a.out.resolve()
    require(not dest.is_relative_to(ROOT) and dest.is_relative_to(a.pack.resolve().parent),
            'Use a fresh output under the private work folder')
    data=verified(a.pack.resolve(),a.record,a.review,a.level.resolve())
    source=native(data)
    dest.mkdir(exist_ok=False)
    with (dest/'CalderwickShared.json').open('x',encoding='utf8') as f:
        json.dump(data,f,ensure_ascii=False,separators=(',',':'),allow_nan=False)
    (dest/'EBMCalderwickMapIndex.inl').write_text(source,encoding='utf8')

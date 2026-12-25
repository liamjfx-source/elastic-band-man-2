"""Build Meridian shared-world cartography from exact, physically installed source.
No UE import, placement, map mutation, or service activation is performed here.
"""
from pathlib import Path
import argparse
import hashlib
import json
import math

LAYOUT_SHA = '34b46c8bc6a7a4bc22c1130d5e1bf0c4dc2d60d9b40f9ccb138459422a7b696d'
GUIDE_SHA = '199ea6b2f3f6a128064bf0879d6c479b23a41735d2ec729dca45bb7ffd2c4352'
ROOT = Path(__file__).resolve().parents[2]

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def read(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))

def require(ok, label):
    if not ok:
        raise ValueError(label)

def generate(city, guide, manifest, receipt, *, active_map, manifest_sha, active_sha, site, site_sha, runtime):
    # A draft/baked layout alone cannot register a region on either map.
    require(manifest['layout_sha256'] == LAYOUT_SHA, 'Unpinned layout')
    provisional=(manifest.get('provisional_geometry_only') is True and manifest.get('preview') is True
                 and site.get('provisional_geometry_only') is True and site.get('corridor_reviewed') is False
                 and runtime.get('provisional_geometry_verified') is True)
    require(manifest['fit_sha256'] == site_sha and all(site.get(k) is True for k in
                ('resort_clear','footprint_clear')) and (site.get('corridor_reviewed') is True or provisional), 'Unreviewed site fit')
    require(not manifest.get('provisional_geometry_only') or provisional, 'Provisional geometry must be explicitly verified')
    services_active=not provisional and runtime.get('services_verified') is True
    require('/WoodlandScenery/' in active_map, 'Combined map would disable existing Zermatt runtime')
    require(receipt['manifest_sha256']==manifest_sha and receipt['new_map']==active_map
            and receipt['new_map_sha256']==active_sha, 'Wrong or changed placed world')
    require(receipt.get('new_actor_count',0)>0 and receipt.get('mesh_groups'), 'No native city meshes')
    require(runtime.get('new_map')==active_map and runtime.get('new_map_sha256')==active_sha
            and runtime.get('manifest_sha256')==manifest_sha
            and runtime.get('persistent_world_checked') is True
            and runtime.get('geometry_verified') is True
            and runtime.get('runtime_zermatt_clear') is True
            and runtime.get('survey_sha256')==manifest['survey_sha256'],
            'Native shared-world/geometry clearance not verified')
    o=manifest['origin_cm']; yaw=manifest['yaw']
    require(len(o)==3 and all(math.isfinite(a) for a in (*o,yaw)), 'Invalid transform')
    co,si=math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
    def world(p):
        x,y=p[:2]
        require(all(math.isfinite(t) for t in p), 'Nonfinite geometry')
        return [round(o[0]+100*(x*co-y*si),3),round(o[1]+100*(x*si+y*co),3),
                round(o[2]+100*(p[2] if len(p)>2 else 0),3)]
    def rect(at,yaw,d,w):
        c,s=math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
        return [world([at[0]+i*d*c/2-j*w*s/2,at[1]+i*d*s/2+j*w*c/2])
                  for i,j in ((-1,-1),(1,-1),(1,1),(-1,1))]
    out=[]
    def poly(kind,id,label,path,**kwargs):
        require(len(path)>=2,'Empty path')
        out.append(dict(id='meridian.'+id,kind=kind,label=label,points=[world(p) for p in path],**kwargs))
    def pin(kind,id,label,p,**kwargs):
        out.append(dict(id='meridian.'+id,kind=kind,label=label,points=[world(p)],**kwargs))
    require(manifest['roads'][:-1]==[dict(name=r['name'],half=r['half'],path=r['path']) for r in city['roads']],
            'Installed road data differs from pinned source')
    for i,r in enumerate(manifest['roads']):
        poly('road',f'road.{i}',r['name'],r['path'],width_cm=round(200*r['half'],2),
             closed=(city['roads'][i]['loop'] if i<len(city['roads']) else False))
    # Plot rectangles use the same centre/yaw/depth/width as native architecture.
    for b in city['buildings']:
        out.append(dict(id='meridian.building.'+b['id'],kind='building',label=b['id'],
                        points=rect(b['at'],b['yaw'],b['depth'],b['width']),
                        height_cm=round(100*b['height'],2),district=b['ward'],style=b['style'],
                        destination=False,teleport=False))
    for park in city['parks']:
        poly('park','park.'+park['name'],park['name'],park['outline'],closed=True)
    for key,name,x,y,_ in city['quarters']:
        pin('district','district.'+key,name,[x,y],teleport=False)
    require(guide['order']==[h['id'] for h in city['hubs']], 'Guide destination order changed')
    require(manifest['service']['hubs']==city['hubs'] and manifest['service']['air']==city['air'],
            'Service geometry differs from source')
    require(manifest['service']['navigation']==guide['nodes'], 'Street graph mismatch')
    for h in city['hubs']:
        out.append(dict(id='meridian.hub.'+h['id'],kind='building',label=h['name'],
                        points=rect(h['centre'],h['yaw'],32,34),destination=True,teleport=False))
        pin('destination',h['id'],h['name'],h['door'],teleport=False)
        pin('transport','stop.'+h['id'],h['name']+' street stop',h['stop'],teleport=False)
        if h['roof']:
            pin('transport','berth.'+h['id'],h['name']+' roof berth',h['berth']+[h['roof']],teleport=False)
    for i,a in enumerate(city['air']):
        poly('air_route',f'air.{i}',a['name'],[p+[a['height']] for p in a['path']],
             service_active=services_active,teleport=False)
    poly('boundary','terrain.extent','Meridian',city['outline'],closed=True)
    require(len({f['id'] for f in out})==len(out), 'Duplicate feature ID')
    # The shared renderer projects both maps from these same world-XY features;
    # do not treat sealed buildings or roof stops as valid teleport destinations.
    return dict(schema=1,region='Meridian',new_map=active_map,new_map_sha256=active_sha,
                manifest_sha256=manifest_sha,layout_sha256=LAYOUT_SHA,street_guide_sha256=GUIDE_SHA,
                provisional_geometry_only=provisional,features=out,street_guide=dict(order=guide['order'],legs=guide['legs'],
                nodes=[world(n[:2])[:2]+n[2:] for n in guide['nodes']]),
                service_active=services_active)

def emit_native_index(data):
    """Emit a C++ include beside EBMCityCartography.cpp (not an auto-patch).
    Only use this include after native receipt verification; road/plot pins and
    visible terrain are all from the exact placed map, never pretend teleports.
    """
    def txt(s):
        return 'TEXT(' + json.dumps(s,ensure_ascii=False) + ')'
    def vec(p):
        return 'FVector(' + ','.join(f'{v:.3f}' for v in p) + ')'
    out=['// Generated from a native-verified Meridian site; do not edit.',
         'static void MeridianIndex(UWorld& World) {',
         '  if (World.GetPackage()->GetName() != '+txt(data['new_map'])+') return;',
         '  bool Ground=false, Road=false, Structures=false;',
         '  for (TActorIterator<AActor> It(&World); It; ++It) {',
         '    Ground |= It->ActorHasTag(TEXT("EBM_MERIDIAN_GROUND"));',
         '    Road |= It->ActorHasTag(TEXT("EBM_MERIDIAN_ROAD"));',
         '    Structures |= It->ActorHasTag(TEXT("EBM_MERIDIAN_STRUCTURE"));',
         '  }','  if (!Ground || !Road || !Structures) return;']
    for f in data['features']:
        points=f['points'];label=txt(f['label'])
        if f['kind']=='building':
            out.append('  {auto& E = Entries.AddDefaulted_GetRef(); E.Kind=Kind::Building; E.Category=TEXT("MeridianBuilding"); E.Label='+label+'; E.Center=FVector::ZeroVector;')
            out.extend('  E.Corners['+str(i)+']='+vec(v)+'; E.Center+=E.Corners['+str(i)+']*.25;' for i,v in enumerate(points))
            out.append('  }')
        elif f['kind']=='road':
            pairs=list(zip(points,points[1:]))
            if f.get('closed') and points[-1]!=points[0]:
                pairs.append((points[-1],points[0]))
            out.extend('  Ribbon('+vec(a)+','+vec(b)+','+str(f['width_cm']/2)+',Kind::Road,'+label+',TEXT("MeridianRoad"));' for a,b in pairs if a[:2]!=b[:2])
        elif f['kind']=='district':
            out.append('  Pin('+label+',TEXT("City"),'+vec(points[0])+');')
        elif f['kind']=='transport' and data['service_active']:
            out.append('  Pin('+label+',TEXT("Transport"),'+vec(points[0])+');')
        elif f['kind']=='air_route' and data['service_active']:
            out.extend('  Ribbon('+vec(a)+','+vec(b)+',55.,Kind::Rail,'+label+',TEXT("MeridianAirRoute"));' for a,b in zip(points,points[1:]) if a[:2]!=b[:2])
        # Six hub destination pins are already installed as EBM_MAP_LANDMARK;
        # do not duplicate them. Park polygons retained in JSON for ground tile
        # shading. Air-route pins do not imply a developer teleport surface.
    out.append('}')
    return '\n'.join(out)+'\n'

def main():
    p=argparse.ArgumentParser(description=__doc__)
    for n in ('manifest','receipt','site','runtime','map_package','output'):
        p.add_argument(n,type=Path)
    p.add_argument('--native-index',type=Path)
    a=p.parse_args()
    layout=ROOT/'Art/Meridian/Meridian.json';guide=ROOT/'Art/Meridian/StreetGuide.json'
    require(sha(layout)==LAYOUT_SHA and sha(guide)==GUIDE_SHA,'Astra source bytes changed')
    receipt=read(a.receipt)
    expected=receipt['new_map']
    require(a.map_package.name==expected.split('/')[-1]+'.umap','Map package filename mismatch')
    data=generate(read(layout),read(guide),read(a.manifest),receipt,active_map=expected,
        manifest_sha=sha(a.manifest),active_sha=sha(a.map_package),site=read(a.site),
        site_sha=sha(a.site),runtime=read(a.runtime))
    with a.output.open('x',encoding='utf8') as f:
        json.dump(data,f,ensure_ascii=False,separators=(',',':'),allow_nan=False)
        f.write('\n')
    if a.native_index:
        with a.native_index.open('x',encoding='utf8') as f:
            f.write(emit_native_index(data))
    print('Shared atlas features:',len(data['features']),'street guide nodes:',len(data['street_guide']['nodes']))

if __name__=='__main__':
    main()

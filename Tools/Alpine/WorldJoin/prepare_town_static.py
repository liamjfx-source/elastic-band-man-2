"""Group real surveyed town shells into static art chunks; leave reserved interiors out."""
import argparse,json,math,hashlib
from pathlib import Path
from collections import defaultdict
import numpy as np
ANGLE=math.radians(35);C,S=math.cos(ANGLE),math.sin(ANGLE)
Z_OFFSET=121144.66;TILE=20000
MAIN=(-120000,-25800,240000,126600)
def world(p):
    q=p.copy().astype(float)
    x=p[...,0]*100.-31752.251453488374;y=-p[...,1]*100.+302000.
    q[...,0]=45500.+x*C-y*S;q[...,1]=126600.+x*S+y*C;q[...,2]=p[...,2]*100.+Z_OFFSET
    return q
def linear(rgb):
    a=np.array(rgb,float)/255.
    return np.where(a<=.04045,a/12.92,((a+.055)/1.055)**2.4)
def build(source,out):
    d=np.load(source,allow_pickle=False);tri=d["tri"];rows=d["records"];m=d["materials"];palette=np.array([tuple(bytes.fromhex(str(x))) for x in d["palette"]]);col=linear(palette)
    assert (len(rows),len(tri),len(d["windows"]))==(1309,293134,52684)
    groups=defaultdict(list);windows=defaultdict(list);chosen={};omitted=[];reserved=[];offset=0
    for row in rows:
        id_,count=map(int,row[:2]);p=world(tri[offset:offset+count])
        cc=col[m[offset:offset+count]];offset+=count
        lo=p.min((0,1));hi=p.max((0,1));mid=(lo+hi)*.5
        if lo[0]<=MAIN[2] and hi[0]>=MAIN[0] and lo[1]<=MAIN[3] and hi[1]>=MAIN[1]:
            omitted.append(id_);continue
        if id_==111194: # reserve the authored enterable station-hire replacement
            reserved.append(id_);continue
        key=tuple(np.floor(mid[:2]/TILE).astype(int))
        groups[key].append((id_,p,cc));chosen[id_]=key
    for v in d["windows"]:
        id_=int(v[5]);key=chosen.get(id_)
        if key is None:continue
        # Only near the station-town corridor; other shells retain their
        # surveyed shape and palette, not fictitious window holes.
        at=world(v[:3])
        if min(np.linalg.norm(at[:2]-np.array(q)) for q in [(-10471.77,146018.75),(-109941.38,200323.17)])>45000.:continue
        nx,ny=float(v[3]),-float(v[4]);normal=np.array([nx*C-ny*S,nx*S+ny*C,0])
        tangent=np.array([-normal[1],normal[0],0]);center=at+normal*4.
        points=[center-77*tangent-np.array([0,0,88]),center+77*tangent-np.array([0,0,88]),
                center+77*tangent+np.array([0,0,88]),center-77*tangent+np.array([0,0,88])]
        # Two-sided visual glass impression, no collision and no real openings.
        windows[key].append(np.array([points[:3],[points[0],points[2],points[3]]]))
    out.mkdir(exist_ok=False)
    manifest=[]
    for (i,j),items in sorted(groups.items()):
        p=np.concatenate([a[1] for a in items]);colors=np.repeat(np.concatenate([a[2] for a in items]),3,axis=0)
        origin=np.array([(i+.5)*TILE,(j+.5)*TILE,round(float(np.median(p[:,:,2]))/1000)*1000])
        key=f'ZTown_{i:+03}_{j:+03}'.replace('+','P').replace('-','N')
        def save(name,xyz,color,groups):
            verts=np.rint(xyz.reshape(-1,3)-origin).astype(np.int32)
            # Keep each face color constant, weld identical position/color only.
            value=np.column_stack((verts,np.rint(color*65535).astype(np.int32)))
            unique,inv=np.unique(value,axis=0,return_inverse=True)
            faces=inv.reshape(-1,3);keep=(faces[:,0]!=faces[:,1])&(faces[:,1]!=faces[:,2])&(faces[:,0]!=faces[:,2])
            faces=faces[keep]
            np.savez_compressed(out/(name+'.npz'),pos_cm=unique[:,:3],tri=faces.astype(np.int32),linear_rgb=unique[:,3:].astype(np.float32)/65535)
            manifest.append(dict(name=name,origin_cm=origin.tolist(),vertices=len(unique),triangles=len(faces),group_ids=groups,visual_only=name.endswith('_Windows')))
        save(key,p,colors,[a[0] for a in items])
        if windows[(i,j)]:
            a=np.concatenate(windows[(i,j)])
            colors=np.tile(linear([48,76,89]),(a.shape[0]*3,1))
            save(key+'_Windows',a,colors,[])
    doc=dict(schema=1,geometry="Actual swisstopo geometry, 35-degree world fit, illustrative window planes only",tiles=manifest,omitted_main_overlap=omitted,
             reserved_enterable_shop=reserved,groups=len(chosen),window_planes=sum(len(x) for x in windows.values()),
             triangles=sum(x["triangles"] for x in manifest),credit="Federal Office of Topography swisstopo")
    (out/'manifest.json').write_text(json.dumps(doc,indent=2));print(len(chosen),len(omitted),len(reserved),len(manifest),doc["triangles"],doc["window_planes"])
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('source',type=Path);p.add_argument('out',type=Path);a=p.parse_args();build(a.source,a.out)

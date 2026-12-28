"""Make a new 5 m test landscape around the R48 operational rail profile.

Only the corridor changes. The original 16 tiles are immutable. Cut-and-cover
is used in this game trial so a heightfield cannot block the player inside a
tunnel. The independent structural bodies and roofs follow the rail profile.
"""
import argparse
import hashlib
import json
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.spatial import cKDTree

import landscape
from embed_rail import PROFILE, profile_bytes
from staging import Z_SCALE, STEP, SPAN

PAD_Z=-58.
RAW_DIGEST='2fd74f13df1195cc8cb5f7f280e77c3f12b8199439a3e9c5c017fc1b26ca5d79'


def blend(r, a, b):
    t=np.clip((r-a)/(b-a),0.,1.)
    return 1.-t*t*(3.-2.*t)


def project(locations, pts):
    # Segment projection on both sides of the nearest control point.
    nearest=cKDTree(pts[:,:2]).query(locations)[1]
    candidates=np.column_stack((np.maximum(nearest-1,0),np.minimum(nearest,len(pts)-2)))
    anchors=pts[candidates]
    delta=pts[candidates+1]-anchors
    alpha=np.clip(np.sum((locations[:,None,:]-anchors[:,:,:2])*delta[:,:,:2],axis=2)/
                  np.sum(delta[:,:,:2]**2,axis=2),0.,1.)
    projections=anchors+alpha[:,:,None]*delta
    distances=np.linalg.norm(locations[:,None,:]-projections[:,:,:2],axis=2)
    row=np.arange(len(locations))
    best=np.argmin(distances,axis=1)
    return distances[row,best],projections[row,best,2],candidates[row,best],alpha[row,best]


def station_frame(points, stop):
    i=stop['index']
    v=points[i+1]-points[i-1]
    v/=np.linalg.norm(v[:2])
    return points[i],v


def shape(raw, profile):
    digest=hashlib.sha256(raw.astype('<u2').tobytes()).hexdigest()
    if digest!=RAW_DIGEST or profile['terrain_sha256']!=digest:
        raise ValueError('Wrong survey surface')
    points=np.asarray(profile['points_cm'],float)
    if not np.isfinite(points).all() or np.max(np.abs(points[:,:2]))>SPAN-8200.:
        raise ValueError('Invalid terrain envelope')
    x0,y0=np.floor((np.min(points[:,:2],axis=0)+SPAN-8500)/STEP).astype(int)
    x1,y1=np.ceil((np.max(points[:,:2],axis=0)+SPAN+8500)/STEP).astype(int)
    jj,ii=np.mgrid[y0:y1+1,x0:x1+1].reshape(2,-1)
    cells=np.column_stack((ii*STEP-SPAN,jj*STEP-SPAN))
    gap,z,segment,t=project(cells,points)
    was=(raw[jj,ii].astype(float)-32768.)*Z_SCALE
    designed=z+PAD_Z
    # Keep natural depressions under bridges. Hide transitions inside the
    # abutment zones and never raise ground through the deck.
    bridge=np.asarray([v=='bridge' for v in profile['structures']],float)
    fraction=(1.-t)*bridge[segment]+t*bridge[segment+1]
    desired=designed+fraction*np.minimum(0.,was-designed)
    weight=blend(gap,915.,np.minimum(4600.,2070.+np.abs(was-desired)*.85))
    height=was+(desired-was)*weight
    for stop in profile['stops']:
        origin,v=station_frame(points,stop)
        u=cells-origin[:2]
        along=u[:,0]*v[0]+u[:,1]*v[1]
        right=u[:,1]*v[0]-u[:,0]*v[1]
        platform=origin[2]+along*v[2]+PAD_Z
        # Cover approach, entire 12 m ramp, and the first 4 m beyond it
        # even with the least favourable rotation through a 5 m square.
        wx=blend(np.abs(along),2210.,4050.)
        wy=blend(np.maximum(right-2700.,-right-700.),0.,3300.)
        w=wx*wy
        # Prevent outlying blended pads from unnaturally lifting the rail.
        w[(gap<925.) & (np.abs(along)>2200.)]=0.
        height+=w*(platform-height)
    changes=np.rint(height/Z_SCALE+32768.)
    if np.min(changes)<=0 or np.max(changes)>=65535:
        raise ValueError('Landscape clipping')
    output=raw.copy()
    output[jj,ii]=changes.astype('<u2')
    return output


def sample(surface,xy,other=False):
    """Vectorised triangles on either possible heightfield diagonal."""
    pos=(np.asarray(xy)+SPAN)/STEP
    i,j=np.floor(pos).astype(int).T
    x,y=pos[:,0]-i,pos[:,1]-j
    a,b,c,d=(surface[j+v,i+u].astype(float) for u,v in [(0,0),(1,0),(0,1),(1,1)])
    if other:
        h=np.where(x+y<=1,a*(1.-x-y)+b*x+c*y,d*(x+y-1.)+b*(1.-y)+c*(1.-x))
    else:
        h=np.where(x>=y,a*(1.-x)+b*(x-y)+d*y,a*(1.-y)+c*(y-x)+d*x)
    return (h-32768.)*Z_SCALE


def audit(raw, surface, profile):
    pts=np.asarray(profile['points_cm'],float)
    steps=np.diff(pts,axis=0)
    n=16
    samples=(pts[:-1,None,:]+np.arange(n)[None,:,None]*steps[:,None,:]/n).reshape(-1,3)
    right=steps[:,[1,0]]*np.array([-1.,1.])
    right=np.repeat(right/np.linalg.norm(right,axis=1)[:,None],n,axis=0)
    low=1.e9
    high=-1.e9
    per_stop={}
    n_floor=0
    for other in (False,True):
        for y in (-200.,-132.5,-53.,0.,53.,132.5,200.):
            ground=sample(surface,samples[:,:2]+y*right,other)
            clearance=samples[:,2]-ground
            low=min(low,float(clearance.min()))
            high=max(high,float(clearance.max()))
            if float(clearance.min())<22.:
                k=int(np.argmin(clearance))
                raise ValueError(f"Rail clearance {low:.1f} cm at sample {k}/{n} and offset {y}")
        for stop in profile['stops']:
            origin,t=station_frame(pts,stop)
            # The outer 2.4 m ramp landing and both sides of the exit zone.
            ax,lat=np.meshgrid(np.linspace(1110.,1350.,13),np.linspace(1880.,2150.,10))
            ax=ax.ravel()
            area=origin[:2]+ax[:,None]*t[:2]+lat.reshape(-1,1)*[-t[1],t[0]]
            z=sample(surface,area,other)
            error=np.abs(z-(origin[2]+ax*t[2]+PAD_Z))
            peak=float(np.max(error))
            if peak>5.:
                raise ValueError(f"Ramp edge {stop['station']} {peak:.2f} cm")
            key=stop['station']
            per_stop[key]=round(max(per_stop.get(key,0.),peak),3)
            n_floor+=len(area)
    return dict(schema=1,source_height_sha256=RAW_DIGEST,
                height_sha256=hashlib.sha256(surface.astype('<u2').tobytes()).hexdigest(),
                changed_vertices=int(np.sum(surface!=raw)),total=int(surface.size),
                track_samples=len(samples)*7*2,landing_samples=n_floor,
                rail_clearance_cm=[round(low,3),round(high,3)],
                max_ramp_mismatch_cm=per_stop,rail_datum_cm=PAD_Z,
                notice='Federal Office of Topography swisstopo. See SOURCES.md. Route © OpenStreetMap contributors under ODbL 1.0.')


def export(folder):
    if folder.resolve().is_relative_to(landscape.ROOT):
        raise ValueError('Export to a separate staging folder')
    folder.mkdir(parents=True,exist_ok=True)
    raw=landscape.verify()
    profile=json.loads(PROFILE.read_bytes())
    data=shape(raw,profile)
    report=audit(raw,data,profile)
    image=folder/'Zermatt_R48_4033.png'
    Image.fromarray(data).save(image)
    if not np.array_equal(landscape.load_height(image,4033),data):
        raise ValueError('Height bytes did not round-trip')
    report['png_sha256']=landscape.sha(image)
    report['profile_sha256']=hashlib.sha256(profile_bytes(PROFILE)).hexdigest()
    (folder/'rail_bed.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8')
    print(report)
    return report


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    export(cli.parse_args().folder)

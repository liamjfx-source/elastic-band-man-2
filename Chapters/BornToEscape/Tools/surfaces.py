"""Generate tileable chapter-owned albedo, ambient/roughness/metal and DirectX tangent normals.
No art downloads. Physical UV units are one metre except for the monitor and HUD.
"""
import argparse
import hashlib
import json
from pathlib import Path
import sys
import numpy as np
from PIL import Image

STYLES = "Steel Brass Paint Lacquer Rubber Timber Brick Slate Tile Cloth Skin Paper Foliage Frost Glass Glow Bulb Beam Foam Water TV Snow".split()
SAMPLES = (512, 512, 512, 512, 256, 1024, 1024, 512, 512, 256, 256, 256, 256, 512, 256, 0, 0, 0, 256, 512, 0, 256)
ROUGH = (.385, .27, .42, .29, .59, .45, .81, .27, .3, .85, .62, .77, .69, .32, .12, 0, 0, 0, .58, .16, 0, .45)
METAL = (.77, .86, .29, .14, .04, 0, 0, .13, .073, 0, 0, 0, 0, .25, .08, 0, 0, 0, 0, .19, 0, 0)


def sat(a):
    return np.clip(a, 0., 1.)


def smooth(x):
    t = sat(x)
    return t*t*(3.-2.*t)


def construct(i, n):
    rng = np.random.default_rng(918013 + i)
    y, x = (np.indices((n, n), dtype=np.float32) + .5)/n

    def field(cx, cy=None):
        cy = cy or cx
        data = rng.random((cy, cx), dtype=np.float32)
        xx, yy = x * cx, y * cy
        a, b = xx.astype("i4"), yy.astype("i4")
        u, v = smooth(xx-a), smooth(yy-b)
        return ((1.-u)*data[b, a]+u*data[b, (a+1)%cx])*(1.-v) + (
            (1.-u)*data[(b+1)%cy, a]+u*data[(b+1)%cy, (a+1)%cx])*v

    def detail(f=4):
        return sum(w * (field(f*(2**j))-.5) for j, w in enumerate((.54, .26, .13, .07)))

    large, grain = detail(), detail(26)
    tooth = rng.random((n, n), dtype=np.float32)-.5
    stain = smooth((large + .12*tooth + grain*.39 - .092) * 6.5)
    rough = ROUGH[i] + .33*grain + .105*tooth + .17*large
    metal = METAL[i] + grain*.082
    cavity = .936 + .058*tooth + .078*grain
    brightness = .878 + .43*large + .248*grain + .076*tooth
    height = .00072*grain + .00021*tooth
    shift = np.zeros((n,n), dtype=np.float32)
    if i in (0,1,2,3,7):
        # Fine tool marks, crossing scratches and worn enamel islands.
        scores = np.zeros((n,n), dtype=np.float32)
        for j in range(104):
            a = rng.uniform(-.69,.69) + (j%3==0)*1.54
            long = rng.uniform(.011,.133)
            c = (x-rng.random()+.5)%1.-.5
            d = (y-rng.random()+.5)%1.-.5
            u, v = c*np.cos(a)+d*np.sin(a), d*np.cos(a)-c*np.sin(a)
            score = smooth((long-np.abs(u))/long)*smooth((.00185-np.abs(v+.03*u*u))/.00172)
            scores = np.maximum(scores,score)
        brush = field(n, 18)-.5
        wear = smooth((grain*.69+large*.52+.126*tooth-.266)*30.)
        patina = stain*.8
        # Smudged contact prints change the highlight, not the underlying dye.
        finger = np.zeros_like(x)
        for cx, cy, a in [(.218,.629,.44),(.297,.63,-.16),(.417,.311,.77),(.69,.81,-.23)]:
            u, v = x-cx, y-cy
            r = np.hypot((u*np.cos(a)+v*np.sin(a))*1.31, v*np.cos(a)-u*np.sin(a))
            finger += smooth((.045-r)*41.) * (.5+.5*np.sin(r*1020.+grain*7.))
        brightness += .106*brush-.18*patina-.264*wear+.244*scores
        rough += .048*brush+.22*patina-.19*scores+.33*finger
        metal = metal*(1.-patina*.47)+wear*.29
        height += .00014*brush - .0018*wear-.00088*scores
        shift = wear+.32*patina
        if i==7:
            pools = smooth((large+.078)*4.77)
            rough = rough*(1.-pools)+pools*(.105+.13*grain)
            brightness *= .96-.27*pools
            height *= (1.-.69*pools)
    elif i==5:
        # Boards deliberately run in the long UV axis, with old saw tracks.
        rings = np.sin(x*2*np.pi*28+large*11+field(32,3)*4)
        fibres = field(421,13)-.5
        growth = field(167,12)-.5
        brightness += rings*.073 + .269*fibres+.296*growth-.136*stain
        rough += .092*growth + .096*stain
        height += .00051*growth+.00039*fibres+np.sin(y*132*2*np.pi)*.000053
        for a,b in ((.28,.36),(.76,.21),(.451,.867)):
            knot = np.hypot((x-a)*1.34,(y-b)*.64)
            brightness -= smooth((.091-knot)*13.)*(.26+.096*np.sin(412*knot+grain))
    elif i in (6,8):
        rows, columns = ((7,3) if i==6 else (5,5))
        v = y * rows
        u = x * columns + ((np.floor(v)%2)*.5 if i==6 else 0.)
        edge = np.minimum(np.minimum(v%1.,1.-v%1.)/rows,
                          np.minimum(u%1.,1.-u%1.)/columns)
        grout = 1.-smooth((edge-.0013+.0031*grain)/(.0062 if i==6 else .0035))
        variety = rng.random((rows,columns))[v.astype(int), u.astype(int)%columns]-.5
        brightness += variety*(.273 if i==6 else .078)-grout*.283
        height += (.0049 if i==6 else .0023)*(1.-grout)+grain*(.00257 if i==6 else .00011)
        cavity -= .261*grout
        rough += .28*grout
        shift = stain*.361
    elif i==9:
        weave = np.sin(2*np.pi*71*x)*np.sin(2*np.pi*71*y)
        height += weave*.00053
        brightness += weave*.085
    elif i in (13,14):
        # Rain and fingerprints are visible at the edge of the containment glass.
        rivulets = smooth((field(219,10)+grain*.137-.72)*5.)
        beads = smooth((field(177,116)-.81)*5.)
        height += beads*.00186+rivulets*.00101
        rough += .241*stain-.095*rivulets
        brightness += beads*.134-.089*rivulets
    elif i==19:
        height = .033*field(7,17)+.019*field(28,47)+.005*field(91,89)+.004*grain
        brightness += grain*.34
        rough = .122+.19*grain+.115*large
    elif i==21:
        brightness = .46+.62*tooth+.45*(field(3,n)-.5)
    if i in (4,10,11,12):
        brightness = .963+grain*.13+tooth*.025
        height *= .45
    dx=(np.roll(height,-1,axis=1)-np.roll(height,1,axis=1))*n*.5
    dy=(np.roll(height,-1,axis=0)-np.roll(height,1,axis=0))*n*.5
    normal = np.stack([-dx,dy,np.ones_like(x)],axis=2)
    normal = .5+.5*normal/np.linalg.norm(normal,axis=2,keepdims=True)
    tint = np.stack([brightness,brightness-.067*shift,brightness-.165*shift],axis=2)
    orm = np.stack([cavity,rough,metal],axis=2)
    return {"C":sat(tint)**(1./2.2),"ORM":sat(orm),"N":normal}


def main(dest, limited=False):
    dest.mkdir(parents=True,exist_ok=False)
    result={"format":1,"styles":STYLES,"files":{}}
    for i,(name,size) in enumerate(zip(STYLES,SAMPLES)):
        if not size:
            continue
        n=min(256,size) if limited else size
        for suffix, pixels in construct(i,n).items():
            out=dest/f"T_{name}_{suffix}.png"
            Image.fromarray((sat(pixels)*255+.5).astype("uint8")).save(out,compress_level=4)
            result["files"][out.name]=[n,hashlib.sha256(out.read_bytes()).hexdigest()]
        print(name,n,flush=True)
    result["small"]=limited
    result["numpy"]=np.__version__
    result["pillow"]=Image.__version__
    result["python"]=list(sys.version_info[:3])
    (dest/"maps.json").write_text(json.dumps(result,indent=2),encoding="utf8")


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("dest",type=Path)
    parser.add_argument("--limited",action="store_true")
    args=parser.parse_args()
    main(args.dest,args.limited)

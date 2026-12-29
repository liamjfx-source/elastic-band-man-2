"""One unrolled rubber quarter per style, metres along Unreal +X.

The four cubic sections are joined at runtime. Each end has the same
rolled cross-section, material accents and UV seam. No caps inside a bend.
"""
from math import cos, sin, tau

# Primary face, edge, inset, glint, section width and depth.
STYLES={
    'Sun':('sun','swift','sapphire','lamp',.0154,.0119),
    'Aurora':('ice','ocean','skylark','mint',.018,.0138),
    'Kite':('mint','lagoon','ocean','ivory',.0146,.0113),
    'Hammer':('swift','red','joint','sun',.019,.016),
    'Shuttle':('sapphire','indigo','ice','skylark',.0135,.0098),
}


def pattern(name,k,j):
    main,edge,inlay,light,*_=STYLES[name]
    row=j%8
    if not k or k==23:
        return edge if row in (2,3,4,5) else main
    if name=='Sun':
        if k in (9,10,15):return inlay
        if k in (11,12):return light
        return edge if row in (3,4) else main
    if name=='Aurora':
        across=(j-k//3)%8
        return (inlay,light,main,main,edge,edge,main,main)[across]
    if name=='Kite':
        # Shallow inset chevrons point in the direction of the winding.
        band=(k+abs(row-4))%11
        return inlay if band<2 else light if band==2 else edge if row==0 else main
    if name=='Hammer':
        if k in (3,7,16,20):return inlay
        if 3<k<7 or 16<k<20:return light
        return edge if row in (0,1,7) else main
    return (light if k in (7,8,15,16) else inlay) if row in (0,4) else edge if row in (3,5) else main


def make(forms):
    out={}
    for name,(*_,w,h) in STYLES.items():
        section=forms.Mesh()
        previous=None
        for i in range(25):
            t=i/24
            # Raised wraps and a slight rib in the short edge of the loop.
            swell=1.+(.115 if name=='Hammer' and i in (4,5,6,17,18,19)
                      else .038*sin(t*tau*3)**2)
            shape=[]
            for j in range(16):
                a=tau*j/16
                lip=1.+(.08 if j%8 in (3,5) else 0.)
                shape.append((t,w*swell*cos(a),h*swell*lip*sin(a)))
            if previous:
                colours=tuple(pattern(name,i-1,j) for j in range(16))
                section.band(previous,shape,colours,panels=True)
            previous=shape
        out[name]=section
    return out


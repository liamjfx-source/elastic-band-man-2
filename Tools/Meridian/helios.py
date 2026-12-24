"""Helios lookout. A meter-scale rooftop landmark built from original forms.

The near edge of the flight circle is at X=-7.60. The observation gallery,
instrument, sails and seats stay behind that edge, clear of the lift gate.
"""
from math import cos,sin,tau,pi
from pathlib import Path
from forms import Mesh, Parts, PAINT, GLOW, circle, ring, add, mul, norm

def planet(m,centre,radius,colour,segments=16):
    loops=[]
    for i in range(11):
        a=(i/10-.5)*pi*.986
        shape=circle(radius*cos(a),radius*cos(a),segments)
        loops.append(ring(shape,centre[2]+radius*sin(a),centre[0],centre[1]))
    m.loft(loops,colour)

def orbit(m,origin,r,width,roll,tilt,pigment,satellite):
    # An inclined brass orbital ring rather than a flat decal.
    xaxis=(cos(roll),sin(roll),0)
    yaxis=(-sin(roll)*cos(tilt),cos(roll)*cos(tilt),sin(tilt))
    normal=(sin(roll)*sin(tilt),-cos(roll)*sin(tilt),cos(tilt))
    def radial(angle):return add(mul(xaxis,cos(angle)),mul(yaxis,sin(angle)))
    sections=[]
    for i in range(65):
        direction=radial(tau*i/64)
        centre=add(origin,mul(direction,r))
        sections.append([add(centre,add(mul(normal,u),mul(direction,v))) for u,v in circle(width,width,6)])
    # Circumference is continuous. No caps at the join.
    m.loft(sections,pigment,False)
    if satellite:
        p=add(origin,mul(radial(satellite),r))
        planet(m,p,.23,'copper',12)
        m.tube(origin,p,.019,'bronze',6)

def lookout():
    kit=Parts()
    structure=kit['Structure'];view=kit['Glass'];trim=kit['Detail']
    # Rounded gallery opens towards +X. Clear path between the open central
    # doorway, ring and lift on the negative Y edge of the deck.
    structure.slab((-12.18,0,.064),(5.75,15.92,.128),.78,'marble')
    structure.slab((-12.15,0,3.94),(6.46,16.4,.38),1.02,'ceramic')
    trim.slab((-12.15,0,4.16),(6.27,16.2,.085),.95,'bronze')
    for s in (-1,1):
        view.box((-12.24,s*7.68,1.88),(5.27,.055,3.72),'glass')
        for x in (-14.89,-12.22,-9.52):
            structure.box((x,s*7.68,1.9),(.115,.16,3.8),'bronze')
        view.box((-9.52,s*4.81,1.88),(.041,5.61,3.72),'glass')
        for y in (2.,3.88,5.82):
            structure.box((-9.52,s*y,1.88),(.14,.135,3.74),'bronze')
        for i in (1,2,3):
            y=s*(i*2.16)
            trim.tube((-12.18,y,3.705),(-12.18,y,3.765),.57,'bronze',24)
            trim.tube((-12.18,y,3.684),(-12.18,y,3.714),.49,'lamp',24)
        structure.slab((-13.44,s*4.9,.379),(.92,3.68,.506),.19,'timber')
        structure.slab((-13.75,s*4.9,.846),(.22,3.68,.74),.09,'sofa')
        structure.slab((-13.42,s*4.9,.704),(.89,3.68,.146),.23,'sofa')
        # Sails grow out of the deck. Taper towards a point and turn inward.
        sections=[]
        rail=[]
        for i in range(22):
            t=i/21
            x=-12.76+1.01*t
            y=s*(10.07+2.12*sin(t*pi)-4.43*t*t)
            z=t*(24.6 if s<0 else 30.3)
            rx=2.21*(1.-t**2.6)+.064
            ry=(1.42+1.27*sin(t*pi))*(1.-t**1.48)+.058
            sections.append(ring(circle(rx,ry,20),z,x,y))
            rail.append((x+rx,y,z))
        structure.loft(sections,'ceramic')
        for a,b in zip(rail,rail[1:]):trim.tube(a,b,.055,'sun',6)
        # Copper reveals frame the glazed shaft between the two white vanes.
        for i in range(1,6):
            y=s*(7.7-i*.68)
            cap=7.1+(6-i)*2.4
            structure.tube((-14.38,y,4.21),(-13.32,y,cap),.122,'alloy',8,.061)
            trim.tube((-14.25,y,4.21),(-13.19,y,cap),.032,'bronze',6)
        for y in (12.4,14.18):
            structure.slab((-4.79,s*y,.32),(4.21,1.19,.64),.52,'ceramic')
            for i in range(6):
                xx=-6.36+.61*i
                trim.tube((xx,s*y,.56),(xx+.09,s*y,.965+.18*(i%3)),.31,
                          ('cedar','fern','orchard')[i%3],8,.26)
    view.box((-14.88,0,1.91),(.055,15.38,3.74),'glass')
    for i in range(-3,4):
        structure.box((-14.91,i*2.22,1.91),(.125,.104,3.82),'bronze')
    # Brass observatory instrument over the gallery with a sun and three orbits.
    centre=(-12.18,0,8.92)
    structure.tube((-12.18,0,4.2),centre,.35,'bronze',20,.126)
    for i in range(4):
        trim.hoop((-12.18,0,4.32+i*.184),2.32-i*.33,2.18-i*.33,.135,'gold',40)
    planet(structure,centre,1.039,'sun',32)
    for i,(r,roll,tilt) in enumerate(((2.09,0,.72),(2.78,.55,1.17),(3.36,.16,1.46),(3.84,1.59,.33))):
        orbit(structure,centre,r,.041,roll,tilt,'bronze' if i%2 else 'gold',.95+i*1.81)
    return kit

def export():
    root=Path(__file__).resolve().parents[2]/'Art'/'Meridian'/'Helios'
    root.mkdir(parents=True,exist_ok=True)
    kit=lookout()
    colours=set()
    obj=['# Helios roof gallery | metres | origin = roof centre','mtllib Helios.mtl']
    start=1
    for group,m in kit.items():
        obj.append('o '+group)
        obj.extend('v %.5f %.5f %.5f'%(x,-y,z) for x,y,z in m.points)
        obj.extend('vt %.5f %.5f'%uv for uv in m.uv)
        current=None
        for a,b,c in m.faces:
            material=m.colours[a]
            colours.add(material)
            if current!=material:obj.append('usemtl '+material);current=material
            obj.append('f '+' '.join(f'{start+i}/{start+i}' for i in (a,c,b)))
        start+=len(m.points)
    material_lines=[]
    for key in sorted(colours):
        base=tuple((x/255.)**2.2 for x in bytes.fromhex(PAINT[key]))
        material_lines+=['newmtl '+key,'Kd %.5f %.5f %.5f'%base,'Ks .34 .36 .37','Ns 101',
                         'Ke %.5f %.5f %.5f'%tuple(v*GLOW.get(key,0) for v in base),
                         'd 0.23' if key=='glass' else 'd 1','']
    (root/'Helios.obj').write_text('\n'.join(obj)+'\n',encoding='ascii')
    (root/'Helios.mtl').write_text('\n'.join(material_lines),encoding='ascii')

if __name__=='__main__':export()

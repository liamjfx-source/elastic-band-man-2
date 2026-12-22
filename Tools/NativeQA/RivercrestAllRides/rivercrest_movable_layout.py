"""Mobile assemblies split from first-party Rivercrest dry ride artwork."""
import math as _dm
from collections import defaultdict as _dd
_dry_folder='Rivercrest East'
def _dv_add(a,b):
 return tuple(x+y for x,y in zip(a,b))

def _dv_mul(v,s):
 return tuple(x*s for x in v)

def _dv_cross(a,b):
 return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])

def _dv_unit(a):
 return _dv_mul(a,1/max(1e-8,_dm.sqrt(sum(v*v for v in a))))

def _dv_circle(x,y,z,r,t):
 return (x+r*_dm.cos(t),y+r*_dm.sin(t),z)

class _DryAssembly:
 # Batched per material, keeping actor count well below a one-actor-per-part build.
 def __init__(self,key):
  self.key=key
  self.parts=_dd(lambda:([],[]))
 def add(self,mat,pts,tris):
  verts,faces=self.parts[mat]
  k=len(verts)
  verts.extend(pts)
  faces.extend((a+k,c+k,b+k) for a,b,c in tris)
 def ring(self,mat,center,r0,r1,z0,z1,n=20):
  x,y,z=center
  if r0==0:
   self.tube(mat,(x,y,z+z0),(x,y,z+z1),r1,r1,n)
   return
  pts=[_dv_circle(x,y,z+h,r,_dm.tau*j/n) for h,r in ((z0,r0),(z0,r1),(z1,r0),(z1,r1)) for j in range(n)]
  tr=[]
  for i in range(n):
   j=(i+1)%n
   tr.extend([(i,j,n+i),(j,n+j,n+i),(2*n+i,3*n+i,2*n+j),(2*n+j,3*n+i,3*n+j),
              (i,2*n+i,j),(j,2*n+i,2*n+j),(n+i,n+j,3*n+i),(n+j,3*n+j,3*n+i)])
  self.add(mat,pts,tr)
 def tube(self,mat,p,q,r0,r1=None,n=12):
  r1=r0 if r1 is None else r1
  axis=_dv_unit(tuple(y-x for x,y in zip(p,q)))
  guide=(0,0,1) if abs(axis[2])<.96 else (0,1,0)
  f=_dv_unit(_dv_cross(guide,axis))
  v=_dv_cross(axis,f)
  pts=[_dv_add(center,_dv_add(_dv_mul(f,r*_dm.cos(theta)),_dv_mul(v,r*_dm.sin(theta))))
       for (center,r) in ((p,r0),(q,r1)) for theta in (_dm.tau*j/n for j in range(n))]
  pts.extend([p,q])
  tr=[]
  for i in range(n):
   j=(i+1)%n
   tr.extend([(i,j,n+i),(j,n+j,n+i),(2*n,j,i),(2*n+1,n+i,n+j)])
  self.add(mat,pts,tr)
 def prism(self,mat,p,sz,yaw=0):
  if min(sz)<=0:return
  x,y,z=p;dx,dy,dz=(q*.5 for q in sz)
  c=_dm.cos(yaw);s=_dm.sin(yaw)
  pts=[(x+a*c-b*s,y+a*s+b*c,z+h) for h in (-dz,dz) for a,b in ((-dx,-dy),(dx,-dy),(dx,dy),(-dx,dy))]
  tr=[(0,2,1),(0,3,2),(4,5,6),(4,6,7)]
  for i in range(4):
   j=(i+1)%4
   tr.extend(((i,j,i+4),(j,j+4,i+4)))
  self.add(mat,pts,tr)
 def orb(self,mat,p,sz,n=12,rows=8):
  x,y,z=p;a,b,c=sz
  pts=[(x+a*_dm.cos(phi)*_dm.cos(t),y+b*_dm.cos(phi)*_dm.sin(t),z+c*_dm.sin(phi))
       for phi in (-_dm.pi/2+_dm.pi*j/rows for j in range(1,rows))
       for t in (_dm.tau*i/n for i in range(n))]
  lo=len(pts);pts.extend(((x,y,z-c),(x,y,z+c)))
  tr=[]
  for i in range(n):
   j=(i+1)%n
   tr.extend(((lo,j,i),(lo+1,(rows-2)*n+i,(rows-2)*n+j)))
   for q in range(rows-2):
    a0=q*n+i;b0=q*n+j
    tr.extend(((a0,b0,a0+n),(b0,b0+n,a0+n)))
  self.add(mat,pts,tr)
 def seat(self,mat,x,y,z,t,s=1.):
  self.prism(mat,(x,y,z+19*s),(68*s,54*s,34*s),t)
  self.prism(mat,(x-25*s*_dm.cos(t),y-25*s*_dm.sin(t),z+58*s),(17*s,54*s,77*s),t)
  for sign in (-1,1):
   pp=_dv_circle(x,y,z+52*s,25*s,t+sign*_dm.pi/2)
   self.prism('DryGold',pp,(56*s,7*s,10*s),t)

def _dry_tea(d,mv,x,y,z):
 d.ring('DryTeal',(x,y,z),0,940,0,39,40)
 d=mv
 d.ring('DryCream',(x,y,z),870,943,42,51,40)
 d.tube('DryRed',(x,y,z+35),(x,y,z+730),108,78)
 d.orb('DryCream',(x,y,z+555),(188,188,188))
 d.orb('DryRed',(x,y,z+585),(145,145,174))
 d.tube('DryGold',(x,y,z+742),(x,y,z+829),27,20)
 d.tube('DryRed',(x+117,y,z+586),(x+283,y,z+705),53,22)
 for i,col in enumerate(('DryBlue','DryPlum','DryMint','DryRed','DryGold','DryTeal')):
  a=i*_dm.tau/6
  px,py,_=_dv_circle(x,y,z,600,a)
  d.ring('DrySlate',(px,py,z),0,191,36,57)
  d.ring(col,(px,py,z),0,133,57,85)
  d.ring(col,(px,py,z),106,133,78,173)
  d.ring('DryCream',(px,py,z),104,142,173,191)
  d.ring(col,(px+147,py,z),33,53,100,149)
  d.seat('DryCream',px,py,z+79,a,1.10)
  d.tube('DrySteel',(px+17,py,z+75),(px+17,py,z+154),14,11)
  d.ring('DryGold',(px+17,py,z),0,37,153,164)

def _dry_bump(d,mv,x,y,z):
 d.prism('DrySlate',(x,y,z+19),(2200,1500,38))
 d.prism('DrySteel',(x,y,z+500),(2280,1570,42))
 d.prism('DryRed',(x,y,z+473),(2320,1600,22))
 for yy in (-750,750):
  d.prism('DryGold',(x,y+yy,z+466),(2310,26,46))
  d.prism('DryRubber',(x,y+yy,z+61),(2210,75,53))
  for xx in (-1080,-540,0,540,1080):
   d.tube('DryWhite',(x+xx,y+yy,z),(x+xx,y+yy,z+494),23,22)
   d.orb('DryAmber',(x+xx,y+yy,z+449),(18,18,18),8,5)
 for i,(xx,yy,t) in enumerate([(-755,-475,.3),(-435,156,2.),(-110,-216,.4),(185,215,-.52),(465,-255,2.5),(525,74,3.),(-120,185,-1.6)]):
  mesh=mv if i==0 else d
  col=('DryRed','DryGold','DryMint','DryBlue','DryPlum','DryTeal','DryRed')[i]
  px=x+xx;py=y+yy
  mesh.prism('DryRubber',(px,py,z+66),(176,113,43),t)
  mesh.prism(col,(px,py,z+95),(164,100,45),t)
  mesh.seat('DryCream',px-19*_dm.cos(t),py-19*_dm.sin(t),z+109,t,.64)
  mesh.tube('DrySteel',_dv_circle(px,py,z+98,66,t+_dm.pi),_dv_circle(px,py,z+468,66,t+_dm.pi),4,3,8)

def _dry_swings(d,mv,x,y,z):
 d.ring('DryDeck',(x,y,z),0,1080,0,33,40)
 d.tube('DryWhite',(x,y,z+30),(x,y,z+1470),107,82,16)
 d=mv
 d.tube('DryRed',(x,y,z+1390),(x,y,z+1680),460,66,24)
 d.ring('DryBlue',(x,y,z),395,473,1300,1395,40)
 d.ring('DryGold',(x,y,z),401,491,1370,1400,40)
 for i in range(14):
  a=i*_dm.tau/14
  tx,ty,tz=_dv_circle(x,y,z+1310,423,a)
  px,py,pz=_dv_circle(x,y,z+305,830,a+.17)
  d.orb('DryAmber',(tx,ty,tz+41),(13,13,13),8,4)
  for s in (-1,1):
   d.tube('DrySteel',_dv_circle(tx,ty,tz,20,a+s*_dm.pi/2),
          _dv_circle(px,py,pz+45,22,a+s*_dm.pi/2),5,5,7)
  d.seat(('DryRed','DryMint','DryGold','DryBlue')[i%4],px,py,pz,a+_dm.pi/2,.94)

def _dry_express(d,mv,x,y,z):
 # Dry scenic railroad; two steel rails, sleepers, straight boarding canopy and three cars.
 for i in range(48):
  a=i*_dm.tau/48;b=(i+1)*_dm.tau/48
  p=(x+1300*_dm.cos(a),y+760*_dm.sin(a),z+27)
  q=(x+1300*_dm.cos(b),y+760*_dm.sin(b),z+27)
  t=_dm.atan2(q[1]-p[1],q[0]-p[0])
  d.prism('DryDeck',(p[0],p[1],z+12),(24,101,16),t)
  for off in (-30,30):
   d.tube('DrySteel',_dv_circle(*p,off,t+_dm.pi/2),_dv_circle(*q,off,t+_dm.pi/2),9,9,7)
 for i in range(3):
  xx=x-430+i*194;yy=y-746
  mv.prism('DryBlue' if i else 'DryRed',(xx,yy,z+65),(172,110,55))
  mv.prism('DryGold',(xx,yy,z+39),(171,114,16))
  for dx in (-53,53):
   for dy in (-59,59):
    mv.tube('DryRubber',(xx+dx,yy+dy-5,z+37),(xx+dx,yy+dy+5,z+37),22,22,12)
  if i:
   for off in (-38,33):mv.seat('DryCream',xx+off,yy,z+91,0,.83)
   mv.prism('DryRed',(xx,yy,z+156),(177,110,19))
   for ox in (-78,78):
    for oy in (-46,46):mv.tube('DrySteel',(xx+ox,yy+oy,z+86),(xx+ox,yy+oy,z+155),7,7,8)
  else:
   mv.tube('DrySteel',(xx-77,yy,z+97),(xx+45,yy,z+98),31,32)
   mv.tube('DrySlate',(xx+42,yy,z+113),(xx+42,yy,z+171),17,21)
   mv.prism('DryRed',(xx-65,yy,z+160),(98,119,17))
   mv.tube('DryGold',(xx+43,yy,z+153),(xx+43,yy,z+177),28,32)
 d.prism('DryDeck',(x,y-980,z+24),(1110,218,37))
 d.prism('DryTeal',(x,y-995,z+334),(1160,242,37))
 for off in (-500,-160,160,500):
  d.tube('DryCream',(x+off,y-1082,z+20),(x+off,y-1082,z+327),20,16)

def _dry_viking(d,mv,x,y,z):
 d.ring('DrySlate',(x,y,z),0,975,0,34,40)
 for off in (-365,365):
  for dx in (-580,580):
   d.tube('DrySteel',(x+dx,y+off,z+30),(x,y+off,z+1350),48,30,14)
   d.prism('DryDeck',(x+dx,y+off,z+28),(154,154,42))
 d.tube('DryGold',(x,y-450,z+1350),(x,y+450,z+1350),42,42,16)
 d=mv
 for yy in (-190,190):
  for xx in (-225,225):
   d.tube('DryGold',(x,y+yy,z+1338),(x+xx,y+yy,z+277),18,15)
 for a,b in zip((-455,-350,-220,0,220,350),(-350,-220,0,220,350,455)):
  k=(a+b)*.5;sz=138+abs(k)*.22
  d.prism('DryDeck',(x+k,y,z+sz),(b-a+3,290-abs(k)*.24,112))
  for t in (-1,1):
   d.prism('DryRed',(x+k,y+t*(137-abs(k)*.12),z+sz+62),(b-a+3,19,75))
 for off in (-432,432):
  d.tube('DryGold',(x+off,y,z+198),(x+off*1.07,y,z+338),22,46)
  d.orb('DryGold',(x+off*1.08,y,z+359),(57,38,42),10,6)
 for xx in (-279,-169,-56,56,169,279):
  for yy in (-63,63):d.seat('DryCream',x+xx,y+yy,z+237,0,.80)

def _dry_drop(d,mv,x,y,z):
 d.ring('DrySlate',(x,y,z),0,880,0,31,32)
 h=2910
 corners=[(x+xx,y+yy) for xx,yy in ((-209,-209),(209,-209),(209,209),(-209,209))]
 for i,(px,py) in enumerate(corners):
  d.tube('DrySteel',(px,py,z+32),(px,py,z+h),32,29)
  d.prism('DryDeck',(px,py,z+31),(157,157,55))
  qx,qy=corners[(i+1)%4]
  for zz in range(170,2650,300):
   d.tube('DryRed',(px,py,z+zz),(qx,qy,z+zz+300),14,14,9)
   d.tube('DrySteel',(px,py,z+zz),(qx,qy,z+zz),15,15,9)
 d.ring('DryGold',(x,y,z),0,408,h-95,h+3,24)
 d.tube('DryPlum',(x,y,z+h),(x,y,z+h+290),310,54,20)
 d.orb('DryAmber',(x,y,z+h+324),(44,44,46))
 d=mv
 d.ring('DryRed',(x,y,z),231,489,520,566,32)
 for i in range(12):
  a=i*_dm.tau/12
  px,py,_=_dv_circle(x,y,z,410,a)
  d.seat('DryGold',px,py,z+566,a,1.22)
  d.orb('DryAmber',(px,py,z+515),(16,16,16),8,5)

def _dry_scramble(d,mv,x,y,z):
 d.ring('DrySlate',(x,y,z),0,1100,0,29,40)
 d.ring('DryGold',(x,y,z),1038,1098,30,37,40)
 d.tube('DryWhite',(x,y,z+29),(x,y,z+558),138,84)
 d.orb('DryAmber',(x,y,z+580),(74,74,59))
 d=mv
 for i in range(3):
  a=i*_dm.tau/3
  tx,ty,tz=_dv_circle(x,y,z+449,610,a)
  d.tube('DryRed',(x,y,z+452),(tx,ty,tz),34,27)
  d.tube('DrySteel',(tx,ty,z+238),(tx,ty,z+479),34,34)
  for j in range(4):
   b=a+j*_dm.tau/4
   px,py,pz=_dv_circle(tx,ty,z+230,267,b)
   d.tube('DryBlue',(tx,ty,pz),(px,py,pz),18,16)
   d.orb(('DryRed','DryMint','DryPlum')[i],(px,py,pz+7),(98,78,47))
   d.seat('DryCream',px,py,pz+29,b,1.14)
   d.orb('DryAmber',_dv_circle(px,py,pz+27,79,b),(14,12,12),8,5)

def _dry_rocket(d,mv,x,y,z):
 d.ring('DryBlue',(x,y,z),0,1140,0,35,40)
 d.ring('DryCream',(x,y,z),1020,1110,36,43,40)
 d.tube('DryWhite',(x,y,z+36),(x,y,z+890),178,116,18)
 d.orb('DryPlum',(x,y,z+875),(145,145,145))
 d.tube('DryCream',(x,y,z+949),(x,y,z+1184),39,13)
 d.orb('DryAqua',(x,y,z+1195),(30,30,30),8,5)
 d=mv
 for i in range(8):
  col=('DryMint','DryRed','DryGold','DryPlum')[i%4]
  a=i*_dm.tau/8
  h=z+320+(i%3)*122
  px,py,pz=_dv_circle(x,y,h,750,a)
  t=a+_dm.pi/2
  d.tube('DrySteel',(x,y,z+786),(px,py,h-15),27,21)
  tail=_dv_circle(px,py,h,90,t+_dm.pi)
  nose=_dv_circle(px,py,h+11,142,t)
  d.tube(col,tail,nose,62,15,15)
  d.tube('DryWhite',tail,_dv_circle(px,py,h-4,142,t+_dm.pi),58,34,12)
  d.orb('DryBlue',(px,py,h+42),(38,38,29),10,7)
  d.seat('DryCream',px,py,pz+32,t,.77)
  for s in (-1,1):
   zz=_dv_circle(px,py,h-14,57,t+s*_dm.pi/2)
   d.prism('DryCream',zz,(108,65,10),t)

def _dry_spiral(d,mv,x,y,z):
 mv.prism("DryRed",(x,y-300,z+1280),(94,65,16),_dm.pi/2)
 mv.prism("DryGold",(x,y-300,z+1289),(86,61,5),_dm.pi/2)
 d.ring('DryCream',(x,y,z),0,965,0,29,36)
 h=1375
 d.tube('DryRed',(x,y,z+30),(x,y,z+h),221,182,20)
 for i in range(1,12):
  k=z+i*111
  d.ring('DryGold',(x,y,k),216-i*2,225-i*2,0,15,24)
 d.tube('DryCream',(x,y,z+h),(x,y,z+h+275),270,10,24)
 d.orb('DryAmber',(x,y,z+h+291),(23,23,34))
 P=[]
 for i in range(79):
  f=i/78;a=(-.25+f*2.74)*_dm.tau
  r=300+185*f
  zz=z+1275-(1238*f)
  P.append((_dv_circle(x,y,zz,r-83,a),_dv_circle(x,y,zz,r+83,a)))
 for (a,b),(c,e) in zip(P,P[1:]):
  d.add('DryTeal',[a,b,c,e],[(0,1,2),(1,3,2)])
  for p,q in ((a,c),(b,e)):
   d.tube('DryGold',(p[0],p[1],p[2]+20),(q[0],q[1],q[2]+20),15,14,8)
  if _dm.dist(a,P[0][0])>55 and (len(d.parts['DryTeal'][1])//2)%9==0:
   d.tube('DrySteel',(b[0],b[1],z+20),b,11,10,8)
 # External winding steps, visual only; the footprint's clear paths stay collidable.
 for j in range(32):
  a=-j*.26;rad=312;zz=z+37+j*37
  p=_dv_circle(x,y,zz,rad,a)
  d.prism('DryDeck',p,(171,113,18),a)
  if j%3==0:
   f=_dv_circle(x,y,zz,396,a)
   d.tube('DrySteel',f,(f[0],f[1],zz+80),7,7,8)

def _dry_kites(d,mv,x,y,z):
 # A large twin-A-frame flying pendulum with delta-wing hang gliders.
 d.ring('DryTeal',(x,y,z),0,1260,0,37,40)
 for yy in (-420,420):
  for dx in (-890,890):
   d.tube('DrySteel',(x+dx,y+yy,z+44),(x,y+yy,z+1880),43,34,14)
 d.tube('DryGold',(x,y-505,z+1880),(x,y+505,z+1880),49,49,16)
 d=mv
 for i in range(3):
  py=y+(i-1)*286; px=x+285; pz=z+690
  d.tube('DryBlue',(x,py,z+1880),(px,py,pz+36),22,18)
  wing=[(px+197,py,pz+145),(px-123,py-136,pz+85),(px-58,py,pz+117),(px-123,py+136,pz+85)]
  d.add(('DryRed','DryGold','DryMint')[i],wing+[(a,b,c-3) for a,b,c in wing],[(0,1,2),(0,2,3),(4,6,5),(4,7,6)])
  for e in wing[1:]:
   d.tube('DrySteel',wing[0],e,8,7,8)
  d.tube('DryGold',(px,py,pz+105),(px,py,pz-10),10,8)
  d.seat('DryCream',px,py,pz-12,0,1.27)

def _dry_airship(d,mv,x,y,z):
 # Separate oval gondolas hung under Zeppelin-shaped envelopes.
 d.ring('DryCream',(x,y,z),0,1060,0,37,36)
 d.tube('DryBlue',(x,y,z+39),(x,y,z+1270),95,81)
 d.orb('DryAmber',(x,y,z+1275),(103,103,86))
 d=mv
 for i in range(6):
  a=i*_dm.tau/6
  px,py,pz=_dv_circle(x,y,z+876,682,a)
  d.tube('DrySteel',(x,y,z+1103),(px,py,pz+239),22,19)
  d.orb(('DryRed','DryTeal','DryPlum','DryMint','DryGold','DryBlue')[i],(px,py,pz+106),(176,99,87))
  d.orb('DryWhite',(px,py,pz+116),(131,100,49))
  d.prism('DryGold',(px,py,pz-52),(202,96,54))
  for ox in (-76,76):
   for oy in (-39,39):d.tube('DryCream',(px+ox,py+oy,pz-48),(px+ox,py+oy,pz+85),8,7)
  d.prism('DryGold',(px+162,py,pz+116),(55,93,12))

def _dry_ghost(d,mv,x,y,z):
 # Facade queue and dark circuit. Portal opening is kept visually open; exterior walk remains clear.
 d.prism('DrySlate',(x,y,z+16),(2440,1660,32))
 for yy in (-755,690):
  for xx in (-1050,1050):
   d.prism('DryPlum',(x+xx,y+yy,z+305),(328,315,620))
   d.tube('DrySlate',(x+xx,y+yy,z+610),(x+xx,y+yy,z+904),237,5,12)
 for xx in (-1000,1000):d.prism('DryDeck',(x+xx,y+85,z+277),(176,1185,548))
 d.prism('DryDeck',(x,y+709,z+276),(2005,155,552))
 d.prism('DrySlate',(x,y,z+560),(2350,1410,64))
 d.prism('DryPlum',(x,y-738,z+427),(1820,177,262))
 for ox in (-562,562):
  for side in (-1,1):d.prism('DryRubber',(x+ox+side*192,y-760,z+150),(25,53,294))
  d.prism('DryGold',(x+ox,y-812,z+309),(408,22,25))
  d.orb('DryAqua',(x+ox-205,y-855,z+234),(27,19,33))
  d.orb('DryAqua',(x+ox+205,y-855,z+234),(27,19,33))
  for side in (-1,1):
   d.tube('DrySteel',(x+ox+side*38,y-1150,z+35),(x+ox+side*38,y-704,z+38),8,8,7)
 for i,xx in enumerate((-562,562)):
  mesh=mv if i==0 else d
  mesh.prism('DryRed',(x+xx,y-1005,z+72),(116,163,51),.10)
  mesh.seat('DryCream',x+xx,y-1010,z+100,_dm.pi*.5,1.16)
  for ox in (-38,38):mesh.orb('DryAqua',(x+xx+ox,y-1089,z+83),(15,20,12),9,5)


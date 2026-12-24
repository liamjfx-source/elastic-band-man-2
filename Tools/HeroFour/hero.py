import numpy as np, random, json, colorsys
from studio import *
from numpy import sin as S,cos as C
N=int(sys.argv[1])
fast='quick' in sys.argv
rng=random.Random(471+N)
R=rng.uniform
sel=lambda *a:a[N-1]
# Appearance study: colours are material slots, never baked into the geometry.
palettes={'Classic':(.008,.12,.608),'Candy':(.92,.79,.52),'Ocean':(.52,.46,.64),'Galaxy':(.87,.73,.55),'Sunset':(.015,.085,.83),'Forest':(.09,.28,.46)}
pal=os.getenv('PALETTE','Classic')
def mat(name,col,rough=.39,texture=False):
    m=b.data.materials.new(name);m.use_nodes=True
    t=m.node_tree;n=t.nodes;bs=n.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=(*col,1)
    bs.inputs['Roughness'].default_value=rough
    bs.inputs['Specular IOR Level'].default_value=.27
    if texture:
        noise=n.new('ShaderNodeTexNoise');noise.inputs['Scale'].default_value=590
        noise.inputs['Detail'].default_value=2
        coord=n.new('ShaderNodeTexCoord')
        t.links.new(coord.outputs['Object'],noise.inputs['Vector'])
        bump=n.new('ShaderNodeBump');bump.inputs['Strength'].default_value=.19
        bump.inputs['Distance'].default_value=.0004
        t.links.new(noise.outputs['Fac'],bump.inputs['Height'])
        t.links.new(bump.outputs[0],bs.inputs['Normal'])
    return m
def hsv(h,s,v):return tuple(x**2.2 for x in colorsys.hsv_to_rgb(h%1,s,v))
mats=[]
for i,(h,name) in enumerate(zip(palettes[pal],['Vermilion','Marigold','Cobalt'])):
    for j in range(3):
        mats.append(mat(name+str(j),hsv(h+[0,.018,-.009][j],[.97,.89,.98][j],[.94,1,.72][j]),.39,True))
mats+=[mat('Lip scarlet',(.83,.006,.016),.29,True),mat('Lip vermilion',(.54,.002,.008),.33,True),mat('Lip inner fold',(.12,.0009,.002),.46),mat('Cavity',(.0001,.00005,.00005),1),mat('Inner bindings',(.018,.012,.029),.6)]
mats[12].node_tree.nodes.get('Principled BSDF').inputs['Specular IOR Level'].default_value=0
def color(i=None):
    if i is None:i=rng.choice(sel([0,1,2,0,2,1],[2,2,0,2,1],[0,1,0,2,1],[1,1,2,0,2]))
    return 3*i+rng.choice([0,0,0,1,1,2])
V=[];F=[];M=[];count=0
def grid(g,mi,loop=True):
    global count
    a,d=g.shape[:2]
    ids=np.arange(a*d).reshape(a,d)+count
    nxt=np.roll(ids,-1,0)
    f=np.stack([ids,nxt,np.roll(nxt,-1,1),np.roll(ids,-1,1)],-1)
    f=f if loop else f[:-1]
    F.append(f.reshape(-1,4));V.append(g.reshape(-1,3));count+=a*d;M.extend([mi]*(f.size//4))
def emit(name):
    global count
    mesh=b.data.meshes.new(name)
    pts=np.vstack(V);faces=np.vstack(F)
    mesh.from_pydata(pts.tolist(),[],faces.tolist())
    for m in mats:mesh.materials.append(m)
    mesh.polygons.foreach_set('material_index',np.array(M,dtype=np.int32))
    mesh.polygons.foreach_set('use_smooth',np.ones(len(M),dtype=bool))
    mesh.update()
    o=b.data.objects.new(name,mesh);s.collection.objects.link(o)
    V.clear();F.clear();M.clear();count=0
    return o,pts
def unit(v):return v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1.e-10)
def ribbon(path,norm,w,h,col,loop=True,roundness=.45):
    d=unit(np.roll(path,-1,0)-np.roll(path,1,0))
    if not loop:d[0]=d[1];d[-1]=d[-2]
    across=unit(np.cross(d,norm)); normal=unit(np.cross(across,d))
    a=np.arange(12)*tau/12
    curve=lambda x:np.sign(x)*abs(x)**roundness
    g=path[:,None,:]+across[:,None,:]*curve(C(a))[None,:,None]*np.array(w).reshape(-1,1,1)/2+normal[:,None,:]*curve(S(a))[None,:,None]*np.array(h).reshape(-1,1,1)/2
    grid(g,col,loop)
def sphere_frame(t,ang):
    return np.stack([S(t)*C(ang),-C(t)+ang*0,S(t)*S(ang)],-1)
def ball(p,r,width,k,head=False):
    p=np.array(p);r=np.array(r)
    ang=np.arange(80)[None,:]*tau/80
    t=np.linspace(alpha if head else .001,pi-.001,46)[:,None]
    g=sphere_frame(t,ang)
    grid(g*r+p,13,False)
    if head:
        for j in range(29):
            t=np.arange(88)*tau/88
            lat=alpha+.018+(pi-alpha-.04)*j/28+.019*S(4*t+j*.26)
            q=sphere_frame(lat,t)
            ribbon(q*(r+.001)+p,q,.026,.005,((j+N)%3)*3+2)
    # Oblique great circles cross each other at varying relief.
    for j in range(k):
        if head and N==2 and j%3:
            ax=unit(np.array([R(-.4,.4),R(-.7,.7),1]))
        elif head and N==3 and j%3:
            ax=unit(np.array([(-1)**j*.87,R(-.65,.65),1+R(-.4,.35)]))
        else:ax=unit(np.array([R(-1,1) for _ in range(3)]))
        if head and abs(ax[1])<.25:ax=unit(np.array([ax[0],.29 if ax[1]>0 else -.29,ax[2]]))
        a=unit(np.cross(ax,[0,1,0]));d=np.cross(a,ax)
        t=np.arange(96 if head else 46)*tau/(96 if head else 46)
        bend=R(.025,.115)*S(t*2+R(0,6))+.045*S(t*3+R(0,6))
        q=unit(a[None,:]*C(t[:,None])+d[None,:]*S(t[:,None])+ax[None,:]*bend[:,None])
        rel=width*(.07+.38*j/k+.12*S(t*5+R(0,6))+.065*C(t*8))
        if head:
            theta=np.arccos(-q[:,1]); phi=np.arctan2(q[:,2],q[:,0])
            theta=np.maximum(theta,alpha+.065)
            q=sphere_frame(theta,phi)
        ribbon(q*(r+rel[:,None])+p,q,width*R(.82,1.30),width*.34,color())
def spline(path,t):
    p=np.array([path[0]]+path+[path[-1]],float)
    x=t*(len(path)-1);i=np.minimum(x.astype(int),len(path)-2)
    f=(x-i)[:,None]
    a,d,e,h=[p[i+j] for j in range(4)]
    return d+.5*f*(e-a+f*(2*a-5*d+4*e-h+f*(-a+3*d-3*e+h)))
def limb(path,w,turns,number):
    def surface(t,angle,extra=0):
        frame=spline(path,t);center=frame[:,:3]
        axis=unit(spline(path,t+.001)[:,:3]-spline(path,t-.001)[:,:3])
        a=unit(np.cross(axis,[0,-1,0]));d=np.cross(axis,a)
        normal=a*C(angle[:,None])+d*S(angle[:,None])
        return center+(normal*(frame[:,3]+extra)[:,None]),normal
    u=np.linspace(0,1,36)
    grid(np.stack([surface(u,u*0+a)[0] for a in np.arange(24)*tau/24],1),13,False)
    for j in range(12):
        t=np.linspace(0,1,44)
        a=j*tau/12+1.5*S(t*5)+3*t
        p,n=surface(t,a,w*.035)
        ribbon(p,n,w*1.75,w*.32,3*((j+N)%3)+2,False)
    for j in range(number*2):
        t=np.linspace(0,1,135)
        a=(j*tau/(number*2) + (-1 if j%3==0 else 1)*tau*t*turns*R(.52,1.3)+.45*S(t*10+j)+.19*S(t*25+j))
        p,n=surface(t,a,w*(.12+.29*j/number+.105*S(t*41+j)))
        ribbon(p,n,w*R(.85,1.23),w*.34,color(),False)
    for j in range(13 if turns>2 else 18):
        a=np.arange(44)*tau/44
        t=np.clip(.075+.85*rng.random()+R(.026,.117)*S(a+R(0,6)),0,1)
        p,n=surface(t,a,w*(.4+.13*S(a*3+j)))
        ribbon(p,n,w*.72,w*.3,color())
def curl(points,width,col):
    q=spline(points,np.linspace(0,1,52))
    ribbon(q,np.array([0,-1,.2]),width,width*.32,col,False)
# Variant silhouettes and gesture
rad=sel(.205,.184,.221,.236)
hc=1.685-rad
alpha=sel(.65,.69,.61,.715)
hr=np.array([rad*sel(1.04,.99,1.12,1.01),rad*.99,rad])
hz=hc-rad*.028
mouth=hr[0]*sin(alpha)
hcenter=(0,-.044,hc)
width=sel(.023,.022,.033,.020)
ball(hcenter,hr,width,sel(49,50,42,64),True)
head,headpts=emit("Head • wrapped open shell")
# Recessed funnel continues behind the lips, tapering into the head.
a=np.arange(128)*tau/128
y=-.044-hr[1]*cos(alpha)
rz=hr[2]*sin(alpha)
def ring(rx,ry,z,depth=0):
    return np.stack([rx*C(a),y+depth+a*0,z+ry*S(a)],-1)
rings=[ring(mouth*m,rz*m,hc-(hc-hz)*min(j/2,1),rad*d) for j,(m,d) in enumerate([(1.05,.04),(.97,-.1),(.9,-.13),(.83,-.065),(.79,.015),(.72,.31),(.56,.58),(.24,.77),(.00001,.82)])]
for j in range(len(rings)-1):
    grid(np.stack(rings[j:j+2]),[10,10,10,11,12,12,12,12][j],False)
# Sculpted cupid peaks with a supple lower lip and pinched corners.
lipw=sel(.036,.029,.046,.034)
for j in range(3):
    m=[1.1,1.0,.935][j]
    dep=[-.016,-.032,-.029][j]
    p=ring(mouth*m,rz*m,hz,dep)
    p[:,2]+=np.where(S(a)>0,.008*(-C(6*(a-pi/2)))*np.maximum(S(a),0)**7,0)
    p[:,1]-=.008*S(a)**2
    w=lipw*[.47,1,.47][j]*(.62+.55*abs(S(a))-.12*S(a))
    ribbon(p,np.stack([C(a),a*0,S(a)],1),w,w*.93,[10,9,10][j],True,.9)
lips,lippts=emit("Mouth • red lip folds and throat")
# Shape-key proof: continuous red rim and recessed sleeve deform together.
def expression(o,xyz):
    o.shape_key_add(name='Basis')
    for name in ['Smile','Surprise','Purse']:
        z=xyz[:,2]-hz;x=xyz[:,0];pts=xyz.copy()
        factor=np.clip((.09-xyz[:,1])/.21,0,1)
        if name=='Smile':
            pts[:,0]+=x*.125*factor;pts[:,2]+=(.046*(x/mouth)**2-.37*z)*factor
        if name=='Surprise':pts[:,2]+=.105*z*factor;pts[:,0]-=.105*x*factor
        if name=='Purse':pts[:,0]-=.18*x*factor;pts[:,2]-=.22*z*factor;pts[:,1]-=.017*factor
        k=o.shape_key_add(name=name,from_mix=False);k.value=0.
        k.data.foreach_set('co',pts.astype('f').ravel())
expression(lips,lippts)
print([(k.name,k.value) for k in lips.data.shape_keys.key_blocks])
# Torso and coiled limbs.
shoulder=hc-rad*.83
hip=sel(.80,.85,.76,.79)
bulk=sel(1.,.92,1.22,.93)
limb([(0,0,hip-.07,.07*bulk),(0,0,hip,.095*bulk),(0,0,hip+.15,.084*bulk),(0,0,shoulder-.085,.122*bulk),(0,0,shoulder,.124*bulk),(0,0,shoulder+.022,.045)],.023*bulk,1.58,13)
for side in [-1,1]:
    def pair(x,y,z,r):return (side*x,y,z,r*bulk)
    def sym(p):return (p[0]*side,p[1],p[2])
    lx=sel(.143,.167,.18,.146)
    ly=.062*side
    leg=[pair(.056,0,hip,.054),pair(lx*.72,-.04+ly*.4,hip*.72,.045),pair(lx*.87,ly-.03,hip*.51,.038),pair(lx,ly+.019,.25,.047),pair(lx,ly,.095,.065)]
    limb(leg,sel(.016,.017,.022,.014)*bulk,sel(3.75,4.5,2.5,3.6),8)
    ball(sym((lx,ly-.051,.084)),(.09*bulk,.151*bulk,.072),.018*bulk,27)
    sx=.126*bulk
    hx=sel(.292,.322,.37,.316)
    hand=sel(.66,.675,.65,.603)+.022*side
    arm=[pair(sx,0,shoulder-.016,.063),pair(.201*bulk,.016,shoulder-.127,.046),pair(hx*.91,.017,hand+.305,.036),pair(hx+.012,-.033,hand+.16,.044),pair(hx,-.092,hand+.04,.054)]
    limb(arm,sel(.016,.017,.022,.014)*bulk,sel(3.3,4.6,2.45,3.5),9)
    fist=sel(1.,.94,1.22,1.08)
    ball(sym((hx,-.102,hand)),(.066*fist,.073*fist,.085*fist),.016*fist,20)
    for i in range(3):
        ball(sym((hx+(i-1)*.035*fist,-.132,hand-(.064-.01*abs(1-i))*fist)),(.024*fist,.046*fist,.041*fist),.010*fist,10)
    ball(sym((hx-.052*fist,-.148,hand+.008)),(.028*fist,.038*fist,.049*fist),.011*fist,12)
    if N in (1,4):
        curl([sym((.18*bulk,.01,shoulder-.085)),sym((hx*.91,-.024,hand+.4)),sym((hx+.063,-.035,hand+.22)),sym((hx,-.075,hand+.09))],.012,color(1))
if N==2:
    for j in range(4):
        curl([(-.13+j*.047,-.093,hc+.096),(-.111+j*.05,-.024,hc+.183),(-.03+j*.043,.105,hc+.210-j*.009),(.068+j*.022,.215,hc+.098),(.063,.086,hc+.04)],.026,color(j%3))
if N==4:
    for side in [-1,1]:
        for j in range(2):
            curl([(side*.09,-.09,hc+.15),(side*.162,-.027,hc+.217),(side*(.248+j*.02),.033,hc+.2-j*.021),(side*.213,.005,hc+.115),(side*.139,-.1,hc+.084)],.012+j*.003,color((side+j)%3))
body,bodypts=emit('Elastic weave • body')
out=Path('private');out.mkdir(exist_ok=True)
s.render.filepath=''
if not fast:
    b.ops.wm.save_as_mainfile(filepath=str((out/f'{N}.blend').resolve()),compress=True)
w=440 if fast else 1024
render(out/f'{N}-body.png',w,int(w*1.47),2.00,.861,14,4)
render(out/f'{N}-face.png',w,w,rad*2.79,hc,19,3)
print('Done',N)

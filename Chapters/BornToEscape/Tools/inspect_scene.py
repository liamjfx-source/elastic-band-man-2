"""Portable geometry inspection only. Standalone EGL, no Unreal runtime or private character.
Usage from chapter root after Inspector: python Tools/inspect_scene.py
Dependencies: pillow, numpy, moderngl, glcontext and a local EGL driver.
"""
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
import moderngl as gl
import math
import sys

OUT = Path("PortableBuild")
VIEWS = {
    "photo":[("technician",(-.49,0,.07),(0,0,0),52)],
    "sketch":[("route_marks",(-.49,0,.07),(0,0,0),52)],
    "training":[
        ("practice",(-1.41, .46, 1.53), (12.6, .54,1.49), 83),
        ("practice_board",(-.06,-1.85,1.31),(1.9,-2.04,1.29), 89),
        ("practice_lane",(2.93,-5.76,1.58),(12.9,-7.17,1.08), 91),
    ],
    "glass": [
        ("handoff", (-1.39, .27, 1.56), (2.18, 0, 1.29), 78),
        ("lever", (1.208, -.27, 1.322), (1.78, -.07, 1.09), 99),
        ("service", (.64, -.37, 1.42), (2.04, -.16, 1.211), 86),
        ("chamber", (5.43, 3.32, 1.81), (.48, 0, 1.42), 74),
    ],
    "bench": [
        ("station", (1.87, 2.26, 1.71), (3.774, -.04, 1.01), 78),
        ("shot", (2.108, -.08, 1.521), (10.55, .443, 2.392), 76),
        ("tools", (4.93, -2.7, 1.49), (4.95, -4.21, 1.2), 81),
        ("aisle", (-1, .27, 1.69), (11, 0, 1.69), 74),
    ]
}


def unit(v):
    return v / np.maximum(1e-9, np.linalg.norm(v))


def look(eye, target, fov, aspect, near=.043, far=950.):
    p = np.array(eye, float)
    d = unit(np.array(target, float) - p)
    right = unit(np.cross([0, 0, 1], d))
    if np.linalg.norm(right) < .1:
        right = np.array([0., 1., 0.])
    up = unit(np.cross(d, right))
    basis = np.stack([right, up, -d])
    view = np.eye(4)
    view[:3, :3], view[:3, 3] = basis, -basis @ p
    r = 1 / math.tan(math.radians(fov * .5))
    proj = np.zeros((4, 4))
    proj[0, 0], proj[1, 1] = r, r * aspect
    proj[2, 2], proj[2, 3], proj[3, 2] = (near+far)/(near-far), 2*near*far/(near-far), -1
    return np.ascontiguousarray((proj @ view).T, "f4")


def mesh(path):
    with path.open("rb") as f:
        def block(dtype, columns):
            n = int(np.fromfile(f, "<u4", 1)[0])
            return np.fromfile(f, dtype, n*columns).reshape(n, columns)
        return block("<f4", 12), block("<u4", 1), block("<u4", 1), block("<f4", 12)


VERT = """#version 330
uniform mat4 vp;
in vec3 a,n; in vec2 uv;in vec4 colour;
out vec3 p,normal;out vec2 st;out vec4 paint;
void main(){p=a;normal=n;st=uv;paint=colour;gl_Position=vp*vec4(a,1.);}
"""
FRAG = """#version 330
in vec3 p,normal;in vec2 st;in vec4 paint;
out vec4 frag;
uniform vec3 eye;uniform float dawn;uniform int count;uniform vec4 lamps[96];
uniform sampler2D grain;uniform sampler2DShadow castA,castB;uniform mat4 A,B;uniform int ka,kb;
float tex(vec2 u){return texture(grain,u).x;}
float blurred(vec2 v){return tex(v)*.6+tex(v*3.1)*.24+tex(v*8.)*.16;}
float shadow(sampler2DShadow img,mat4 proj,vec3 pos) {
 vec4 h=proj*vec4(pos,1);vec3 u=h.xyz/h.w*.5+.5;if(h.w<0.||max(abs(u.x-.5),abs(u.y-.5))>.5||u.z>1.)return 1.;
 float q=0.;
 for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)
  q+=texture(img,vec3(u.xy+vec2(x,y)/1550.,u.z-.00027));
 return .18+.82*q/9.;
}
void main(){
 vec3 col=pow(paint.rgb,vec3(2.2)),N=normalize(normal),V=normalize(eye-p);
 if(dot(N,V)<0.)N=-N;
 int style=int(paint.w+.5);
 float m=style==0?.76:style==1?.86:style==2?.33:style==3?.16:0.;
 float gloss=style==0?.49:style==1?.34:style==2?.52:style==3?.28:style==7?.23:.71;
 vec2 u=st;
 float detail=blurred(u*.36+p.xz*.02),dust=tex(u*1.5);
 col*=.71+.43*detail+.135*dust;
 if(style==5){
    col*=.78+.4*tex(vec2(u.x*1.07,u.y*.055)+.011*detail);
    col*=1.-.29*pow(tex(vec2(u.x*4.6,u.y*.068)),6.);
    gloss=.47;
 }
 if(style==6||style==8){
    vec2 cell=style==6?vec2(.355,.141):vec2(.206);
    vec2 q=u/cell;if(style==6)q.x+=.5*mod(floor(q.y),2.);
    vec2 c=fract(q);vec2 bevel=min(c,1.-c)*cell;
    float edge=smoothstep(.001,.008,min(bevel.x,bevel.y));
    col*=mix(.52,.78+.37*tex(floor(q)*.0619),edge);
    col+=.011*(1.-edge);gloss=style==8?.31:.78;
 }
 if(style==0||style==1||style==2||style==7||style==3){
    float tarnish=smoothstep(.58,.89,detail*.63+.37*tex(u*.059));
    col=mix(col,vec3(.184,.091,.044),.28*tarnish);
    col+=pow(tex(u*vec2(.11,5.5)),14.)*.043;
    gloss+=.12*(dust-.44)+.19*tarnish;
 }
 if(style==22){
   vec3 H=mix(vec3(.194,.386,.643)*st.x,pow(paint.rgb,vec3(2.2))*1.38,dawn);
   H=clamp((H*(2.51*H+.03))/(H*(2.43*H+.59)+.14),0.,1.);
   frag=vec4(pow(H,vec3(1./2.2)),1.);return;
 }
 if(style==21)col=vec3(.08+.34*dust);
 if(style==20)col=vec3(.035,.082,.12)+vec3(.1,.19,.23)*(.52+.45*sin(u.y*229.));
 vec3 C=col*(vec3(.094,.132,.182)+max(0.,N.z)*vec3(.105,.123,.13));
 float alpha=1.;
 if(style==14){alpha=.06+.16*pow(1.-abs(dot(N,V)),2.);gloss=.19;}
 if(style==17){alpha=.058;C+=.73*col;}
 if(style==13)C+=col*.786*vec3(.7,1.05,1.3);
 if(style==15||style==16)C+=(style==16?4.51:2.48)*col;
 if(style==20||style==21)C+=col;
 if(style==19){
   col=col*vec3(.53,.89,.963);gloss=.198;
   N=normalize(N+vec3(.061*(detail-.5),.128*(dust-.47),0.));
   C+=vec3(.016,.057,.092);
   vec3 r=reflect(-V,N);
   float slope=clamp(.32+r.z*.64,0.,1.);
   C+=mix(vec3(.073,.171,.24),vec3(.29,.45,.57),dawn)*(.143+.127*slope);
   C+=vec3(1.,.671,.349)*dawn*pow(max(0.,dot(r,normalize(vec3(.855,.518,.142)))),168.)*2.81;
 }
 if(dawn>.01&&style!=15&&style!=16&&style!=13){
   vec3 L=normalize(vec3(.67,-.75,.36));
   C+=dawn*col*(max(dot(N,L),0.)*vec3(1.65,1.12,.754)+vec3(.29,.351,.43));
 }
 for(int i=0;i<count;i++){
   vec4 a=lamps[i*3],b=lamps[i*3+1],d=lamps[i*3+2];
   vec3 ray=a.xyz-p;float l=length(ray);
   if(l>b.w)continue;
   vec3 L=ray/max(.012,l);
   float fall=pow(1.-pow(l/b.w,3.),2.);
   if(length(d.xyz)>.5)fall*=smoothstep(d.w-.044,d.w+.13,dot(-L,d.xyz));
   float vis=1.;
   if(i==ka)vis=shadow(castA,A,p+N*.004);
   if(i==kb)vis=shadow(castB,B,p+N*.004);
   vec3 energy=pow(b.xyz,vec3(1.65))*(a.w/37.)*fall*vis/(.221+l*l);
   vec3 F=mix(vec3(.036),col,m);vec3 H=normalize(L+V);
   float spec=2./max(.001,pow(gloss,4.))-2.;
   float micro=pow(max(0.,dot(N,H)),spec)*(spec+8.)/13.;
   C+=energy*(max(.0,dot(N,L))+.042)*((1.-m*.62)*col+F*micro);
 }
 float fres=pow(1.-max(0.,dot(N,V)),4.);
 vec3 R=reflect(-V,N);
 C+=vec3(.115,.181,.218)*(m*.45+fres*.9)*(1.+max(0.,R.z)*.5);
 float fog=1.-exp(-length(eye-p)*mix(.009,.0034,dawn));
 if(style==15||style==13)fog*=.48;
 C=mix(C,mix(vec3(.05,.092,.154),vec3(.74,.76,.74),dawn),fog);
 C*=1.13;
 C=clamp((C*(2.51*C+.03))/(C*(2.43*C+.59)+.14),0.,1.);
 frag=vec4(pow(C,vec3(1./2.2)),alpha);
}"""


class Preview:
    def __init__(self, size):
        self.ctx = c = gl.create_standalone_context(backend="egl")
        self.program = c.program(vertex_shader=VERT, fragment_shader=FRAG)
        self.depth = c.program(vertex_shader="""#version 330
            uniform mat4 vp;in vec3 a;void main(){gl_Position=vp*vec4(a,1.);}""",
                               fragment_shader="#version 330\nvoid main(){}")
        self.size = size
        self.out = c.simple_framebuffer(size)
        grain = np.random.default_rng(638).integers(0, 255, (512, 512), dtype=np.uint8)
        self.noise = c.texture((512, 512), 1, grain.tobytes())
        self.noise.build_mipmaps()
        self.noise.use(0)
        self.program["grain"] = 0
        self.casters = [c.depth_texture((1536, 1536)) for _ in range(2)]
        self.fbo = [c.framebuffer(depth_attachment=x) for x in self.casters]
        for a in self.casters:
            a.repeat_x = a.repeat_y = False
            a.compare_func = "<="
        self.resources = []

    def load(self, data, focus=None):
        for resource in self.resources:
            resource.release()
        self.resources = []
        c = self.ctx
        c.enable(gl.DEPTH_TEST)
        vertices, indices, glass, lights = data
        if focus is not None and len(lights):
            centre = np.array(focus, float)
            score = np.sqrt(lights[:, 3])/(9+((lights[:, :3]-centre)**2).sum(axis=1))
            lights = lights[np.argsort(-score, kind="stable")]
        lights = lights[:32]
        vb, ib = c.buffer(vertices), c.buffer(indices)
        b = [(vb, "3f 3f 2f 4f", "a", "n", "uv", "colour")]
        self.main = c.vertex_array(self.program, b, ib)
        self.glass = None
        self.resources.extend([vb, ib, self.main])
        if glass.size:
            gb = c.buffer(glass)
            self.glass = c.vertex_array(self.program, b, gb)
            self.resources.extend([gb, self.glass])
        depth = c.vertex_array(self.depth, [(vb, "3f 36x", "a")], ib)
        self.resources.append(depth)
        self.program["count"] = len(lights)
        array = np.zeros((32, 12), "f4")
        array[:len(lights)] = lights
        self.program["lamps"].write(array)
        suitable = [i for i, lamp in enumerate(lights) if lamp[10] < -.67]
        for j, (sampler, uniform, key) in enumerate([("castA", "A", "ka"), ("castB", "B", "kb")]):
            self.program[key] = -1
            self.program[sampler] = j+1
            self.fbo[j].use()
            self.fbo[j].clear(depth=1)
            if len(suitable) > j:
                i = suitable[-1-j]
                lamp = lights[i]
                proj = look(lamp[:3], lamp[:3]+lamp[8:11], 124., 1., .035, 22.)
                self.program[uniform].write(proj)
                self.program[key] = i
                self.depth["vp"].write(proj)
                depth.render()
            self.casters[j].use(j+1)
        self.out.use()

    def render(self, eye, target, fov, dawn=0.):
        self.program['dawn'] = dawn
        self.out.use()
        self.out.clear(.126, .183, .218, 1., depth=1.)
        self.program["vp"].write(look(eye, target, fov, self.size[0]/self.size[1]))
        self.program["eye"] = tuple(eye)
        self.main.render()
        if self.glass:
            self.ctx.enable(gl.BLEND)
            self.ctx.blend_func = gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA
            self.glass.render()
            self.ctx.disable(gl.BLEND)
        img = Image.frombytes("RGB", self.size, self.out.read(components=3)).transpose(Image.Transpose.FLIP_TOP_BOTTOM)
        return img


def tag(img, title):
    overlay = ImageDraw.Draw(img)
    text = "  BORN TO ESCAPE    /    " + title.upper() + "    /    PORTABLE GEOMETRY REVIEW    /    NOT UNREAL  "
    overlay.rectangle((11, img.height-36, 26+overlay.textlength(text), img.height-11), fill="#09212a")
    overlay.text((18, img.height-30), text, fill="#ffffe8")
    return img


if __name__ == "__main__":
    route = "--route" in sys.argv
    render = Preview((960, 540) if route else (1280, 720))
    weather = {}
    if route:
        shots = {}
        for record in (OUT/"views.tsv").read_text().splitlines():
            name,*data = record.split()
            row = list(map(float,data))
            weather[name] = row[7] if len(row)>7 else 0.
            shots[name] = [(name+"_live",row[:3],row[3:6],row[6])]
        VIEWS = shots
    for name in [a for a in sys.argv[1:] if a!="--route"] or VIEWS:
        render.load(mesh(OUT / (name+".mesh")),VIEWS[name][0][2] if route else None)
        for label, cam, point, lens in VIEWS[name]:
            shot = render.render(cam, point, lens, weather.get(name,0.))
            tag(shot, label).save(OUT / (label+".png"))

"""Human-readable contact sheet and control trace for a private portable run.
This is an offscreen diagnostic instrument, not a replacement for native footage.
Dependencies: numpy, Pillow, moderngl with EGL. Text uses a local TrueType family.
"""
from pathlib import Path
from functools import lru_cache
import argparse
import mmap
import struct
import time
import numpy as np
import moderngl as gl
from PIL import Image, ImageDraw, ImageFont
from inspect_scene import look
from surfaces import STYLES, SAMPLES
from stage import clean

VERT = """#version 330
uniform mat4 vp;
uniform sampler2D pose;
in vec3 a,n,t;
in vec2 uv;
in vec4 colour;
in float bone;
out vec3 p,N,T;
out vec2 uv0;
out vec4 albedo;
void main() {
 int line=int(bone+.5);
 vec3 b=texelFetch(pose,ivec2(0,line),0).xyz;
 if(dot(b,b)<1e-10){ gl_Position=vec4(2.,2.,2.,1.);return; }
 mat3 m=mat3(b,texelFetch(pose,ivec2(1,line),0).xyz,texelFetch(pose,ivec2(2,line),0).xyz);
 p=m*a+texelFetch(pose,ivec2(3,line),0).xyz;
 N=m*n;T=m*t;uv0=uv;albedo=colour;
 gl_Position=vp*vec4(p,1.);
}"""

SHADE = """#version 330
in vec3 p,N,T;
in vec2 uv0;
in vec4 albedo;
out vec4 frag;
uniform float dawn,exterior,clock;
uniform vec3 eye;
uniform sampler2DArray surfaces;
uniform sampler2D bulletin;
uniform sampler2DShadow blocker;
uniform mat4 castVP;
uniform vec4 lamp[39];
uniform int activeLights,shadowId;

float shadow(vec3 spot){
 vec4 h=castVP*vec4(spot,1);vec3 q=h.xyz/h.w*.5+.5;
 if(h.w<=0. || max(abs(q.x-.5),abs(q.y-.5))>.499 || q.z>1.)return 1.;
 float f=0.;
 for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)
   f+=texture(blocker,vec3(q.xy+vec2(i,j)/1024.,q.z-.00036));
 return .167+.833*f/9.;
}
vec3 film(vec3 l){
 l=max(vec3(0.),l);
 vec3 c=clamp((l*(2.51*l+.03))/(l*(2.43*l+.59)+.14),0.,1.);
 return pow(c,vec3(1./2.2));
}
vec3 light(vec3 c,float metal,float rough,vec3 n,vec3 v,vec3 l,vec3 intensity){
 float diffuse=max(0.,dot(n,l));
 if(diffuse<=0.)return vec3(.012)*intensity*c;
 vec3 h=normalize(l+v);
 vec3 f=mix(vec3(.04),c,metal);
 float exponent=clamp(2./pow(rough,4.)-2.,1.,1150.);
 float spec=pow(max(0.,dot(n,h)),exponent)*(exponent+8.)*.077;
 return intensity*diffuse*(mix(c,c*.24,metal)+f*spec);
}
void main(){
 vec3 tint=pow(albedo.rgb,vec3(2.2));
 vec3 v=normalize(eye-p);
 int style=int(albedo.a+.5);
 if(style==22){
   frag=vec4(film(mix(vec3(.169,.276,.443)*uv0.x,tint*1.38,dawn)),1.);return;
 }
 if(style==20){frag=vec4(texture(bulletin,vec2(uv0.x,1.-uv0.y)).rgb,1.);return;}
 vec2 st=uv0;
 if(style==19||style==18)st+=clock*vec2(.022,-.047);
 if(style==21)st+=clock*vec2(.13,15.7);
 float d=3.*float(style);
 vec3 col=pow(texture(surfaces,vec3(st,d)).rgb,vec3(2.2))*tint;
 vec3 orm=texture(surfaces,vec3(st,d+1.)).rgb;
 vec3 map=texture(surfaces,vec3(st,d+2.)).rgb*2.-1.;
 vec3 k=normalize(N);
 vec3 tx=normalize(T-k*dot(T,k));
 vec3 n=normalize(k*map.z+tx*map.x-cross(k,tx)*map.y);
 if(dot(k,v)<0.)n=-n;
 if(style==14){frag=vec4(film(.84*col),.079);return;}
 if(style==17){frag=vec4(film(1.22*tint),.036);return;}
 float m=orm.b,rough=clamp(orm.g,.161,.965);
 float fres=pow(1.-max(dot(n,v),0.),4.);
 vec3 h=reflect(-v,n);
 vec3 sky=mix(vec3(.147,.254,.434),vec3(.554,.71,.817),dawn);
 vec3 lit=(.54*sky+vec3(.071,.052,.034))*col*(.71+.4*n.z)*orm.r;
 vec3 key=normalize(mix(vec3(.4,.756,.57),vec3(.851,.515,.23),dawn));
 float visibility=shadowId==-1?shadow(p+n*.008):1.;
 lit+=light(col,m,rough,n,v,key,mix(vec3(.31,.513,.681),vec3(1.583,1.123,.741),dawn)
            *visibility*(.49+.51*exterior));
 lit+=col*max(0.,dot(n,normalize(vec3(-.72,-.413,.35))))*mix(vec3(.093,.142,.172),vec3(.286,.383,.48),dawn);
 lit+=sky*(fres*.337+m*.26)*(.65+.35*h.z)*(1.-rough*.673);
 if(style==13)lit+=col*.76;
 if(style==18)lit+=col*.19;
 if(style==19){
   lit+=col*.133+sky*(.018+max(h.z,0.)*.054+fres*.147+.235*dawn);
   lit+=vec3(1.,.639,.237)*dawn*pow(max(dot(key,h),0.),198.)*3.7;
 }
 if(style==21)lit+=col*.58;
 for(int i=0;i<activeLights;i++){
   vec4 a=lamp[i*3],b=lamp[i*3+1],axis=lamp[i*3+2];
   vec3 r=a.xyz-p;float l=length(r);
   if(l>=b.w)continue;
   vec3 L=r/max(.008,l);
   float gain=pow(1.-pow(l/b.w,3.),2.);
   if(length(axis.xyz)>.5)gain*=smoothstep(axis.w-.023,axis.w+.112,dot(-L,axis.xyz));
   if(i==shadowId)gain*=shadow(p+n*.004);
   lit+=light(col,m,rough,n,v,L,pow(b.xyz,vec3(1.8))*gain*(a.w/42.)/(.21+l*l));
 }
 if(style==15||style==16)lit=tint*(style==16?6.8:2.8);
 float distanceToCamera=max(0.,length(eye-p)-2.);
 float haze=1.-exp(-distanceToCamera*mix(.005,mix(.0081,.0041,dawn),exterior));
 if(style==15||style==16||style==13)haze*=.67;
 lit=mix(lit,mix(vec3(.017,.035,.064),vec3(.765,.72,.638),dawn),clamp(haze,0.,.901));
 frag=vec4(film(lit),1.);
}"""


class Stream:
    def __init__(self, path):
        with path.open("rb") as fd:
            self.data = mmap.mmap(fd.fileno(), 0, access=mmap.ACCESS_READ)
        self.k = 0

    def read(self, desc):
        result = struct.unpack_from("<"+desc, self.data, self.k)
        self.k += struct.calcsize("<"+desc)
        return result

    def word(self):
        n, = self.read("I")
        word = self.data[self.k:self.k+n].decode("utf8")
        self.k += n
        return word

    def block(self, n):
        ans = memoryview(self.data)[self.k:self.k+n]
        self.k += n
        return ans

    def geometry(self):
        v, i, g = self.read("3I")
        return self.block(64*v), self.block(4*i), self.block(4*g)

    def frames(self, start, end, chosen=None):
        magic, rate = self.read("2I")
        if magic != 0x42544534:
            raise ValueError("Rebuild with matching Tests/Record.cpp")
        counter = 0
        while True:
            code, = self.read("I")
            if code == 0xffffffff:
                return
            frame = Take()
            frame.code, frame.number = code, counter
            counter += 1
            frame.room, frame.time, frame.sun, frame.outside, frame.capture = self.read("I4f")
            if frame.time >= end:
                return
            keep = frame.time >= start and (chosen is None or frame.number in chosen)
            frame.lens = self.read("7f")
            frame.feed = self.read("7f")
            frame.actor = self.read("3f")
            frame.clip, frame.keys = self.word(), self.word()
            frame.control = self.read("3f")
            n, = self.read("I")
            frame.matrices = self.block(48*n)
            lights, = self.read("I")
            frame.lamps = np.frombuffer(self.block(lights*52), "<f4").reshape(-1, 13)
            frame.mesh = self.geometry()
            items, = self.read("I")
            frame.hud = []
            for _ in range(items):
                draw = self.read("2I6fI")
                title = self.word()
                if keep:
                    frame.hud.append((*draw, title))
            if keep:
                yield frame


class Take:
    pass


class Batches:
    def __init__(self, renderer, blocks):
        self.resources = []
        self.layers = []
        self.depth = None
        if not len(blocks[0]):
            return
        c = renderer.c
        vb = c.buffer(blocks[0])
        self.resources.append(vb)
        attrs = [(vb, "3f 3f 3f 2f 4f 1f", "a", "n", "t", "uv", "colour", "bone")]
        for j, inds in enumerate(blocks[1:]):
            if len(inds):
                ib = c.buffer(inds)
                layer = c.vertex_array(renderer.main, attrs, ib)
                if not j:
                    self.depth = c.vertex_array(renderer.depth, [(vb, "3f 48x 1f", "a", "bone")], ib)
                    self.resources.append(self.depth)
                self.resources.extend([ib, layer])
                self.layers.append(layer)
            else:
                self.layers.append(None)

    def release(self):
        for resource in reversed(self.resources):
            resource.release()


class Viewer:
    def __init__(self, root, media, size, atlas, shadows):
        self.root, self.size = root, size
        self.c = c = gl.create_standalone_context(backend="egl")
        self.main = c.program(vertex_shader=VERT, fragment_shader=SHADE)
        self.depth = c.program(vertex_shader=VERT, fragment_shader="#version 330\nvoid main(){}")
        self.main["surfaces"] = 0
        self.main["pose"] = self.depth["pose"] = 1
        self.main["blocker"] = 2
        self.main["bulletin"] = 3
        # One mipmapped layer per authored texture. Unlit layers use the
        # format's neutral texels. The originals stay unmodified.
        layers = []
        for material, n in zip(STYLES, SAMPLES):
            for key, baseline in zip(("C", "ORM", "N"), ((255,255,255),(255,128,0),(128,128,255))):
                if n:
                    with Image.open(media / "Surface01" / f"T_{material}_{key}.png") as texture:
                        image = texture.convert("RGB").resize((atlas, atlas), Image.Resampling.LANCZOS)
                else:
                    image = Image.new("RGB", (atlas, atlas), baseline)
                layers.append(image.tobytes())
        self.textures = c.texture_array((atlas, atlas, len(layers)), 3, b"".join(layers))
        self.textures.build_mipmaps()
        self.joints = c.texture((4, 512), 3, dtype="f4")
        self.joints.filter = gl.NEAREST, gl.NEAREST
        self.caster = c.depth_texture((1024, 1024))
        self.caster.repeat_x = self.caster.repeat_y = False
        self.caster.compare_func = "<="
        self.shadow = c.framebuffer(depth_attachment=self.caster)
        self.allow_shadows = shadows
        self.black = c.texture((1, 1), 3, b"\x12\x20\x22")
        self.tv = c.texture((480, 270), 3)
        self.studio = c.framebuffer([self.tv], c.depth_renderbuffer(self.tv.size))
        self.screen = c.simple_framebuffer(size)
        self.old = -1
        self.fixed = self.live = None
        self.report = False
        c.enable(gl.DEPTH_TEST)

    def load(self, frame):
        if self.old != frame.code:
            if self.fixed:
                self.fixed.release()
            self.fixed = Batches(self, Stream(self.root/f"{frame.code}.set").geometry())
            self.old = frame.code
            self.report = False
        if self.live:
            self.live.release()
        self.live = Batches(self, frame.mesh)
        count = len(frame.matrices)//48
        if count > 512:
            raise ValueError("Group table too large")
        self.joints.write(frame.matrices, (0, 0, 4, count))
        self.textures.use(0)
        self.joints.use(1)

    def light(self, frame, lens):
        source = frame.lamps
        pivot = lens[3:6] if not frame.room else frame.actor
        lampdata = np.zeros((13, 12), "<f4")
        if len(source):
            distance = np.minimum(np.linalg.norm(source[:, :3]-pivot, axis=1),
                                  np.linalg.norm(source[:, :3]-lens[:3], axis=1))
            merit = np.sqrt(np.maximum(0., source[:, 3]))*(1.+source[:, 12])/(9.+distance**2)
            keep = np.argsort(-merit, kind="stable")[:13]
            keep = keep[distance[keep] <= source[keep, 7]+19.]
            lamps = source[keep]
        else:
            lamps = source
        lampdata[:len(lamps)] = lamps[:, :12]
        self.main["lamp"].write(lampdata)
        self.main["activeLights"] = len(lamps)
        self.main["shadowId"] = -2
        self.caster.use(2)
        if not self.allow_shadows:
            return
        beam = next((i for i, lamp in enumerate(lamps) if lamp[12] and np.linalg.norm(lamp[8:11])>.61), -1)
        if beam >= 0 and frame.outside < .5:
            lamp = lamps[beam]
            light = look(lamp[:3], lamp[:3]+lamp[8:11], 121., 1., .06, 24.)
        else:
            angle = np.array([.4,.756,.57])*(1.-frame.sun) + np.array([.851,.515,.23])*frame.sun
            origin = np.asarray(pivot)
            dist = 26. if frame.room else 52.
            light = look(origin+angle*dist, origin, 59., 1., .73*dist, 1.56*dist)
            beam = -1
        self.main["shadowId"] = beam
        self.main["castVP"].write(light)
        self.depth["vp"].write(light)
        self.shadow.use()
        self.shadow.clear(depth=1)
        for batch in (self.fixed, self.live):
            if batch.depth:
                batch.depth.render()

    def view(self, frame, lens, screen, feed):
        self.light(frame, lens)
        screen.use()
        screen.clear(.054, .112, .172, 1., depth=1.)
        if not feed and self.report:
            self.tv.use(3)
        else:
            self.black.use(3)
        self.main["vp"].write(look(lens[:3], lens[3:6], lens[6], screen.width/screen.height))
        self.main["eye"] = lens[:3]
        self.main["dawn"] = frame.sun
        self.main["exterior"] = frame.outside
        self.main["clock"] = frame.time
        self.c.blend_func = gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA
        for layer in (0, 1):
            if layer:
                self.c.enable(gl.BLEND)
                screen.depth_mask = False
            for batch in (self.fixed, self.live):
                if batch.layers and batch.layers[layer]:
                    batch.layers[layer].render()
            if layer:
                screen.depth_mask = True
                self.c.disable(gl.BLEND)

    def picture(self, frame):
        self.load(frame)
        if frame.capture:
            self.view(frame, frame.feed, self.studio, True)
            self.report = True
        self.view(frame, frame.lens, self.screen, False)
        return Image.frombytes("RGB", self.size, self.screen.read(components=3, alignment=1)).transpose(
            Image.Transpose.FLIP_TOP_BOTTOM)


class Overlay:
    def __init__(self, root, size, fonts):
        self.family = fonts
        self.size = size
        self.names = [item.split("\t")[1] for item in (root / "Chapters.tsv").read_text().splitlines()]
        self.times = [float(item.split("\t")[0]) for item in (root / "Chapters.tsv").read_text().splitlines()]
        self.held = 0.
        self.last = ""

    @lru_cache(256)
    def font(self, size, heavy):
        return ImageFont.truetype(str(self.family/("OpenSans-Bold.ttf" if heavy else "OpenSans-Regular.ttf")),
                                  max(7, int(size)))

    def tint(self, value, alpha):
        return ((value >> 16)&255, (value >> 8)&255, value&255, round(alpha*255))

    def hud(self, image, frame):
        scale = image.height/720.
        line = round(39*scale)
        d = ImageDraw.Draw(image, "RGBA")
        for style, colour, x, y, width, height, alpha, radius, align, text in frame.hud:
            c = self.tint(colour, alpha)
            x *= scale
            y *= scale
            w, h = width*scale, height*scale
            r = radius*scale
            if style == 0:
                if w <= 0 or h <= 0:
                    continue
                d.rounded_rectangle((x, y, x+w, y+h), r, c)
            elif style == 1:
                d.line((x, y, w, h), c, max(1, round(r)))
            elif style == 2 and text:
                size = max(8., .858*h)
                f = self.font(int(size), align >= 3)
                tw = d.textlength(text, f)
                if tw > w:
                    f = self.font(int(size*w/tw), align >= 3)
                anchor = ("lm", "mm", "rm")[align % 3]
                border = (0,0,0,105) if sum(c[:3]) > 501 else c
                d.text((x, y+.52*h), text, c, font=f, anchor=anchor, stroke_width=int(border != c), stroke_fill=border)
            elif style == 3 and w >= 0:
                d.ellipse((x-w, y-w, x+w, y+w), outline=c, width=max(1, round(r)))
            elif style == 4 and w >= 0:
                d.ellipse((x-w, y-w, x+w, y+w), fill=c)
        out = Image.new("RGB",(image.width, image.height+line+(line%2)), (7,22,30))
        out.paste(image)
        field = ImageDraw.Draw(out)
        centre = image.height + line/2
        name = next(name for name, t in zip(reversed(self.names), reversed(self.times)) if t<=frame.time+.001)
        if frame.keys:
            self.held, self.last = frame.time+.28, frame.keys
        keys = self.last if self.held >= frame.time else "Run" if frame.control[2] else "Move" if (
            abs(frame.control[0])+abs(frame.control[1])>.1) else ""
        clock = "%02d:%02d" % (int(frame.time//60.), int(frame.time%60.))
        field.text((13*scale,centre),clock+"    "+name, (237, 226, 199), anchor="lm", font=self.font(int(17*scale),True))
        if keys:
            field.text((image.width*.318,centre),keys,(255,206,94),anchor="mm",font=self.font(int(17*scale),True))
        field.text((image.width*.419,centre),"COIL    "+frame.clip.upper(),(121,215,211),anchor="lm",
                   font=self.font(int(15*scale),True))
        field.text((image.width-13*scale,centre),"SCRIPTED CLOUD RUN    /    NO HERO MESH    /    UNREAL PENDING",
                   (168,199,210), anchor="rm",font=self.font(int(14*scale),True))
        return out


def main(args):
    import subprocess
    import json
    if args.out.exists():
        raise ValueError("Choose an unused file or folder")
    data = Stream(args.run / "Run.dat")
    _, fps = struct.unpack_from("<2I", data.data, 0)
    if args.width % 32 or not 480 <= args.width <= 1920:
        raise ValueError("Choose a 16:9 even width multiple of 32")
    if not args.times and not (args.run/"witness.wav").is_file():
        raise ValueError("Make the matching sound reference first")
    start = round(args.start*fps)/fps
    end = args.end
    wanted = {round(x*fps) for x in args.times} if args.times else None
    size = (args.width, args.width*9//16)
    draw = Viewer(args.run, args.media, size, args.atlas, not args.unlit)
    overlay = Overlay(args.run, size, args.font)
    if wanted is not None:
        args.out.mkdir()
    other = None
    n = 0
    due = 0
    start_clock = time.monotonic()
    counts = {}
    try:
        for frame in data.frames(start-.00004, end-.00004, wanted):
            img = overlay.hud(draw.picture(frame), frame)
            counts[str(frame.room)] = counts.get(str(frame.room), 0)+1
            if wanted is not None:
                img.save(args.out/f"F{frame.number:05d}.png")
            else:
                if other is None:
                    other = subprocess.Popen(["ffmpeg", "-nostdin", "-v", "error", "-n", "-f", "rawvideo",
                        "-pixel_format", "rgb24", "-video_size", f"{img.width}x{img.height}", "-framerate", str(fps),
                        "-i", "pipe:0", "-ss", f"{start:.8f}", "-i", str(args.run / "witness.wav"),
                        "-map", "0:v", "-map", "1:a", "-c:v", "libx264", "-preset", "veryfast", "-threads", "2",
                        "-crf", str(args.crf), "-pix_fmt", "yuv420p", "-movflags", "+faststart",
                        "-c:a", "aac", "-b:a", "160k", "-shortest", str(args.out)], stdin=subprocess.PIPE)
                other.stdin.write(img.tobytes())
            n += 1
            if n > due:
                due = n+149
                print(f"{n} frames, {frame.time:.3f} s, {time.monotonic()-start_clock:.1f} s processing", flush=True)
    finally:
        if other is not None:
            other.stdin.close()
            if other.wait() != 0:
                raise RuntimeError("ffmpeg did not finish")
    if not n or (wanted is not None and n!=len(wanted)):
        raise ValueError("Incorrect frame count")
    print(json.dumps({"rooms":counts,"frames":n,"fps":fps,"duration":n/fps,
                      "label":"cloud simulation only, no native project or private mesh"}))


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    for name in ("run","media","out"):
        p.add_argument(name,type=clean)
    p.add_argument("--font",type=clean,default=Path("/usr/share/fonts/truetype/open-sans"))
    p.add_argument("--width",type=int,default=960)
    p.add_argument("--atlas",type=int,default=512)
    p.add_argument("--unlit",action="store_true",help="Disable diagnostic shadows")
    p.add_argument("--times",type=float,nargs="+",help="Write isolated samples to an unused directory")
    p.add_argument("--start",type=float,default=0.)
    p.add_argument("--end",type=float,default=10000.)
    p.add_argument("--crf",type=int,default=21)
    main(p.parse_args())

"""Material snippets for the private Meridian Future bake.

The full window pass appends to the stock #108 PANE prelude in the emissive
slot. All UVs are in metres, tangents follow the authored curved curtain.
The graphics below have no texture, screen grab or camera-feed dependency.
"""

ROOMS = r"""
// Reconstruct the plane from the surface normal. Use a separate tangent
// frame on each face so rotation of the entire city also rotates the rooms.
float3 nn = normalize(OuterNormal.xyz);
float3 tu = float3(-nn.y, nn.x, 0.);
tu *= rsqrt(max(dot(tu,tu),.0001));
float3 tv = cross(nn, tu);
float3 cv = normalize(ToEye.xyz);
float faceOn = saturate(dot(nn,cv));
float2 ray = -float2(dot(cv,tu), dot(cv,tv)) / max(.09, faceOn);
float2 bay = float2(2.68,3.4);
float2 front = p * bay;
float2 limits = lerp(front,bay-front,step(float2(0.,0.),ray));
float2 travel = limits/max(abs(ray),float2(.0001,.0001));
float depth = 2.35 + key*1.8;
float distanceIn = min(depth,min(travel.x,travel.y));
float2 contact = saturate((front + distanceIn*ray)/bay);
float back = step(depth,distanceIn+.0001);
float side = (1.-back)*step(travel.x,travel.y);
float vertical = 1.-side-back;
float down = vertical*step(ray.y,0.);
float roof = vertical-down;
float into = distanceIn/depth;
float2 wall = float2(lerp(into,contact.x,back),contact.y);
float blur = clamp(max(fwidth(scaled.x),fwidth(scaled.y)),.009,.22);
float shade = .36 + .5*into + .09*wall.y;
float tintMix = smoothstep(.42,.58,key);
float3 roomCol = lerp(float3(.29,.68,1.),float3(1.,.59,.29),tintMix);
float3 trimCol = lerp(float3(.82,.47,.26),float3(.19,.57,.93),tintMix);
float3 radiant = roomCol * shade*(.44*side+.88*back+.28*roof+.14*down);
// Soft edge of the reflected ceiling strip, back-wall panels, and desks.
// These sit on the ray hit, not on the window, so they shift as you pass.
float2 ceilingD = abs(float2(contact.x-.5,into-.55));
float fixture = (1.-smoothstep(.038,.038+blur,ceilingD.x))*
                (1.-smoothstep(.31,.31+blur,ceilingD.y))*roof;
float edgeY = abs(wall.y - (.79+.048*key));
float pelmet = (1.-smoothstep(.014,.014+blur,edgeY))*(side+back);
float seats = step(.38,frac(key*4.31));
float padding = abs(wall.x-.5);
float desk = (1.-smoothstep(.23,.23+blur,wall.y))*
             (1.-smoothstep(.33,.33+blur,padding))*seats*back;
float2 boxD = abs(wall-float2(.43+.19*key,.48));
float inset = (1.-smoothstep(.135,.135+blur,boxD.x))*
              (1.-smoothstep(.084,.084+blur,boxD.y))*back;
float accent = (1.-smoothstep(.011,.011+blur,abs(boxD.y-.054)));
// Thin illuminated frames, legible without an animated occupancy flicker.
radiant = lerp(radiant,radiant*.21+trimCol*.24,desk);
radiant = lerp(radiant,trimCol*.42+accent*.21,inset);
radiant += roomCol*(fixture*1.19+pelmet*.37);
float shutter = (1.-.77*blind)*sash;
float rowKey = frac(sin(dot(cell.yy,float2(9.34,81.2)))*317.31);
float occupied = step(.42+.18*rowKey,key);
float3 room = radiant*(1.03+key*1.65)*occupied*shutter;
float3 film = float3(.054,.111,.19)*sash*(1.1-.67*faceOn);
float clarity = fine*smoothstep(.06,.49,faceOn);
return (.065+.935*saturate(Night))*lerp(float3(.21,.235,.26),room+film,clarity);
"""

# A large ribbon has one programme per physical frontage. Input UV islands
# are 1x1 with empty guard space for derivatives and half-precision UVs.
HEADER = r"""
float id = floor((UV.x+.14)*.5);
float seed = floor((UV.y+.14)*.5);
float2 st = UV-float2(id,seed)*2.;
float2 aa2 = max(fwidth(UV),float2(.001,.001));
float sharp = 1.-smoothstep(.045,.36,max(aa2.x,aa2.y));
float aa = clamp(aa2.x*2.+aa2.y,.006,.049);
float2 d = abs(st-.5);
float edge = 1.-smoothstep(.48,.501,d.y);
float phase = Seconds*.235 + seed*1.11;
float3 deep = float3(.006,.022,.076);
float3 light = max(float3(.06,.085,.12),Tint.rgb);
float3 rim = lerp(float3(.53,.96,1.),light,.33);
float3 paint = deep + light*(.044+.145*(1.-st.y));
float x = st.x*2.35-1.175;
float y = st.y-.5;
"""

# Slow curves, no full-screen flashes. The narrow panels use a different
# horizontal scale from the large displays, including the static version.
STRIP = r"""
float q = 14.*st.x;
float arc = .084*sin(q*.64-phase)+.059*sin(q*.96+phase*.76+seed);
float centre = 1.-smoothstep(.018,.018+aa,abs(y-arc));
float twin = 1.-smoothstep(.01,.01+aa,abs(y+arc+.22));
float tail = frac(st.x*.93-phase*.071+seed*.173);
float train = smoothstep(.15,.91,tail)*(1.-smoothstep(.956,1.,tail));
float gleam = exp2(-22.*abs(y-arc));
paint += light*(.23*gleam+.61*centre+.49*twin) + rim*train*(.38*gleam+.62*centre);
float dash = abs(frac(q)-.5);
float ticks = (1.-smoothstep(.072,.072+aa,dash))*(1.-smoothstep(.046,.046+aa,abs(y-.32)));
paint += light*ticks*.82;
"""

SHOW = r"""
if (id>2.5)
{
""" + STRIP + r"""
}
else if (id<.5)
{
    // Orbital garden. Nested inclined tracks pass in front of and
    // behind a dark crescent with a small moving satellite.
    float2 v = float2(x-.11,y-.017);
    float sizeD = length(v);
    float planet = 1.-smoothstep(.265,.265+aa,sizeD);
    float crescent = 1.-smoothstep(.246,.246+aa,length(v+float2(.096,-.028)));
    float radial = exp2(-11.*abs(sizeD-.284));
    float2 r = float2(v.x*.981+v.y*.195,v.y*.981-v.x*.195);
    float orbitD = length(float2(r.x*.31,r.y));
    float orbit1 = 1.-smoothstep(.006,.006+aa,abs(orbitD-.194));
    float orbit2 = 1.-smoothstep(.003,.003+aa,abs(orbitD-.269));
    float3 orbital = light*(orbit1*.84+orbit2*.43);
    paint += radial*rim*.34;
    paint = lerp(paint,deep+light*(.23+(.93-.66*crescent)*(.5+v.y)),planet);
    paint += orbital*(1.-planet*step(0.,r.y));
    float2 moonP = float2(.626*cos(phase),.194*sin(phase));
    float satellite = length(r-moonP);
    paint += rim*(1.-smoothstep(.036,.036+aa,satellite))*(1.-planet*step(0.,r.y))*.94;
    paint += light*exp2(-19.*satellite)*.41;
}
else if (id<1.5)
{
    // A procession of folded wings over the roofline.
    float2 uvBird = float2((st.x+.02)*3.-phase*.16,y);
    float slot = floor(uvBird.x);
    float localX = frac(uvBird.x)-.5;
    float alt = .108+.123*sin(slot*3.4+phase*.58);
    float flap = .061+.093*sin(phase*3.86+slot);
    float absX = abs(localX);
    float lift = sin(min(1.,absX*3.65)*2.24)*flap;
    float plane = (1.-smoothstep(.255,.255+aa,absX)) *
                  (1.-smoothstep(.026,.026+aa,abs(y-alt-lift)));
    float hills = -.19+.09*sin(x*4.5+phase*.39)+.032*sin(8.9*x);
    float horizon = 1.-smoothstep(.011,.011+aa,abs(y-hills));
    float water = 1.-smoothstep(hills-.012,hills+aa,y);
    paint += light*(horizon*.48+water*.19) + rim*plane*.91;
    paint += light*exp2(-14.*abs(y-hills))*.44;
}
else
{
    // Glazed shells, drawn with contours offset by the sea breeze.
    float crest = .081*sin(x*3.3-phase)+.049*sin(x*7.+phase*.72);
    float field = y-crest;
    float fan = length(float2(x*.34,field+.51));
    float stripe = abs(frac(fan*7.-phase*.052)-.5);
    float bands = 1.-smoothstep(.064,.064+aa*6.,stripe);
    float wind = smoothstep(-.51,-.32,field)*(1.-smoothstep(.12,.43,field));
    float sun = length(float2(x-.42,field-.22));
    paint += light*wind*(.23+.58*bands);
    paint += rim*(1.-smoothstep(.097,.097+aa,sun))*.84;
    paint += light*exp2(-12.*sun)*.28;
}
"""

FINISH = r"""
float3 average = deep + .22*light;
float3 image = lerp(average,paint,sharp);
return image*edge*(1.10+2.46*saturate(Night));
"""


def screen(reduced):
    return HEADER + (STRIP if reduced else SHOW) + FINISH

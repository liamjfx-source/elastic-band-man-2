"""Deterministic, original nonmusical prop Foley and ambience. No samples downloaded.
The owner's news recording is read only in a private recipient, for a performance envelope.
"""
from pathlib import Path
import argparse
import json
import wave
import hashlib
import numpy as np

SR = 32000
RNG = np.random.default_rng(8340926)
EVENTS = ("None Chime Unwind Pull Snap Creak Brake Knock Gong Slide Pickup Fling Bounce Crackle Whirr Fail "
          "Warning Hydraulic Latch Net Spark Splash Cuff Step Wave Cheer Page Hammer Rustle Whoosh Click Saw Ember Land Bell Salute").split()
BEDS = "Rain Crowd Rotor Factory Surf Engine Pines".split()


def clock(length):
    return np.arange(int(SR*length),dtype=float)/SR


def noise(t, centre, width):
    f = np.fft.rfftfreq(len(t),1/SR)
    band = np.exp(-.5*((f-centre)/width)**2)
    levels = RNG.normal(0.,1.,len(f)) + 1j*RNG.normal(0.,1.,len(f))
    s = np.fft.irfft(band*levels,n=len(t))
    return s/(1.e-6+np.std(s))


def tone(t, freq):
    return np.sin(2*np.pi*np.cumsum(np.ones_like(t)*freq)/SR)


def puff(t, decay, centre, width):
    return noise(t, centre, width)*np.exp(-decay*t)


def metal(t, f, decay):
    return sum(tone(t,f*a)*v*np.exp(-t*decay*a) for a,v in [(1,1),(1.58,.45),(2.79,.47),(4.06,.21)])


def at(t, time, fx):
    i=int(time*SR); out=np.zeros_like(t)
    if i<len(t):
        out[i:]=fx(t[:len(t)-i])
    return out


def event(k):
    length={"Creak":.58,"Cheer":2.61,"Wave":.71,"Whirr":1.11,"Slide":.49,"Gong":1.62,
            "Warning":.68,"Bell":1.47,"Saw":.82,"Hydraulic":.67,"Fail":.81,
            "Page":.43,"Net":.61,"Crackle":.92,"Pull":1.16,"Ember":1.01}.get(k,.42)
    t=clock(length);q=t/length
    if k in ("Creak","Pull","Unwind","Saw"):
        slide = 166+450*q**1.45+30*np.sin(23*t)
        if k=="Unwind":slide=slide[::-1]
        squeak = .28*tone(t,slide)+.085*tone(t,slide*1.98)+noise(t,791,260)*.26
        return (squeak*(.24+.68*np.sin(26*t)**4)+.18*noise(t,215,130))*np.sin(q*np.pi)**.44
    if k in ("Snap","Fling","Bounce","Fail","Cuff"):
        f={"Fail":173,"Snap":381,"Fling":222,"Bounce":293,"Cuff":163}[k]
        freq=f*(.5+1.92*np.exp(-t*19)+.095*np.sin(56*t))
        if k=="Fail":freq*=1.+.32*np.sin(15*t)
        return (tone(t,freq)+.24*tone(t,2.23*freq))*np.exp(-t*(4 if k=="Fail" else 11))+.49*puff(t,46,1822,1633)
    if k in ("Bell","Chime","Gong","Pickup","Salute"):
        f={"Bell":571,"Chime":824,"Gong":121,"Pickup":1204,"Salute":483}[k]
        return metal(t,f,5.1/length)+.112*puff(t,37,3981,1566)
    if k in ("Knock","Hammer","Latch","Brake","Step","Land","Click"):
        f={"Knock":137,"Hammer":241,"Latch":720,"Brake":176,"Step":123,"Land":82,"Click":1402}[k]
        thud=puff(t,27 if f<300 else 57,f,f*.461)
        tap=.24*puff(t,59,3450,2400)+.49*metal(t,f,37)
        if k in ("Step","Land"):tap+=.21*puff(t,12,654,423)
        if k in ("Brake","Latch"):tap+=at(t,.088,lambda u:puff(u,49,f*2,353))
        return thud+tap
    if k in ("Whoosh","Page","Wave","Rustle","Net","Slide","Splash","Hydraulic","Whirr"):
        f={"Whoosh":316,"Page":2935,"Wave":1322,"Rustle":2207,"Net":1287,
           "Slide":529,"Splash":2522,"Hydraulic":948,"Whirr":606}[k]
        bed=(noise(t,f,f*.52)+.41*noise(t,273,123))*np.sin(q*np.pi)**1.6
        if k in ("Hydraulic","Whirr","Slide"):
            bed+=tone(t,80+203*np.sin(q*np.pi))*.51+.26*tone(t,231+649*(1.-q))
        if k in ("Net","Slide","Splash"):bed+=.48*puff(t,22,178,107)
        return bed
    if k=="Warning":return (.8*tone(t,337+136*np.sin(11*t))+.28*noise(t,671,42))*np.sin(pi*q)**.7
    if k=="Cheer":return crowd(t,True)*np.sin(pi*q)**.62
    if k in ("Crackle","Ember","Spark"):
        z=noise(t,2171,1830)*.12
        for _ in range(19):
            z+=at(t,RNG.random()*length,lambda u:puff(u,RNG.uniform(91,300),2194,1764))
        return z
    raise KeyError(k)


pi=np.pi


def crowd(t, excited):
    # Independently filtered breaths and nonverbal cheers. No intelligible synthetic speech.
    roar=.3*noise(t,337,218)
    for _ in range(18):
        f=RNG.uniform(101.,247.)*(1.51 if excited else 1.)
        a=tone(t,f*(1.+.1*np.sin(t*RNG.uniform(2,9)))+RNG.normal(0,.86,len(t)))
        pressure=calm=np.sin(t*RNG.uniform(1.,4.)+RNG.uniform(0,6.))
        if excited:
            pressure=.53+.47*calm
        roar+=.21*(a+.3*noise(t,f*3,52))*pressure**2
    return roar+.13*noise(t,1181,561)


def bed(k):
    t=clock(7.35)
    if k=="Rain":
        x=.56*noise(t,370,355)+.19*noise(t,4630,3062)+.12*noise(t,2673,1010)
        for _ in range(233):
            start=RNG.integers(0,len(t)-2200)
            u=t[:2150]
            x[start:start+len(u)]+=puff(u,RNG.uniform(71,251),RNG.uniform(941.,4074.),133)*.34
    elif k=="Crowd":x=crowd(t,False)
    elif k=="Rotor":
        rate=15.2+.45*np.sin(t*2.)
        x=(noise(t,88,29)+.25*noise(t,478,91))*(.29+np.maximum(0,tone(t,rate))**2.5)+.66*tone(t,rate*4.)
    elif k=="Factory":x=.45*tone(t,51)+noise(t,112,73)+.17*noise(t,673,62)+.072*noise(t,2817,1351)
    elif k=="Engine":x=.51*tone(t,74)+noise(t,112,58)*(.51+.49*tone(t,24.3)**2)+.146*noise(t,572,358)
    elif k=="Pines":x=noise(t,1892,771)*.3+noise(t,338,104)*(.48+.33*np.sin(2*t))
    else:x=(noise(t,354,201)+.31*noise(t,2029,1172))*(.17+.56*np.sin(.85*t)**2)
    # Crossfade at a phase-continuous seam, then join the beginning to the end.
    overlap=int(.35*SR);u=np.arange(overlap)/overlap
    x[:overlap]=x[-overlap:]*(1.-u)+x[:overlap]*u
    return x[:-overlap]


def write_wav(path,samples,loop):
    if not loop:
        q=min(len(samples)//2,int(SR*.008))
        samples[:q]*=np.linspace(0,1,q)
        samples[-q:]*=np.linspace(1,0,q)
    y=samples/max(np.max(np.abs(samples))/.82,np.sqrt(np.mean(samples*samples))/.164)
    with wave.open(str(path),"wb") as out:
        out.setparams((1,2,SR,len(y),"NONE","not compressed"))
        out.writeframes(np.asarray(y*32767,dtype="<i2").tobytes())
    return [len(y),hashlib.sha256(path.read_bytes()).hexdigest()]


def performance(wav,dest,nframes=2160000):
    with wave.open(str(wav)) as f:
        if f.getparams()[:4]!=(2,2,48000,nframes):
            raise RuntimeError("Voice must be the pinned PCM recording")
        samples=np.frombuffer(f.readframes(f.getnframes()),"<i2").astype(float)
    rms=np.sqrt(np.mean(samples.reshape((nframes//960,1920))**2,axis=1))
    shape=np.minimum(1.,rms/np.quantile(rms,.91))
    dest.write_text("\n".join(f"{v:.4f}" for v in shape),encoding="ascii")


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("output",type=Path)
    args=parser.parse_args()
    args.output.mkdir(parents=True,exist_ok=False)
    receipt={}
    for name in BEDS+EVENTS[1:]:
        isloop=name in BEDS
        receipt[name]=write_wav(args.output/("A_"+name+".wav"),bed(name) if isloop else event(name),isloop)
    (args.output/"sounds.json").write_text(json.dumps(receipt,indent=2),encoding="ascii")
    print("Generated",len(receipt),"foley and ambience stems")

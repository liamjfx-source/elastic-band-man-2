"""Engine-independent package closure. No asset loads or writes."""
import json
from pathlib import Path
import stage

ROOT=stage.ROOT
NATIVE=stage.NATIVE
GAME=NATIVE["mount"]
MAP=NATIVE["map"]
CINEMA=NATIVE["reel"]
FEED=GAME+"/Cinema/RT_Story"
HERO=stage.INTAKE["private_hero"]
DATA="Content/BornToEscape/Data/"
VOICE="PrivateIntake/Freedom-Bridge.wav"
NEWS="PrivateIntake/A_Reporter.wav"
ARTHUR="PrivateIntake/A_Arthur.wav"
TAPE="PrivateIntake/A_Tape.wav"
LOOPS={"Rain","Crowd","Rotor","Factory","Surf","Engine","Pines"}


def read(path):
    return json.loads(stage.clean(path).read_text(encoding="utf8"))


def package_for(name):
    item=Path(name)
    stage.require(item.parts[0]=="Content" and item.suffix in (".umap",".uasset"),"Package path")
    return "/Game/"+item.relative_to("Content").with_suffix("").as_posix()


def file_for(package):
    stage.require(package.startswith("/Game/") and ".." not in package and "." not in package,
                  "Use a chapter package name")
    return "Content/"+package[len("/Game/"):]+(".umap" if package==MAP else ".uasset")


def products(root=ROOT):
    surfaces=read(root/"Assets/Surfaces.v1.json")
    foley=read(root/"Assets/Foley.v1.json")
    result={MAP:"World",CINEMA:"LevelSequence",FEED:"TextureRenderTarget2D"}
    for style in [*surfaces["styles"],"Firmament"]:
        result[f"{GAME}/Surfaces/M_{style}"]="Material"
    for path in surfaces["files"]:
        result[f"{GAME}/Textures/{Path(path).stem}"]="Texture2D"
    for sound in [*foley,"Reporter","Arthur","Tape"]:
        result[f"{GAME}/Sound/A_{sound}"]="SoundWave"
    stage.require(len(result)==125 and LOOPS<=set(foley),"Change the recipe and the receipt together")
    return result


def character():
    result={}
    for path in HERO:
        key=package_for(path)
        label=key.rsplit("/",1)[1]
        if label.startswith("AN_Coil_"):
            kind="AnimSequence"
        elif label=="SK_Coil":
            kind="SkeletalMesh"
        elif label=="SK_Coil_Skeleton":
            kind="Skeleton"
        elif label.startswith("T_"):
            kind="Texture2D"
        elif label.startswith("M_"):
            kind="MaterialInterface"
        else:
            raise ValueError("Unapproved character package "+label)
        result[key]=kind
    stage.require(len(result)==31 and sum(a=="AnimSequence" for a in result.values())==15,
                  "Approved character table")
    return result


def validate_edges(edges,root=ROOT):
    """Check every direct game hard reference, including packages with no users.

    Neither the reusable hero nor the test map can pull in other towns or
    server systems. ACL content must come from the engine's installed plugin.
    """
    here=products(root)
    hero=character()
    acl=set(NATIVE["acl"])
    stage.require(set(edges)==set(here)|set(hero),"Missing or extra roots in dependency census")
    links=set()
    for parent,refs in edges.items():
        for dep in refs:
            if dep.startswith(("/Engine/","/Script/")):
                continue
            if dep in acl and parent in hero:
                links.add(dep)
                continue
            allowed=hero if parent in hero else here
            stage.require(dep in allowed,f"Foreign or unresolved hard link {parent} -> {dep}")
            if parent==MAP:
                stage.require(dep==MAP,"The test map may contain the director only")
    stage.require(links==acl,"Review the installed animation compression dependencies")
    stage.require(FEED in edges[GAME+"/Surfaces/M_TV"],"Monitor texture default")
    return len(links)


def confirm_inputs(root=ROOT,ready=True,authored=False):
    root=stage.clean(root)
    raw=root/"PrivateIntake"
    stage.require({i.name for i in root.glob("*.uproject")}=={"BornToEscape.uproject"},
                  "This must be the detached recipient")
    public=stage.public_inputs(root)
    sealed=read(raw/"stage.json")
    includes={stage.INCLUDE+Path(p).name:sha for p,sha in NATIVE["borrowed"].items()}
    expect=set(public)|set(includes)|set(HERO)|{VOICE,DATA+"Reporter.tsv"}
    stage.require(set(sealed)==expect,"Recipient intake seal membership")
    stage.require(all(sealed[n]==v for n,v in {**public,**HERO}.items()) and
                  all(sealed[n][1]==v for n,v in includes.items()) and
                  sealed[VOICE]==stage.INTAKE["library"]["Freedom-Bridge.wav"],"Unapproved input")
    stage.check(root,sealed)
    for folder in ("Source","Config"):
        entries={name.split("/",1)[1] for name in expect if name.startswith(folder+"/")}
        stage.require(stage.regular_paths(root/folder)==entries,f"Additional recipient {folder} files")
    content=set(HERO)|{DATA+"Reporter.tsv"}
    if ready:
        prepared=read(raw/"ready.json")
        data={DATA+p for p in (*NATIVE["captions"],*NATIVE["envelopes"])}
        textures=read(root/"Assets/Surfaces.v1.json")["files"]
        audio=read(root/"Assets/Foley.v1.json")
        stems={"PrivateIntake/Generated/Surface01/"+k:v[1] for k,v in textures.items()}
        stems.update({f"PrivateIntake/Generated/Foley01/A_{k}.wav":v[1] for k,v in audio.items()})
        stage.require(set(prepared)==set(stems)|data|{NEWS,ARTHUR,TAPE},"Prepared media membership")
        stage.require(prepared[NEWS]==sealed[VOICE] and
                      prepared[ARTHUR]==read(root/"Assets/Dialogue.v1.json")["files"]["Arthur-Invitation-v1.wav"]
                      and prepared[TAPE]==read(root/"Assets/Dialogue.v1.json")["files"]["Night-Shift-v1.wav"]
                      and all(prepared[DATA+k][1]==sha for k,sha in NATIVE["captions"].items())
                      and prepared[DATA+"Reporter.tsv"]==sealed[DATA+"Reporter.tsv"]
                      and all(prepared[k][1]==sha for k,sha in stems.items())
                      and all(prepared[DATA+k][1]==sha for k,sha in NATIVE["envelopes"].items()),
                      "Voice, performance or media drift")
        stage.check(root,prepared)
        content.update(data)
    if authored:
        content.update(file_for(pkg) for pkg in products(root))
    table=stage.regular_paths(root/"Content")
    stage.require(table=={s.split("/",1)[1] for s in content},
                  "Unexpected, missing, external or loose file in detached Content")
    return len(sealed)

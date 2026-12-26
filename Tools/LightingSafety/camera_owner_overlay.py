"""#212: private native camera-owner overlay; produces a review only.
No map, lights, assets, saves, renderer or live code are edited by this tool.
The review diff normalizes final newlines; the generated source copies preserve
original line endings. Review and use the exact file hashes, not a blind patch.
Run with the exact staged private project and a new review directory.
"""
from pathlib import Path
import argparse
import difflib
import hashlib
import json
import re

MODULE = Path("Source/ElasticBandManV2")
FILES = ("EBMZermattExposure.cpp", "EBMZermattExposure.h", "EBMWorld.cpp")
HOST = {
    "H01": ("c046e66f51e1c8ef06a424c6f9a51499a8ebc111caea82358755c9c2c030a405", "ea2871c24a0ea2165771d08d719f318b691cf870017737364275bb456497fd3c", "71aece82e4dcc9f266b67efbe11d94c26d5b73618194642a5370cd697e57f958"),
    "Moonlight": ("ee978ab89dd414b631559883ab7e41e90d14c21461d7ddb91e4022093ea1b43f", "ea2871c24a0ea2165771d08d719f318b691cf870017737364275bb456497fd3c", "9aede06a7ef7a874a1344457ebef73cf9e3200df1a1ca672ff42762162da7034"),
    "D01": ("15962543f33352ea95a5b2c522810eac5d7130886e7ebdeee24be34c4be8f31b", "ea2871c24a0ea2165771d08d719f318b691cf870017737364275bb456497fd3c", "71aece82e4dcc9f266b67efbe11d94c26d5b73618194642a5370cd697e57f958")
}
def sha(b): return hashlib.sha256(b).hexdigest()
def once(s, old, new):
    if s.count(old) != 1: raise ValueError("Exclusive anchor required: " + old[:80])
    return s.replace(old,new,1)
def edit_exposure(s):
    # The regional controller owns its camera while Applied is true, whether
    # in Meridian or Zermatt, during day, night, and indoor exposure.
    s=once(s,"bool Applied=false;","bool Applied=false; float TargetBias=-9.f;")
    s=once(s,"void Restore()\n{", """void AdvanceRegionalBias(UCameraComponent& Camera,UWorld& W)
{
    // A 4 Hz target calculation must not write a 4 Hz brightness step.
    // Cap the EV change per frame, including after a stall.
    float& Bias=Camera.PostProcessSettings.AutoExposureBias;
    const float Dt=FMath::Clamp(W.GetDeltaSeconds(),0.f,.05f);
    Bias=FMath::FInterpConstantTo(Bias,TargetBias,Dt,2.5f);
}
void Restore()
{""")
    s=once(s,"        SavedCamera->PostProcessSettings=SavedSettings;","""        const float LastBias=SavedCamera->PostProcessSettings.AutoExposureBias;
        SavedCamera->PostProcessSettings=SavedSettings;
        // Preserve continuity for the generic owner's next interpolated tick.
        if(SavedSettings.bOverride_AutoExposureBias&&FMath::IsFinite(LastBias))
            SavedCamera->PostProcessSettings.AutoExposureBias=LastBias;""")
    pattern=r"bool OwnsH01NightCamera\(const UCameraComponent\* Camera\)\{return [^\n]+\}"
    found=re.findall(pattern,s)
    if len(found)!=1: raise ValueError("Ownership definition changed")
    s=once(s,found[0],"bool OwnsRegionalCamera(const UCameraComponent* Camera){return Applied&&Camera&&SavedCamera.Get()==Camera;}")
    s=once(s,"if(Applied&&W->GetTimeSeconds()-Last<.25){if(bH01GradeApplied)","if(Applied&&W->GetTimeSeconds()-Last<.25){AdvanceRegionalBias(*CC,*W);if(bH01GradeApplied)")
    s=once(s," Modify(Settings,Exposure);",""" TargetBias=Exposure;
 // Keep the current applied exposure for the first step into the region.
 Modify(Settings,FMath::IsFinite(Settings.AutoExposureBias)?Settings.AutoExposureBias:TargetBias);
 AdvanceRegionalBias(*CC,*W);""")
    return s
def build(project,out):
    src=project / MODULE
    originals={f:(src/f).read_bytes() for f in FILES}
    hashes=tuple(sha(originals[f]) for f in FILES)
    match=[name for name,v in HOST.items() if hashes==v]
    if len(match)!=1: raise ValueError("Unknown native source; do not apply")
    texts={f:originals[f].decode("utf-8-sig").replace("\r\n","\n") for f in FILES}
    edited=dict(texts)
    edited[FILES[0]]=edit_exposure(texts[FILES[0]])
    for f in FILES[1:]:
        edited[f]=once(texts[f],"OwnsH01NightCamera","OwnsRegionalCamera")
    edited[FILES[2]]=once(edited[FILES[2]],"// H01 exterior nighttime camera owns the bias while its local grade is active.","// The regional controller owns the bias in all active regional grades.")
    out.mkdir(parents=True,exist_ok=False)
    receipts={}
    patch=""
    for f in FILES:
        path=out/MODULE/f
        path.parent.mkdir(parents=True,exist_ok=True)
        before=originals[f]
        nl="\r\n" if b"\r\n" in before else "\n"
        raw=edited[f].replace("\n",nl).encode("utf-8")
        if before.startswith(b"\xef\xbb\xbf"): raw=b"\xef\xbb\xbf"+raw
        path.write_bytes(raw)
        receipts[f]={"before":sha(before),"after":sha(raw)}
        pathstr=(MODULE/f).as_posix()
        patch+="".join(difflib.unified_diff((texts[f].rstrip("\n")+"\n").splitlines(True),(edited[f].rstrip("\n")+"\n").splitlines(True),fromfile="a/"+pathstr,tofile="b/"+pathstr))
    (out/"camera_owner.patch").write_text(patch,encoding="utf-8",newline="\n")
    (out/"review.json").write_text(json.dumps({"variant":match[0],"files":receipts,"patch":sha(patch.encode()),"status":"SOURCE REVIEW ONLY; native frame evidence required"},indent=2)+"\n",encoding="utf-8",newline="\n")
    print(match[0],sha((out/"review.json").read_bytes()))
if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("project",type=Path);p.add_argument("review",type=Path)
    a=p.parse_args();build(a.project.resolve(),a.review.resolve())

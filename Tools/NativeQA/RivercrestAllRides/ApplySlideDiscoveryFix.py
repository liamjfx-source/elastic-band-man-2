"""Offline Rivercrest slide regression; --apply explicitly updates only slide cache."""
from pathlib import Path
import argparse,json,math,re
p=argparse.ArgumentParser();p.add_argument("project",type=Path);p.add_argument("--apply",action="store_true")
a=p.parse_args();root=a.project.resolve()
file=root/"Source/ElasticBandManV2/EBMRivercrestSlides.cpp"
s=file.read_text(encoding="utf-8-sig")
old='    if(!GetWorld()->GetMapName().Contains(TEXT("RivercrestResort")))return;\n'
assert s.count(old)==1
candidate=s.replace(old,'    // TargetPoint tags, not the package name, identify inherited Rivercrest slides.\n')
cache=candidate.split("void AEBMController::CacheRivercrestSlides()",1)[1].split("AActor* AEBMController::RivercrestSlidePrompt()",1)[0]
assert "GetMapName" not in cache and "TActorIterator<ATargetPoint>" in cache and "ActorHasTag(SlideTag)" in cache
data=json.loads((root/"Saved/RivercrestResortReceipt.json").read_text(encoding="utf-8-sig"))
slides=data["slides"];assert len(slides)==len({s["name"] for s in slides})==20
assert [int(re.match(r"WP(\d+)",r["name"])[1]) for r in slides]==list(range(1,21))
for r in slides:
    assert 4<=r["samples"]<=300 and 350<=r["length_cm"]<=60000
    v=r["entry"]+r["exit"];assert len(v)==6 and all(math.isfinite(x) for x in v)
    assert r["entry"][2]>r["exit"][2],r["name"]
    t=.05; distance=0
    drop=(r["entry"][2]-r["exit"][2])/r["length_cm"]
    speed=420
    for _ in range(1000):
        speed=max(500,min(1580,speed+t*(drop*920-125)))
        distance+=speed*t
        if distance>=r["length_cm"]:break
    assert distance>=r["length_cm"]
maps=[]
for fn in ("HighRidgeTenRunsReceipt.json","HighRidgeSnowParkReceipt.json"):
    maps.append(json.loads((root/"Saved"/fn).read_text(encoding="utf-8-sig"))["map"])
assert "RivercrestResort" in maps[0] and "RivercrestResort" not in maps[1]
b=(root/"Source/ElasticBandManV2/EBMBuildingInteractions.cpp").read_text(encoding="utf-8-sig")
assert 'TryRivercrestCoaster()||TryRivercrestSlide()' in b
assert 'ActorHasTag(TEXT("EBM_RIVERCREST_SLIDE")))TryRivercrestSlide(Target)' in b
assert 'EBMRivercrestSlideSmoke' in candidate
if a.apply:file.write_text(candidate,encoding="utf-8")
print(("APPLIED" if a.apply else "DRY RUN")+"; 20 unique receipt routes + duration bounds; old/new package regression; pointer/key routing anchors.")

"""Run in the private render directory, after all renders finish."""
from pathlib import Path
from PIL import Image, ImageStat
import hashlib,json
data=Path("private")
boards=Path("boards")
checks=json.loads((data/"mesh-checks.json").read_text())
assert len(checks)==4
for i,item in enumerate(checks,1):
    assert item["choice"]==i
    assert hashlib.sha256((data/f"choice-{i}.blend").read_bytes()).hexdigest()==item["sha256"]
    assert 15<item["lip_to_back_cm"]<40
    assert set(item["max_displacement_cm"])=={"Smile","Purse","Surprise"}
    card=Image.open(boards/f"0{i}.jpg")
    assert card.size==(2130,1590)
    face=Image.open(data/f"{i}-face.png").convert("RGBA")
    w,h=face.size
    # Slightly left of centre in the fixed 19-degree portrait camera.
    patch=face.crop((int(w*.35),int(h*.46),int(w*.43),int(h*.54)))
    mean=ImageStat.Stat(patch).mean
    assert max(mean[:3])<12 and mean[3]>245,(i,mean)
    item["mouth_sample_rgba"]=[round(x,2) for x in mean]
    assert Image.open(data/f"{i}-body.png").height>=1500
assert Image.open(boards/"palettes.jpg").size==(2400,500)
assert Image.open(boards/"lineup.jpg").size==(2460,1140)
gif=Image.open(data/"linked-lips.gif")
assert gif.n_frames==24
frames=[]
for i in range(24):
    gif.seek(i)
    frames.append(hashlib.sha256(gif.convert("RGB").tobytes()).hexdigest())
assert len(set(frames))>=20
receipt=dict(models=checks,animated_frames=len(frames),unique_frames=len(set(frames)),
             palette_names=["Classic","Candy","Ocean","Galaxy","Sunset","Forest"],
             scope="Blender geometry and presentation checks only. No production rig or UE acceptance.")
(boards/"checks.json").write_text(json.dumps(receipt,indent=2))
print("4 private mesh hashes, 4 cavity samples, 4 boards, palette lineup and 24-frame animation checked")

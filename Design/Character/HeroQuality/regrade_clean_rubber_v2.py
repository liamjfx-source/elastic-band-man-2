"""Regrade the owner's original GLB base-colour texels, without changing UV or shape."""
import argparse,io,json,struct,hashlib
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter
def make(master,out):
 with open(master,'rb') as f:
  f.read(12);n,t=struct.unpack('<II',f.read(8));d=json.loads(f.read(n)); n,t=struct.unpack('<II',f.read(8));bin=f.read(n)
 mat=d['materials'][0];idx=mat['pbrMetallicRoughness']['baseColorTexture']['index'];im=d['images'][d['textures'][idx]['source']];v=d['bufferViews'][im['bufferView']];o=v.get('byteOffset',0)
 src=Image.open(io.BytesIO(bin[o:o+v['byteLength']])).convert('RGB')
 # Soften baked fabric/noise while retaining seams and silhouette.
 src=Image.blend(src,src.filter(ImageFilter.GaussianBlur(2.5)),.62)
 result=Image.new('RGB',src.size)
 metrics={'chromatic_pixels':0,'dark_pixels':0,'changed_pixels':0}
 for y in range(0,src.height,256):
  z=min(y+256,src.height); a=np.asarray(src.crop((0,y,src.width,z)),dtype=np.float32)/255.
  r,g,b=a.transpose(2,0,1);mx=a.max(2);mn=a.min(2);delta=mx-mn;den=np.maximum(delta,1e-6)
  h=np.where(mx==r,((g-b)/den)%6,np.where(mx==g,(b-r)/den+2,(r-g)/den+4))/6
  sat=delta/np.maximum(mx,1e-6)
  chroma=np.clip((sat-.19)/.38,0,1)*np.clip((mx-.15)/.27,0,1)
  # Preserve black mouth and recessed shadow. Shift coloured bands to a clean
  # red / gold / blue family, retaining variations and texture detail.
  red=(h<.07)|(h>.91);gold=(h>=.07)&(h<.22);blue=(h>=.39)&(h<.77)
  target=np.where(red,.005,np.where(gold,.122,np.where(blue,.60,h)))
  dh=((target-h+.5)%1)-.5;h=(h+.54*chroma*dh)%1
  s=np.clip(sat+chroma*(.25+.2*(1-sat)),0,1)
  v=np.clip(mx+chroma*(np.power(mx,.70)-mx)*.75,0,1)
  # Neutral rubber remains neutral; lift the dull grey strands modestly,
  # not the deepest near-black cavities.
  neutral=(1-chroma)*np.clip((mx-.21)/.3,0,1)
  v=np.clip(v+neutral*(np.power(mx,.83)-mx)*.65,0,1)
  # Replace exposed dusty neutral bands with deep blue rubber while keeping black crevices.
  recolor=(1-np.clip((sat-.10)/.37,0,1))*np.clip((mx-.20)/.27,0,1)
  recolor*=.88
  recolor=np.power(recolor,.68)
  hp=h*6;i=np.floor(hp).astype(np.int32)%6;f=hp-np.floor(hp);p=v*(1-s);q=v*(1-f*s);t=v*(1-(1-f)*s)
  channels=[np.choose(i,[v,q,p,p,t,v]),np.choose(i,[t,v,v,q,p,p]),np.choose(i,[p,p,t,v,v,q])]
  rgb=np.stack(channels,axis=-1)
  # Stable RGB blending avoids hue noise in the neutral threads.
  blue=np.stack([v*.15, v*.46, v*.94],axis=-1)
  rgb=rgb*(1-recolor[...,None])+blue*recolor[...,None]
  rgb=np.clip(np.rint(rgb*255),0,255).astype('uint8')
  dark=mx<.18;orig=np.rint(a*255).astype('uint8');rgb[dark]=orig[dark]
  metrics['dark_pixels']+=int(dark.sum());metrics['chromatic_pixels']+=int((chroma>.5).sum());metrics['changed_pixels']+=int((rgb!=orig).any(2).sum())
  result.paste(Image.fromarray(rgb),(0,y))
 result.save(out,quality=96,subsampling=0,optimize=True)
 metrics.update(width=src.width,height=src.height,master_sha256=hashlib.sha256(Path(master).read_bytes()).hexdigest(),output_sha256=hashlib.sha256(Path(out).read_bytes()).hexdigest())
 Path(out).with_suffix('.json').write_text(json.dumps(metrics,indent=2))
 print(json.dumps(metrics))
if __name__=='__main__':
 ap=argparse.ArgumentParser();ap.add_argument('master');ap.add_argument('output');a=ap.parse_args();make(a.master,a.output)

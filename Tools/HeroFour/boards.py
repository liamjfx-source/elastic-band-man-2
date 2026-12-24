"""Typeset local comparison sheets from the actual Blender outputs."""
from PIL import Image,ImageDraw,ImageFont
import numpy as np, os,sys
from pathlib import Path
dst=Path('boards');dst.mkdir(exist_ok=True)
src=Path('private')
title=['Classic Coil','Slipstream','Heavyweight','Loopback']
sub=['Round crown, long arms and a balanced three-colour weave.',
     'A swept crest, tighter blue wraps and a leaner silhouette.',
     'Wide crossed bands, a broader chest and larger fists.',
     'A larger head, twin loose loops and low-swinging hands.']
gold='#ffce46';white='#f6f5ee';muted='#b5c4d1'
def font(sz,bold=False):
    return ImageFont.truetype(os.path.join(os.getenv('WINDIR','C:/Windows'),'Fonts','segoeuib.ttf' if bold else 'segoeui.ttf'),sz)
def text(xy,st,sz,c=white,bold=False):draw.text(xy,st,font=font(sz,bold),fill=c,anchor='lt')
def sheet(w,h):
    global canvas,draw
    canvas=Image.new('RGB',(w,h),'#0e151f');draw=ImageDraw.Draw(canvas)
def panel(x,y,w,h,image,foot=False):
    yy,xx=np.mgrid[:h,:w]
    vign=np.exp(-2.8*((xx/w-.5)**2+(yy/h-.4)**2))
    if foot:vign-=1.3*np.exp(-((xx/w-.48)**2/.05+(yy/h-.925)**2/.00028))
    base=np.clip(np.array([21,32,47])+vign[:,:,None]*np.array([26,36,41]),0,255)
    bg=Image.fromarray(base.astype('uint8'))
    q=Image.open(image).convert("RGBA")
    ratio=min(w/q.width,h/q.height)
    q=q.resize((round(q.width*ratio),round(q.height*ratio)),Image.Resampling.LANCZOS)
    bg.paste(q,((w-q.width)//2,(h-q.height)//2),q)
    canvas.paste(bg,(x,y))
def card(i):
    sheet(2130,1590)
    text((65,48),f'0{i}',91,gold,True);text((218,51),title[i-1],83,white,True)
    text((1660,69),'ELASTIC BAND MAN   /   V2',30,muted,True)
    panel(66,183,870,1278,src/f'{i}-body.png',True)
    panel(964,183,1100,1100,src/f'{i}-face.png')
    text((967,1329),'CLASSIC PALETTE     /     FACE DETAIL',26,gold,True)
    text((967,1393),sub[i-1],33,white)
    text((66,1501),'DESIGN STUDY     /     BLENDER CYCLES',24,muted,True)
    text((965,1501),'Mesh preview   •   Production rig pending selection',24,muted)
    canvas.save(dst/f'0{i}.jpg',quality=96,subsampling=0)
def compare():
    sheet(2460,1140)
    text((52,42),'Elastic Band Man',61,white,True)
    text((1910,68),'CHARACTER DESIGN     /     V2',29,gold,True)
    for i in range(5):
        x=50+i*474
        panel(x,158,458,777,'current.png' if i==0 else src/f'{i}-body.png',False)
        text((x,969),'Current hero' if not i else f'0{i}   '+title[i-1],36,muted if not i else white,True)
    text((51,1060),'Original rig in its rest pose     /     Four new mesh studies in the Classic colours     /     Same studio lighting',25,muted)
    canvas.save(dst/'lineup.jpg',quality=95,subsampling=0)
if __name__=='__main__':
    for i in range(1,5):
        if (src/f'{i}.blend').exists() and Image.open(src/f'{i}-face.png').width>600:card(i)
    if (dst/'04.jpg').exists(): compare()

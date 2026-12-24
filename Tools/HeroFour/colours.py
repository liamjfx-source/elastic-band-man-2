from studio import *
from PIL import Image,ImageDraw,ImageFont
import colorsys
out=Path("private")
palettes={'Classic':(.008,.12,.608),'Candy':(.92,.79,.52),'Ocean':(.52,.46,.64),'Galaxy':(.87,.73,.55),'Sunset':(.015,.085,.83),'Forest':(.09,.28,.46)}
with b.data.libraries.load(str((out/'choice-1.blend').resolve())) as (src,dst):
    dst.objects=[x for x in src.objects if x.startswith(('Head','Mouth'))]
for i,(title,hues) in enumerate(palettes.items()):
    for base in dst.objects:
        o=base.copy()
        s.collection.objects.link(o)
        o.location.x=(i-2.5)*.535
        o.rotation_euler.z=.21
        if o.name.startswith('Head'):
            for idx in range(9):
                j=idx%3
                h=hues[idx//3]+[0,.018,-.009][j]
                rgb=colorsys.hsv_to_rgb(h%1,[.97,.89,.98][j],[.94,1,.72][j])
                slot=o.material_slots[idx];slot.link='OBJECT'
                m=base.material_slots[idx].material.copy()
                m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(*[x**2.2 for x in rgb],1)
                slot.material=m
render(out/'palette.png',2400,400,3.21,1.48,0,1)
im=Image.open(out/'palette.png').convert('RGBA')
card=Image.new('RGB',(2400,500),'#16202e')
card.paste(im,(0,0),im)
d=ImageDraw.Draw(card)
for j,name in enumerate(palettes):
    d.text((200+j*400,442),name,font=ImageFont.truetype('C:/Windows/Fonts/segoeuib.ttf',36),fill='#f4f4f2',anchor='mm')
card.save('boards/palettes.jpg',quality=96,subsampling=0)

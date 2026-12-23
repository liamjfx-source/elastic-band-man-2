from pathlib import Path
from PIL import Image,ImageFont,ImageDraw
p=Path(__file__).resolve().parent
old=Image.open(p/'01_current_150k.png').convert('RGB');new=Image.open(p/'02_vivid_master.png').convert('RGB')
w,h=old.size
canvas=Image.new('RGB',(w*2+12,h+160),(15,20,30))
canvas.paste(old,(0,86));canvas.paste(new,(w+12,86))
d=ImageDraw.Draw(canvas)
font='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
sub='/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
t=ImageFont.truetype(font,34);f=ImageFont.truetype(font,27);small=ImageFont.truetype(sub,19)
d.text((34,22),'ELASTIC BAND MAN  /  HERO QUALITY REVIEW',font=t,fill='#f4f7fb')
d.text((32,h+101),'CURRENT RIG  •  150,000 TRIANGLES',font=f,fill='#d8dde6')
d.text((w+44,h+101),'MASTER  •  1,011,256 TRIANGLES',font=f,fill='#ffe389')
d.text((32,h+135),'Original texture and materials',font=small,fill='#a0aebd')
d.text((w+44,h+135),'Regraded rubber, same skeleton and pose',font=small,fill='#b2cfdf')
canvas.save(p/'Elastic-Band-Man-Hero-Comparison.png')

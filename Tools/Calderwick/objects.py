"""Author standalone, editable Wavefront objects using the UE source forms.

Units are metres. The file uses +Y up, +Z back. Import with Y up and -Z
forward. The pivots and component names also serve as the rigging manifest.
"""
from pathlib import Path
from forms import GLOW,PAINT
from watch import kit,crowns

OUT=Path(__file__).resolve().parents[2]/'Art'/'Calderwick'/'Models'

def obj(name,parts):
    OUT.mkdir(exist_ok=True,parents=True)
    target=OUT/(name+'.obj')
    used=set()
    base=1
    count=0
    with target.open('w',encoding='ascii',newline='\n') as out:
        out.write('# EBM V2 original geometry, metres, Y up\nmtllib '+name+'.mtl\n')
        for part,m in parts.items():
            out.write('o '+part+'\n')
            for x,y,z in m.points:out.write('v %.5f %.5f %.5f\n'%(x,z,-y))
            for u,v in m.uv:out.write('vt %.5f %.5f\n'%(u,v))
            active=None
            for a,b,c in m.faces:
                col=m.colours[a]
                if col!=active:
                    active=col;used.add(col)
                    out.write('usemtl '+col+'\n')
                out.write('f '+' '.join(f'{base+i}/{base+i}' for i in (a,b,c))+'\n')
            count+=len(m.faces)
            base+=len(m.points)
    with target.with_suffix('.mtl').open('w',encoding='ascii',newline='\n') as out:
        for k in sorted(used):
            rgb=[(v/255)**2.2 for v in bytes.fromhex(PAINT[k])]
            out.write('newmtl '+k+'\nKd %.5f %.5f %.5f\n'%tuple(rgb))
            out.write('Ke %.5f %.5f %.5f\n'%tuple(a*GLOW.get(k,0.)*5 for a in rgb))
            out.write('Ks 0.18 0.18 0.18\nNs 58\nd '+('0.33' if k=='glass' else '1')+'\n\n')
    print(target.name,len(parts),'components,',count,'triangles')

def watch_lineup():
    from forms import Mesh
    machines={}
    parts=kit()
    for i,(key,head) in enumerate(crowns().items()):
        for label,item in [('Body',parts['Watch']),('Eye',parts['Lens']),('Armour',parts['Armour']),('Head',head)]:
            m=Mesh()
            m.paste(item,(0.,(i-2)*2.631,0.))
            machines[key+'_'+label]=m
    obj('Custodians',machines)

if __name__=='__main__':
    from dungeons import chamber
    from landmarks import landmark
    import json
    base=OUT.parent
    scene=json.loads((base/'Calderwick.json').read_text(encoding='utf8'))
    below=json.loads((base/'Below.json').read_text(encoding='utf8'))
    core=next(r for r in below['levels'] if r['id']=='caldera2')
    archive=next(r for r in core['rooms'] if r['role']=='archive')
    from life import rolling
    from forms import Mesh
    obj('Watch',kit())
    watch_lineup()
    fleet={}
    for i,(name,shape) in enumerate(rolling().items()):
        item=Mesh()
        item.paste(shape,(0.,(i-2)*3.6,0.))
        fleet[name]=item
    obj('Traffic',fleet)
    obj('CoreLaboratory',chamber(archive,core['style'],core['id'])[0])
    for key,title in [('tower','Directorate'),('clock','MunicipalClock'),('trams','ChapelCross')]:
        obj(title,landmark(next(h for h in scene['hubs'] if h['id']==key)))

"""Write the editable, fully assembled Wavefront reference. No Unreal dependency."""
from pathlib import Path
from types import ModuleType
from hashlib import sha1
import sys
import collection


def read(root):
    source=root/'Tools/Meridian/forms.py'
    code=source.read_bytes().replace(b'\r\n',b'\n')
    if sha1(b'blob '+str(len(code)).encode()+b'\0'+code).hexdigest()!='db9b41e0551ab549a147d9e6b7942a281bca6a7a':
        raise RuntimeError('Expected #104 forms.py')
    f=ModuleType('metric')
    exec(compile(code,str(source),'exec'),f.__dict__)
    return collection.make(f)


def assembled(tag,p):
    side,kind=tag.split('_')
    sign=-1 if side=='L' else 1
    x,y,z=(u*v for u,v in zip(p,collection.SCALES[kind]))
    if kind=='Ski':
        x,y,z=z-77,x,y
    if kind=='Pole':
        # Parked in the snow beyond the corresponding outside edge.
        x,y,z=10-y,sign*18+x,z+52.5
    dx,dz={'Ski':(0,0),'Binding':(0,4),'Shell':(4,7),'Cuff':(-6,17),
           'Buckle':(3,23),'Pole':(0,0)}[kind]
    # Z-up, viewer looks along +X, wearer left is +Y.
    return (x+dx)*.01,-(y+15*sign)*.01,(z+dz+2)*.01


def write(root,dest):
    kit=read(root)
    dest.mkdir(parents=True,exist_ok=False)
    with (dest/'Snowline.mtl').open('x',encoding='ascii',newline='\n') as mtl:
        for name,(rgb,m) in collection.SWATCH.items():
            def linear(a):
                a=a/255.
                return a/12.92 if a<=.04045 else ((a+.055)/1.055)**2.4
            col=' '.join(f'{linear(n):.5f}' for n in bytes.fromhex(rgb))
            spec=.11+.67*m
            mtl.write(f'newmtl {name}\nKd {col}\nKs {spec:.3f} {spec:.3f} {spec:.3f}\n')
            mtl.write(f'Ns {16.+m*m*290.:.1f}\nillum 2\n\n')
    with (dest/'Snowline.obj').open('x',encoding='ascii',newline='\n') as obj:
        obj.write('# Snowline S01 - original 12-object source assembly. Metres, Z up.\nmtllib Snowline.mtl\n')
        first=1
        for tag,part in kit.items():
            obj.write('o '+tag+'\n')
            for point in part.points:
                obj.write('v %.6f %.6f %.6f\n'%assembled(tag,point))
            obj.write('s off\n')
            current=None
            for a,b,c in part.faces:
                if part.colours[a]!=current:
                    current=part.colours[a]
                    obj.write('usemtl '+current+'\n')
                obj.write(f'f {first+a} {first+c} {first+b}\n')
            first+=len(part.points)


if __name__=='__main__':
    write(Path(sys.argv[1]),Path(sys.argv[2]))

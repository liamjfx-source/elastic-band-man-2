"""Guarded source-only adapter for the private Rivercrest MonumentF baseline."""
import argparse,hashlib
from pathlib import Path
BASE={
 'EBMPowderTrail.cpp':'1eb86f10c1d36d811b29c6b7bfc83e3feA7206EF9B9A2468AA418BBA991B6F57'.lower(),
 'EBMAlpineSkiGear.inl':'74385d5c39c8238fe8a1a569bfcB7605A20E14853F15964597FD8FBDB7B6EF74'.lower(),
 'EBMAlpineRidgeLift.cpp':'cd250cea2b1296c56c2b1b3e78c4e614c6dc64c1a42419a05a3eeed8f0267695',
}
def prepare(root):
    src=Path(__file__).resolve().parents[3]/'Source'/'ElasticBandManV2'
    dest=root/'Source'/'ElasticBandManV2'; out={}
    for name,digest in BASE.items():
        p=dest/name; old=p.read_bytes()
        if hashlib.sha256(old).hexdigest()!=digest: raise ValueError(f'Stop: unexpected base {name}')
        out[p]=(src/name).read_bytes()
    p=dest/'EBMWorld.cpp'; raw=p.read_bytes(); crlf=b'\r\n' in raw
    text=raw.decode('utf-8-sig').replace('\r\n','\n')
    anchors={
        'void AEBMController::UpdateCameraZoom(float Dt, AEBMCharacter* CameraPawn)': 'void EBMUpdateSnowCamera(AEBMCharacter&,const FRotator&,float);\nvoid AEBMController::UpdateCameraZoom(float Dt, AEBMCharacter* CameraPawn)',
        '    if (FParse::Param(FCommandLine::Get(), TEXT("EBMCameraOrbitSmoke"))) TickCameraOrbitSmoke(*CameraPawn);':'    EBMUpdateSnowCamera(*CameraPawn,GetControlRotation(),Dt);\n    if (FParse::Param(FCommandLine::Get(), TEXT("EBMCameraOrbitSmoke"))) TickCameraOrbitSmoke(*CameraPawn);',
    }
    if 'void EBMUpdateSnowCamera(' in text:raise ValueError('Snow camera hook already present')
    for a,b in anchors.items():
        if text.count(a)!=1:raise ValueError('Camera anchor mismatch')
        text=text.replace(a,b,1)
    out[p]=(text.replace('\n','\r\n') if crlf else text).encode('utf-8')
    return out
if __name__=='__main__':
    ap=argparse.ArgumentParser();ap.add_argument('candidate',type=Path);ap.add_argument('--apply',action='store_true');args=ap.parse_args();out=prepare(args.candidate.resolve())
    for p,bytes_ in out.items():
        if args.apply:p.write_bytes(bytes_)
        print(('WROTE ' if args.apply else 'CHECKED ')+str(p))

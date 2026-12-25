"""Publish the original asset and source inventory from exact Git bytes.

Run with --revision <full commit> after publishing the design and source.
The inventory excludes only itself, to avoid a recursive content identity.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

ROOT=Path(__file__).resolve().parents[2]
AREAS=['Art/Calderwick','Tools/Calderwick','Source/ElasticBandManV2/Calderwick','Design/Calderwick']
TARGET='Design/Calderwick/MANIFEST.json'

def git(*args):
    return subprocess.check_output(['git',*args],cwd=ROOT)

def origin(path):
    suffix=Path(path).suffix
    if 'Concepts/' in path and suffix=='.png':return 'AI concept study, retain original, reference use only'
    if suffix in ('.obj','.mtl'):return 'Original editable model or palette via Tools/Calderwick/objects.py'
    if suffix in ('.cpp','.h'):return 'Native UE 5.9 source for the existing ElasticBandManV2 module'
    if suffix=='.py':return 'Project-owned authoring, editor or integration source'
    if suffix=='.json':return 'Original local game plan via '+('depths.py' if 'Below' in path else 'plan.py')
    if suffix=='.svg':return 'Local map plate via Tools/Calderwick/atlas.py'
    if suffix=='.png':return 'Local map plate export from adjacent SVG'
    return 'Project documentation'

def manifest(revision):
    if not re.fullmatch('[a-f0-9]{40}',revision):raise ValueError('Provide an exact commit')
    records=[]
    for ref in git('ls-tree','-r','-z',revision,'--',*AREAS).split(b'\0'):
        if not ref:continue
        meta,raw=ref.split(b'\t',1)
        path=raw.decode('utf8')
        if path==TARGET:continue
        mode,kind,blob=meta.decode('ascii').split()
        if kind!='blob' or mode not in ('100644','100755'):raise ValueError('Unexpected file kind at '+path)
        data=git('cat-file','blob',blob)
        records.append(dict(path=path,blob=blob,sha256=hashlib.sha256(data).hexdigest(),bytes=len(data),
                            role=origin(path)))
    return dict(schema=1,task='V2-025A',title='Calderwick',source_revision=revision,
        repository='liamjfx-source/elastic-band-man-2',
        units='Local metres and yaw degrees. UE world receipts in cm. Wavefront models Y up.',
        dependencies=['ElasticBandManV2 native UE 5.9, existing private combined donor with #37',
                      'Python 3.12 and Shapely 2.2.0 for offline geometry',
                      'UE Python, Geometry Script, Editor Scripting Utilities',
                      'Original project mesh helpers partly derived from Meridian #101 at 4eee09c11f015ad7567f27c852de51e5b3eb7bcc'],
        exclusions=['This self-referential inventory', 'Private world, profiles, captures and generated UE packages'],
        new_external_art_assets=[],review='Source only, native placement and all testing assigned to Dot',
        file_count=len(records),files=records)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--revision',required=True)
    data=manifest(p.parse_args().revision)
    (ROOT/TARGET).write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
    print('Authored Calderwick inventory for',data['file_count'],'files at',data['source_revision'])

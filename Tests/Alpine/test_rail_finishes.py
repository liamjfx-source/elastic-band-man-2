"""Compare the runtime palette to the locked GLB and exercise the material graph recipe."""
import argparse
import json
from pathlib import Path
import runpy
import subprocess
import sys
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

ROOT=Path(__file__).resolve().parents[2]
TOOLS=ROOT/'Tools/Alpine'
sys.path.insert(0,str(TOOLS))
import rail_finishes as palette
import rail_vehicle as vehicle

CXX='g++'


class Node:
    def __init__(self,kind):
        self.kind=kind
        self.values={}
        self.inputs={}

    def set_editor_property(self,key,value):
        self.values[key]=value


class Materials:
    """Small graph recorder. No engine evidence or real package is produced."""
    def __init__(self,root):
        self.root=root
        self.graphs={}
        self.log=[]

    def api(self):
        api=SimpleNamespace(
            Paths=SimpleNamespace(convert_relative_path_to_full=str,project_dir=lambda:self.root),
            AssetToolsHelpers=SimpleNamespace(get_asset_tools=lambda:self),
            MaterialEditingLibrary=self,EditorAssetLibrary=self,
            Material='Material',MaterialFactoryNew=object,
            LinearColor=lambda *rgba:rgba,log=self.log.append,
            BlendMode=SimpleNamespace(BLEND_TRANSLUCENT=1),
            TranslucencyLightingMode=SimpleNamespace(TLM_SURFACE_PER_PIXEL_LIGHTING=2))
        for name in ('VectorParameter','Constant','ScalarParameter','Fresnel','LinearInterpolate',
                     'Multiply','VertexColor','WorldPosition','Noise'):
            setattr(api,'MaterialExpression'+name,name)
        names=['BASE_COLOR','ROUGHNESS','METALLIC','OPACITY','EMISSIVE_COLOR','SPECULAR']
        api.MaterialProperty=SimpleNamespace(**{'MP_'+key:key for key in names})
        return api

    def does_asset_exist(self,name):
        return name.split('/')[-1] in self.graphs

    def create_asset(self,name,package,*_):
        if package!='/Game/RailTrial/Finishes' or name in self.graphs:raise ValueError(name)
        self.graphs[name]=Node(name)
        return self.graphs[name]

    def create_material_expression(self,mat,kind,x,y):
        self.mat=mat
        return Node(kind)

    def connect_material_expressions(self,src,output,dst,pin):
        if pin in dst.inputs or output:return False
        dst.inputs[pin]=src
        return True

    def connect_material_property(self,src,output,prop):
        return self.connect_material_expressions(src,output,self.mat,prop)

    def recompile_material(self,mat):
        if 'ROUGHNESS' not in mat.inputs:raise ValueError('roughness')

    def save_loaded_asset(self,mat,only_if_is_dirty):
        with (self.root/'Content/RailTrial/Finishes'/(mat.kind+'.uasset')).open('xb') as f:
            f.write(b'fixture')
        return not only_if_is_dirty


class Source(unittest.TestCase):
    def test_header_matches_all_sections(self):
        palette.verify()
        keys=[(rgb,kind) for (_,rgb,kind),_,_ in vehicle.batches(vehicle.GLB)]
        pairs=palette.entries()
        self.assertEqual(len(keys),265)
        self.assertEqual(set(keys),set(pairs))
        self.assertEqual(len(pairs),63)
        self.assertTrue(all(m==0. for (_,kind),(_,m) in pairs.items() if kind==1))
        expected={(0x10151a,0):(.58,.02),(0x080d12,0):(.77,0.),(0xcf4919,0):(.285,.14),
                  (0x293239,0):(.32,.6),(0x151e23,0):(.68,.01),(0xcbdfe5,1):(.044,0.),
                  (0xffedca,2):(.32,0.)}
        for k,pair in expected.items():self.assertEqual(pairs[k],pair)
        program=['#include "R48Finishes.h"','using namespace R48Finishes;',
                 'static_assert(Count==63);','static_assert(!lookup(0x01000000,0).Found);',
                 'static_assert(!lookup(0xcf4919,3).Found);','static_assert(!lookup(0,0).Found);']
        for (rgb,kind),(rough,metal) in pairs.items():
            lookup=f'lookup(0x{rgb:06x},{kind})'
            program.append(f'static_assert({lookup}.Found && {lookup}.Roughness=={rough:.6f}f '
                           f'&& {lookup}.Metallic=={metal:.6f}f);')
        subprocess.run([CXX,'-x','c++','-std=c++17','-fsyntax-only','-Werror','-Wall','-Wextra',
                        '-Wpedantic','-I',str(palette.OUTPUT.parent),'-'],
                       input='\n'.join(program),text=True,check=True,timeout=40)

    def test_stale_header_refused(self):
        with TemporaryDirectory() as tmp:
            bad=Path(tmp)/'old.h'
            bad.write_bytes(palette.header().replace(b'0.285000f',b'0.990000f'))
            with patch.object(palette,'OUTPUT',bad),self.assertRaisesRegex(ValueError,'stale'):
                palette.verify()

    def test_graph(self):
        for scenic in [False,True]:
            with TemporaryDirectory() as tmp:
                root=Path(tmp)
                folder=root/'Content/RailTrial'
                (folder/'Finishes').mkdir(parents=True)
                (folder/'POLARIS.r48v').touch()
                if scenic:(folder/'R48Forest.r48f').touch()
                (root/'R48-FILES.json').write_text(json.dumps(dict(build='R48-Train-Trial',engine='5.9')))
                desc='R48 passenger railway trial. Isolated from the main game.'
                (root/'ElasticBandManV2.uproject').write_text(json.dumps(dict(Description=desc)))
                mock=Materials(root)
                recipe=str(palette.OUTPUT.with_name('prepare_finishes.py'))
                with patch.dict(sys.modules,{'unreal':mock.api()}):
                    runpy.run_path(recipe)
                    with self.assertRaisesRegex(RuntimeError,'Existing finishes'):
                        runpy.run_path(recipe)
                self.assertEqual(mock.log,[f'EBM_R48_MATERIALS count={2+int(scenic)}'])
                paint=mock.graphs['M_R48_Paint'].inputs
                glass=mock.graphs['M_R48_Glass'].inputs
                for mat,value in [(paint,.37),(glass,.085)]:
                    self.assertEqual(mat['ROUGHNESS'].kind,'ScalarParameter')
                    self.assertEqual(mat['ROUGHNESS'].values,
                                     dict(parameter_name='R48Roughness',default_value=value))
                self.assertEqual(paint['METALLIC'].values,dict(parameter_name='R48Metallic',default_value=.18))
                self.assertNotIn('METALLIC',glass)
                self.assertEqual(glass['OPACITY'].inputs['Alpha'].kind,'Fresnel')
                self.assertEqual(paint['EMISSIVE_COLOR'].inputs['B'].values['parameter_name'],'Glow')
                if scenic:
                    terrain=mock.graphs['M_R48_Slope'].inputs
                    self.assertEqual(terrain['BASE_COLOR'].inputs['B'].inputs['World Position'].kind,
                                     'WorldPosition')


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--cxx',default='g++')
    args,tail=cli.parse_known_args()
    CXX=args.cxx
    unittest.main(argv=[sys.argv[0],*tail])

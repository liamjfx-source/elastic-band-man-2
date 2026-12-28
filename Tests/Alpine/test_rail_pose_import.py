"""Private animation-only import contract. Fake local files, no UE launch."""
import hashlib
import json
from pathlib import Path
import runpy
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from test_rail_finishes import Materials,Node,TOOLS

NAME='AN_Coil_R48Seat'
POSE='Pose/'+NAME+'.fbx'
FOLDER='/Game/RailTrial/Passenger'
SOURCE=TOOLS/'CoilTrial/prepare_seat.py'


class Sequence(Node):
    length=2.4

    def get_editor_property(self,key):
        return self.values[key]

    def get_play_length(self):
        return self.length


class Editor(Materials):
    def __init__(self,root):
        super().__init__(root)
        self.skeleton=object()
        self.clip=None
        self.duration=2.4
        self.wrong=False
        self.tasks=0

    def load_asset(self,path):
        if path=='/Game/Characters/ClassicCoil/SK_Coil_Skeleton':return self.skeleton
        if path=='/Game/Characters/ClassicCoil/AN_Coil_Lift':
            reference=Sequence('reference')
            reference.values['skeleton']=self.skeleton
            return reference
        if path!=FOLDER+'/'+NAME:raise ValueError(path)
        return self.clip

    def import_asset_tasks(self,tasks):
        task,=tasks
        self.tasks+=1
        assert Path(task.filename)==self.root/POSE
        assert task.automated and task.save and not task.replace_existing
        assert (task.destination_path,task.destination_name)==(FOLDER,NAME)
        o=task.options
        assert not o.automated_import_should_detect_type
        assert o.skeleton==self.skeleton and o.mesh_type_to_import=='animation'
        assert o.import_as_skeletal and o.import_animations and not o.import_mesh
        assert not o.import_materials and not o.import_textures
        assert o.anim_sequence_import_data.values['use_default_sample_rate']
        self.clip=Sequence('train')
        self.clip.length=self.duration
        self.clip.values['skeleton']=object() if self.wrong else self.skeleton
        (self.root/f'Content/RailTrial/Passenger/{NAME}.uasset').write_bytes(b'synthetic trial only')

    def api(self):
        ue=super().api()
        ue.AssetImportTask=SimpleNamespace
        ue.AnimSequence=Sequence
        ue.FBXImportType=SimpleNamespace(FBXIT_ANIMATION='animation')
        ue.FbxImportUI=lambda:SimpleNamespace(anim_sequence_import_data=Node('options'))
        return ue


class Checks(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root=root=Path(tmp.name)
        self.editor=Editor(root)
        harness=patch.dict(sys.modules,{'unreal':self.editor.api()})
        harness.start()
        self.addCleanup(harness.stop)
        for folder in ['Pose','Content/RailTrial/Passenger','Content/RailTrial/Finishes']:
            (root/folder).mkdir(parents=True)
        (root/'Content/RailTrial/POLARIS.r48v').touch()
        (root/POSE).write_bytes(b'synthetic train motion')
        digest=hashlib.sha256((root/POSE).read_bytes()).hexdigest()
        self.manifest=root/'R48-FILES.json'
        self.manifest.write_text(json.dumps(dict(engine='5.9',build='R48-Train-Trial',private=True,
            seat=NAME,files=[dict(path=POSE,sha256=digest)])))
        (root/'ElasticBandManV2.uproject').write_text(json.dumps(
            dict(Description='R48 passenger railway trial. Isolated from the main game.')))
        (root/'prepare_seat.py').write_bytes(SOURCE.read_bytes())

    def test_graph_sequence(self):
        runpy.run_path(str(TOOLS/'NativeTrial/prepare_finishes.py'))
        self.assertEqual(self.editor.tasks,1)
        self.assertEqual(self.editor.log,['EBM_R48_POSE_IMPORTED skeleton=1 duration_ms=2400',
                                          'EBM_R48_MATERIALS count=2'])
        with self.assertRaisesRegex(RuntimeError,'protected'):runpy.run_path(str(SOURCE))
        self.assertEqual(self.editor.tasks,1)

    def test_private_only(self):
        data=json.loads(self.manifest.read_text())
        data['private']=False
        self.manifest.write_text(json.dumps(data))
        with self.assertRaisesRegex(RuntimeError,'private'):runpy.run_path(str(SOURCE))
        self.assertEqual(self.editor.tasks,0)

    def test_original_source(self):
        (self.root/POSE).write_bytes(b'changed')
        with self.assertRaisesRegex(RuntimeError,'changed'):runpy.run_path(str(SOURCE))
        self.assertEqual(self.editor.tasks,0)

    def test_reject_different_skeleton(self):
        self.editor.wrong=True
        with self.assertRaisesRegex(RuntimeError,'Unverified'):runpy.run_path(str(SOURCE))

    def test_reject_short_clip(self):
        self.editor.duration=1.8
        with self.assertRaisesRegex(RuntimeError,'Unverified'):runpy.run_path(str(SOURCE))


if __name__=='__main__':unittest.main()

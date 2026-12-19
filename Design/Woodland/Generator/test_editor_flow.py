"""Mocked Editor orchestration; deliberately not proof of native APIs or collisions."""
import importlib.util
from pathlib import Path
import sys
from types import SimpleNamespace as N
from unittest import TestCase
from unittest.mock import patch

ROOT=Path(__file__).resolve().parents[3]


class Record:
    def get_editor_property(self,key): return getattr(self,key)
    def set_editor_property(self,key,value): setattr(self,key,value)
    @classmethod
    def static_class(cls): return cls
    @classmethod
    def get_name(cls): return cls.__name__


class Mesh(Record):
    def set_static_mesh(self,m): self.static_mesh=m
    def set_collision_profile_name(self,n): self.collision=n
    def get_collision_profile_name(self): return self.collision


class Actor(Record):
    def __init__(self,p,r):
        self.p,self.r=p,r
        self.static_mesh_component=Mesh()
    def get_class(self): return type(self)
    def get_actor_location(self): return self.p
    def get_actor_rotation(self): return self.r
    def get_actor_scale3d(self): return self.scale
    def set_actor_scale3d(self,s): self.scale=s
    def set_actor_label(self,s): self.label=s
    def set_folder_path(self,s): self.folder=s
    def set_actor_enable_collision(self,s): self.enable_collision=s


class Start(Actor): pass
class Point(Actor): pass
class Static(Actor): pass
class Cube(Record): pass
class PreviewMode(Record): pass


class MockEditor:
    def __init__(self):
        self.current="/Game/Maps/Woodland"
        self.maps={self.current:([object()],N())}
        self.play=False
        self.dirty=[]
        self.saves=0
        self.switches=0
        self.cube=Cube()
    def world(self):
        return N(get_path_name=lambda:self.current+".Map",
                 get_world_settings=lambda:self.maps[self.current][1])
    def new_level(self,dest,is_partitioned_world=False):
        assert not is_partitioned_world
        assert dest.startswith("/Game/Generated/Woodland/")
        assert dest not in self.maps
        self.maps[dest]=([],Record())
        self.current=dest
        self.switches+=1
        return True
    def load_level(self,dest):
        self.switches+=1
        self.current=dest
        return True
    def spawn(self,cls,p,r):
        a=cls(p,r)
        self.maps[self.current][0].append(a)
        return a
    def save(self):
        self.saves+=1
        return True
    def adapter(self):
        parts={}
        for name,obj in (
            ("LevelEditorSubsystem",N(load_level=self.load_level,new_level=self.new_level,save_current_level=self.save)),
            ("UnrealEditorSubsystem",N(get_game_world=lambda:self.play,get_editor_world=self.world)),
            ("EditorActorSubsystem",N(get_all_level_actors=lambda:self.maps[self.current][0],spawn_actor_from_class=self.spawn)),
            ("EditorAssetSubsystem",N(does_asset_exist=lambda name:name in self.maps,load_asset=lambda path:self.cube)),
        ): parts[name]=obj
        return N(**{n:n for n in parts}, get_editor_subsystem=parts.__getitem__,
                 EditorLoadingAndSavingUtils=N(get_dirty_map_packages=lambda:self.dirty),
                 Vector=lambda x,y,z:N(x=x,y=y,z=z),Rotator=N,Name=str,log=lambda s:None,
                 GameModeBase=PreviewMode,StaticMesh=Cube,StaticMeshActor=Static,PlayerStart=Start,TargetPoint=Point)


class EditorFlowTests(TestCase):
    def setUp(self):
        self.api=MockEditor()
        orig_sys_path=sys.path[:]
        self.addCleanup(lambda:sys.path.__setitem__(slice(None),orig_sys_path))
        spec=importlib.util.spec_from_file_location("test_subject",ROOT/"Content/Python/generate_woodland_013c.py")
        self.module=importlib.util.module_from_spec(spec)
        with patch.dict(sys.modules,{"unreal":self.api.adapter()}):
            spec.loader.exec_module(self.module)

    def test_generate_save_once_and_reuse_without_touching_prototype(self):
        base=self.api.maps[self.api.current]
        path=self.module.generate()
        self.assertNotEqual(path,"/Game/Maps/Woodland")
        self.assertIs(self.api.maps["/Game/Maps/Woodland"],base)
        made=self.api.maps[path][0]
        self.assertGreater(len(made),50)
        self.assertEqual(sum(isinstance(a,Start) for a in made),1)
        self.assertEqual(self.api.maps[path][1].default_game_mode,PreviewMode)
        self.assertEqual(self.api.saves,1)
        original_ids=[id(a) for a in made]
        self.assertEqual(self.module.generate(),path)
        self.assertEqual([id(a) for a in made],original_ids)
        self.assertEqual(self.api.saves,1)

    def test_dirty_world_or_pie_prevents_any_level_switch(self):
        self.api.dirty=["/Game/Maps/Woodland"]
        with self.assertRaisesRegex(RuntimeError,"dirty"):
            self.module.generate()
        self.api.dirty=[]
        self.api.play=True
        with self.assertRaisesRegex(RuntimeError,"Play-in-Editor"):
            self.module.generate()
        self.assertEqual((self.api.saves,self.api.switches),(0,0))

    def test_wrong_mesh_and_actor_scale_are_refused_on_reuse(self):
        path=self.module.generate()
        actor=next(a for a in self.api.maps[path][0] if isinstance(a,Static))
        actor.static_mesh_component.static_mesh=Cube()
        with self.assertRaisesRegex(RuntimeError,"Unexpected mesh"):
            self.module.generate()
        actor.static_mesh_component.static_mesh=self.api.cube
        actor.scale=N(x=0,y=1,z=1)
        with self.assertRaisesRegex(RuntimeError,"Unexpected mesh scale"):
            self.module.generate()
        self.assertEqual(self.api.saves,1)

    def test_wrong_game_mode_or_partial_map_is_not_overwritten(self):
        path=self.module.generate()
        recorded,settings=self.api.maps[path]
        settings.default_game_mode=None
        with self.assertRaisesRegex(RuntimeError,"preview game mode"):
            self.module.generate()
        settings.default_game_mode=PreviewMode
        recorded.pop()
        with self.assertRaisesRegex(ValueError,"incomplete"):
            self.module.generate()
        self.assertEqual(self.api.saves,1)

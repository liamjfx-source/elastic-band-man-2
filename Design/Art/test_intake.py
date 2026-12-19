import hashlib
import json
from pathlib import Path
import stat
import tempfile
import unittest
from zipfile import ZipFile, ZipInfo

import audit_intake as a


class Intake(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.archive=Path(self.temp.name)/"private.zip"
        self.contract=a.read(a.HERE/"intake_contract.json")
        self.slots=self.contract["character_slots"]

    def make(self,*entries):
        with ZipFile(self.archive,"w") as z:
            for name in entries:
                z.writestr(name,b"not a native asset")
        payload=self.archive.read_bytes()
        return {"bytes":len(payload),"sha256":hashlib.sha256(payload).hexdigest()}

    def test_unknown_is_not_missing(self):
        out=a.inventory(None,{},self.slots)
        self.assertEqual(set(out["filename_checks"].values()),{"not_checked"})
        self.assertFalse(out["archive_pin_verified"])

    def test_names_case_and_folders(self):
        pin=self.make("a/Hero_CHARACTER_UE5_MANNEQUIN.FBX","b/Hero_Walking.FBX",
                      "b/Hero_Running.FBX","c/Hero_LEDGE_HANG.FBX")
        out=a.inventory(self.archive,pin,self.slots)
        self.assertTrue(out["required_fbx_names_unique"])
        self.assertFalse(out["native_import_verified"])
        self.assertEqual(out["filename_checks"]["hang"],"candidate")
        self.assertEqual(out["filename_checks"]["idle"],"missing")
        self.assertNotIn("Hero",json.dumps(out))

    def test_ambiguous_aliases(self):
        pin=self.make("a/Hero_jump.fbx","b/Hero_jump_start.fbx")
        self.assertEqual(a.inventory(self.archive,pin,self.slots)["filename_checks"]["jump"],"ambiguous")

    def test_substring_is_not_suffix(self):
        pin=self.make("Hero_Walking.fbx.txt")
        self.assertEqual(a.inventory(self.archive,pin,self.slots)["filename_checks"]["walk"],"missing")

    def test_bad_pin(self):
        pin=self.make("Hero_Walking.fbx")
        for p in (dict(pin,bytes=0),dict(pin,sha256="0"*64)):
            with self.assertRaisesRegex(ValueError,"release pin"):
                a.inventory(self.archive,p,self.slots)

    def test_path_traversal_absolute_and_case_collision(self):
        for names in [("../file.fbx",),("C:/file.fbx",),("/file.fbx",),
                      ("folder\\file.fbx",),("dir/file.fbx","dir/FILE.FBX")]:
            with self.subTest(names=names),self.assertRaisesRegex(ValueError,"unsafe"):
                a.verify_archive(self.archive,self.make(*names))

    def test_reject_special_member(self):
        i=ZipInfo("asset.fbx")
        i.create_system=3
        i.external_attr=(stat.S_IFLNK|0o777)<<16
        with self.assertRaisesRegex(ValueError,"unsafe"):
            a.verify_archive(self.archive,self.make(i))

    def record(self,key):
        dest=next(s["target"] for s in self.slots if s["id"]==key)
        return dict(asset_path=dest,skeleton="/Game/Characters/EBM/EBM_Skeleton",
                    sha256="1"*64,approved_for_private_build=True,public_redistribution="withhold",
                    creator="Example",licence_ref="private record")

    def test_character_valid_with_private_only_rights(self):
        row=self.record("character") | dict(lod_triangles=[34000,14000,5500],material_slots=3,
            pbr={k:dict(srgb=v,max_side_px=1024) for k,v in self.contract["pbr"].items()})
        issues=a.audit_records({"assets":{"character":row}},self.contract)
        self.assertEqual(issues["character"],[])
        self.assertEqual(issues["idle"],["not_checked"])
        row["pbr"]["normal"]["srgb"]=True
        row["lod_triangles"]=[10000,10000,5500]
        issues=a.audit_records({"assets":{"character":row}},self.contract)["character"]
        self.assertIn("pbr_roles_color_space_or_size_invalid",issues)
        self.assertIn("lods_missing_or_over_budget",issues)

    def test_skeleton_and_preview_gate(self):
        hero,clip=self.record("character"),self.record("hang")
        clip.update(sampled_frames=18,preview_reviewed=True)
        inputs={"assets":{"character":hero,"hang":clip}}
        self.assertEqual(a.audit_records(inputs,self.contract)["hang"],[])
        clip.update(skeleton="/Game/Wrong",preview_reviewed=False)
        self.assertEqual(a.audit_records(inputs,self.contract)["hang"],
                         ["skeleton_does_not_match_character","native_pose_review_not_recorded"])

    def test_bad_provenance_target_and_samples(self):
        row=self.record("idle") | dict(approved_for_private_build=False,asset_path="/Game/Bad",
                                       sampled_frames=True,preview_reviewed=True)
        issues=a.audit_records({"assets":{"idle":row}},self.contract)["idle"]
        for expected in ("private_build_provenance_not_recorded","unexpected_target",
                         "animation_has_no_confirmed_motion_samples"):
            self.assertIn(expected,issues)

    def test_main_character_targets_match_existing_setup(self):
        setup=(a.HERE.parents[1]/"Content/Python/setup_v2.py").read_text()
        for s in self.slots:
            if s["build_required"]:
                self.assertIn(s["target"],setup)

    def test_scenery_targets_match_visual_manifest(self):
        visuals=(a.HERE.parents[1]/"Content/Python/woodland_013d/visuals.py").read_text()
        for dest in self.contract["scenery_slots"].values():
            self.assertIn(dest,visuals)

    def test_unexpected_ids_and_bad_shape(self):
        for record in ({"assets":[]},{"assets":{"wrong":{}}},{"assets":{"idle":True}}):
            with self.assertRaises(ValueError):
                a.audit_records(record,self.contract)


if __name__=="__main__":
    unittest.main()

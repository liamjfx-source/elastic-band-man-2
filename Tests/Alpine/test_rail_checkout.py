"""Replay a Windows text checkout without altering any real project input."""
import hashlib
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/Alpine'))
import embed_rail


class Checkout(unittest.TestCase):
    def test_both_endings(self):
        canonical=embed_rail.PROFILE.read_bytes().replace(b'\r\n',b'\n')
        expected=json.loads((ROOT/'Design/Alpine/rail_bed.json').read_bytes())['profile_sha256']
        with TemporaryDirectory() as temp:
            for name,sep in [('windows',b'\r\n'),('linux',b'\n')]:
                p=Path(temp)/(name+'.json')
                p.write_bytes(canonical.replace(b'\n',sep))
                self.assertEqual(hashlib.sha256(embed_rail.profile_bytes(p)).hexdigest(),expected)
                self.assertEqual(embed_rail.convert(p),embed_rail.INCLUDE.read_text(encoding='ascii'))
                p.write_bytes(b' '+p.read_bytes())
                self.assertNotEqual(hashlib.sha256(embed_rail.profile_bytes(p)).hexdigest(),expected)
                self.assertNotEqual(embed_rail.convert(p),embed_rail.INCLUDE.read_text(encoding='ascii'))

    def test_graphics_commandlet(self):
        script=(ROOT/'Tools/Alpine/NativeTrial/Run-R48.ps1').read_text(encoding='ascii')
        self.assertIn("'-AllowCommandletRendering'",script)
        self.assertIn("'-d3d12'",script)
        self.assertNotIn('-NullRHI',script)
        self.assertLess(script.index('Get-Process'),script.index('Start-Process'))


if __name__=='__main__':unittest.main()

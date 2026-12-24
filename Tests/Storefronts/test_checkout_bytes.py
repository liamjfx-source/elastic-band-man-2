"""Check Windows checkout behaviour without modifying the working tree or Git settings."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "Tools" / "Storefronts"))
import geometry
import finishes


@unittest.skipUnless(shutil.which("git"), "Git is needed to exercise Windows checkout conversion")
class CatalogueCheckout(unittest.TestCase):
    def test_autocrlf_keeps_manifests_valid(self):
        with tempfile.TemporaryDirectory() as temp:
            repo = Path(temp, "source")
            dest = Path(temp, "consumer")
            sub = geometry.READY.relative_to(ROOT)
            shutil.copytree(geometry.READY, repo / sub)
            shutil.copytree(finishes.ROOT, repo/sub.parent/"Finishes")
            shutil.copy2(finishes.PINS, repo/sub.parent/"finishes.json")
            shutil.copy2(ROOT / ".gitattributes", repo)
            (repo / "control.txt").write_bytes(b"first\nsecond\n")

            def git(*args):
                subprocess.run(["git", "-c", "core.autocrlf=true", "-c", "core.safecrlf=false",
                                "-c", "core.attributesFile=" + str(repo / "empty"), *args],
                               cwd=repo, capture_output=True, check=True)

            git("init", "--quiet")
            git("add", "--force", ".")
            git("checkout-index", "--all", "--prefix=" + dest.as_posix() + "/")
            self.assertEqual((dest / "control.txt").read_bytes(), b"first\r\nsecond\r\n")
            finishes.validate(dest/sub.parent/"finishes.json", dest/sub.parent/"Finishes")
            catalogues = sorted((dest / sub).glob("*.gltf"))
            self.assertTrue({"Fittings", "Stock", "Service"} <= {p.stem for p in catalogues})
            for path in catalogues:
                with self.subTest(name=path.stem):
                    self.assertEqual(path.read_bytes(), (geometry.READY / path.name).read_bytes())
                    geometry.catalogue(path.stem, path.parent)
                    path.write_bytes(path.read_bytes().replace(b"\n", b"\r\n"))
                    with self.assertRaisesRegex(ValueError, "Changed shop file"):
                        geometry.catalogue(path.stem, path.parent)


if __name__ == "__main__":
    unittest.main()

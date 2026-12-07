"""Base 59, the default drum engine (OP1F_DRUM_ENGINE_DEFAULT, module/build_r21_drum.cpp): tools/tests/host/
drum_default_test.cpp built for a 32-bit target and run (emscripten and node; skipped where they are not at hand), and
the recipe's side: "default": true sets the head's flag, the pack check takes it, nothing else changes."""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import pack_build as pb  # noqa: E402


class DrumDefault(unittest.TestCase):
    def test_the_default_on_the_pc(self):
        if not (shutil.which("em++") and shutil.which("node")):
            self.skipTest("needs em++ and node")
        with tempfile.TemporaryDirectory() as out:
            js = os.path.join(out, "drum_default_test.js")
            subprocess.run(["em++", "-std=c++17", "-DOP1F_HOST", "-I", os.path.join(ROOT, "module"),
                            os.path.join(ROOT, "tools", "tests", "host", "drum_default_test.cpp"), "-o", js], check=True, capture_output=True)
            done = subprocess.run(["node", js], capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertIn("all default drum engine cases passed", done.stdout)

    def test_the_recipe_s_default(self):
        plain = pb.drum_page_of_card(1, {"kind": "drum engine", "name": "chop", "shown": None}, [])
        self.assertEqual(plain[2], 0)
        default = pb.drum_page_of_card(1, {"kind": "drum engine", "name": "chop", "shown": None, "default": True}, [])
        self.assertEqual(default[2], pb.DRUM_DEFAULT)
        self.assertEqual(pb.DRUM_DEFAULT, 4)
        with self.assertRaises(ValueError):
            pb.drum_page_of_card(1, {"kind": "drum engine", "name": "chop", "shown": None, "default": 1}, [])
        with open(os.path.join(ROOT, "module", "build_r6e_card.h"), encoding="utf-8") as f:
            header = f.read()
        self.assertIn("enum { OP1F_DRUM_ENGINE_DEFAULT = 4 };", header)
        self.assertIn('extern "C" const unsigned op1f_drum_default_1 OP1F_NAMED("op1f_drum_default_1");', header)
        with open(os.path.join(ROOT, "packs", "base.json"), encoding="utf-8") as f:
            self.assertIn("op1f_drum_default_1", json.load(f)["exports"])


if __name__ == "__main__":
    unittest.main()

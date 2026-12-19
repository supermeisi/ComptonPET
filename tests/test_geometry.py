import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
CONVERTER = ROOT / "scripts" / "geometry_converter.py"
BINARY = Path(os.environ.get("COMPTONPET_BINARY", ROOT / "build" / "comptonpet"))


class GeometryTest(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.path = Path(self.directory.name)
        self.source = self.path / "geometry.yaml"
        self.output = self.path / "geometry.json"

    def convert(self):
        return subprocess.run(
            [sys.executable, str(CONVERTER), str(self.source), str(self.output)],
            text=True,
            capture_output=True,
        )

    def test_convert_example(self):
        self.source.write_text((ROOT / "geometry" / "example.yaml").read_text())
        result = self.convert()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(
            json.loads(self.output.read_text()),
            {
                "world": {"material": "G4_AIR", "size": [1000, 1000, 1000]},
                "volumes": [
                    {
                        "name": "Target",
                        "material": "G4_WATER",
                        "size": [100, 100, 100],
                        "position": [0, 0, 0],
                    }
                ],
            },
        )

    def test_invalid_input_does_not_replace_output(self):
        for source in ("- not a mapping", "world: [", "1: value",
                       "value: .nan", "value: &a [*a]"):
            with self.subTest(source=source):
                self.source.write_text(source)
                self.output.write_text("unchanged")
                result = self.convert()
                self.assertNotEqual(result.returncode, 0)
                self.assertIn("geometry conversion failed:", result.stderr)
                self.assertEqual(self.output.read_text(), "unchanged")

    def test_input_and_output_cannot_be_the_same_file(self):
        self.source.write_text("world: {}")
        result = subprocess.run(
            [sys.executable, str(CONVERTER), str(self.source), str(self.source)],
            text=True,
            capture_output=True,
        )
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(self.source.read_text(), "world: {}")

    @unittest.skipUnless(BINARY.is_file(), "build the application first")
    def test_detector_loads_converted_geometry_and_reports_errors(self):
        self.source.write_text(
            (ROOT / "geometry" / "example.yaml").read_text().replace(
                "Target", "TestBox"
            )
        )
        converted = self.convert()
        self.assertEqual(converted.returncode, 0, converted.stderr)
        macro = self.path / "run.mac"
        macro.write_text("/run/beamOn 0\n")

        def run(*args):
            return subprocess.run(
                [str(BINARY), *map(str, args)],
                cwd=ROOT,
                text=True,
                capture_output=True,
            )

        result = run("--geometry", self.output, macro)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("TestBox", result.stdout)
        result = run(macro)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Target", result.stdout)

        geometry = json.loads(self.output.read_text())
        geometry["volumes"][0]["size"][0] = 0
        self.output.write_text(json.dumps(geometry))
        result = run(macro, "--geometry", self.output)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("finite positive numbers", result.stderr)

        geometry["volumes"][0]["size"][0] = 100
        geometry["volumes"][0]["material"] = "not-a-material"
        self.output.write_text(json.dumps(geometry))
        result = run("--geometry", self.output, macro)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("unknown NIST material", result.stderr)

        geometry["volumes"][0]["material"] = "G4_WATER"
        geometry["volumes"].append(geometry["volumes"][0])
        self.output.write_text(json.dumps(geometry))
        result = run("--geometry", self.output, macro)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("duplicate or reserved volume name", result.stderr)

        result = run("--geometry", self.path / "missing.json", macro)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("cannot open geometry file", result.stderr)


if __name__ == "__main__":
    unittest.main()

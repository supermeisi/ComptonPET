import importlib.util
import os
from array import array
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


ROOT_DIR = Path(__file__).resolve().parents[1]
GENERATOR = ROOT_DIR / "scripts" / "generate_primaries.py"
BINARY = Path(os.environ.get("COMPTONPET_BINARY", ROOT_DIR / "build" / "comptonpet"))
HAS_PYROOT = importlib.util.find_spec("ROOT") is not None


class PrimaryGeneratorTest(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.path = Path(self.directory.name)
        self.output = self.path / "primaries.root"

    def generate(self, *args):
        return subprocess.run(
            [sys.executable, str(GENERATOR), str(self.output), *args],
            text=True,
            capture_output=True,
        )

    def test_invalid_parameters_do_not_overwrite_output(self):
        self.output.write_text("unchanged")
        for args in (
            ("--events", "0"),
            ("--energy", "nan"),
            ("--energy", "-1"),
            ("--position", "0", "inf", "0"),
            ("--direction", "0", "0", "0"),
            ("--direction", "nan", "0", "1"),
        ):
            with self.subTest(args=args):
                result = self.generate(*args)
                self.assertNotEqual(result.returncode, 0)
                self.assertEqual(self.output.read_text(), "unchanged")

    @unittest.skipUnless(HAS_PYROOT, "PyROOT is required")
    def test_unwritable_destination_reports_error(self):
        self.output = self.path / "missing" / "primaries.root"
        result = self.generate()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("ROOT generation failed:", result.stderr)
        self.assertNotIn("Traceback", result.stderr)

    @unittest.skipUnless(HAS_PYROOT, "PyROOT is required")
    def test_generated_tree(self):
        import ROOT

        result = self.generate(
            "-n", "2", "--energy", "0.511", "--position", "1", "2", "3",
            "--direction", "0", "3", "4",
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        root_file = ROOT.TFile.Open(str(self.output))
        self.addCleanup(root_file.Close)
        tree = root_file.Get("primaries")
        self.assertTrue(tree)
        self.assertEqual(tree.GetEntries(), 2)
        for entry in tree:
            for name, value in {
                "energy_MeV": 0.511, "x_mm": 1, "y_mm": 2, "z_mm": 3,
                "dx": 0, "dy": 0.6, "dz": 0.8,
            }.items():
                self.assertAlmostEqual(getattr(entry, name), value)

    @unittest.skipUnless(HAS_PYROOT and BINARY.is_file(), "PyROOT and built application required")
    def test_geant4_reads_events_and_reports_exhaustion(self):
        result = self.generate(
            "-n", "2", "--energy", "0.511", "--position", "1", "2", "3",
            "--direction", "0", "3", "4",
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        macro = self.path / "run.mac"
        macro.write_text(
            "/gun/particle e-\n/event/verbose 2\n/run/beamOn 1\n/run/beamOn 1\n"
        )

        def run():
            return subprocess.run(
                [str(BINARY), "--input", str(self.output), str(macro)],
                cwd=ROOT_DIR, text=True, capture_output=True,
            )

        result = run()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(
            result.stdout.count(
                "Primary particle (gamma) --- Transferred with momentum (0,0.3066,0.4088)"
            ),
            2,
        )
        macro.write_text("/run/beamOn 3\n")
        result = run()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("ROOT input has no more primary events", result.stderr)

        self.output.unlink()
        result = run()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("cannot read primaries tree", result.stderr)

    @unittest.skipUnless(HAS_PYROOT and BINARY.is_file(), "PyROOT and built application required")
    def test_geant4_rejects_malformed_input(self):
        import ROOT

        macro = self.path / "run.mac"
        macro.write_text("/run/beamOn 1\n")

        def run():
            return subprocess.run(
                [str(BINARY), "--input", str(self.output), str(macro)],
                cwd=ROOT_DIR, text=True, capture_output=True,
            )

        for missing_column in (True, False):
            with self.subTest(missing_column=missing_column):
                root_file = ROOT.TFile.Open(str(self.output), "RECREATE")
                tree = ROOT.TTree("primaries", "Gamma primaries")
                columns = {}
                for name, value in {
                    "energy_MeV": 1.0, "x_mm": 0.0, "y_mm": 0.0,
                    "z_mm": -200.0, "dx": 0.0, "dy": 0.0,
                    "dz": 1.0 if missing_column else 0.0,
                }.items():
                    if missing_column and name == "x_mm":
                        continue
                    columns[name] = array("d", [value])
                    tree.Branch(name, columns[name], f"{name}/D")
                tree.Fill()
                tree.Write()
                root_file.Close()
                result = run()
                self.assertNotEqual(result.returncode, 0)
                self.assertIn("invalid primary event in ROOT input", result.stderr)


if __name__ == "__main__":
    unittest.main()

import importlib.util
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
WRAPPER = ROOT / "scripts" / "run_simulation.py"
SPEC = importlib.util.spec_from_file_location("run_simulation", WRAPPER)
simulation = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(simulation)


class SimulationWrapperTest(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.path = Path(self.directory.name)
        self.executable = self.path / "fake simulation"
        self.executable.write_text(
            "#!/usr/bin/env python3\n"
            "import json, sys\n"
            "print(json.dumps(sys.argv[1:]))\n"
            "print('simulation stderr', file=sys.stderr)\n"
            "sys.exit(7 if 'fail.mac' in sys.argv else 0)\n"
        )
        self.executable.chmod(0o755)

    def run_wrapper(self, *args):
        return subprocess.run(
            [sys.executable, str(WRAPPER), "--executable", str(self.executable), *args],
            cwd=self.path, text=True, capture_output=True,
        )

    def test_passes_arguments_and_streams_output(self):
        result = self.run_wrapper(
            "macro with spaces.mac", "--geometry", "geometry file.json",
            "--input", "primary events.root",
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(json.loads(result.stdout), [
            "--geometry", "geometry file.json", "--input", "primary events.root",
            "macro with spaces.mac",
        ])
        self.assertIn("simulation stderr", result.stderr)

    def test_no_arguments_starts_interactive_mode(self):
        result = self.run_wrapper()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(json.loads(result.stdout), [])

    def test_failure_is_propagated(self):
        result = self.run_wrapper("fail.mac")
        self.assertEqual(result.returncode, 7)
        self.assertIn("simulation stderr", result.stderr)
        with self.assertRaises(subprocess.CalledProcessError) as raised:
            simulation.run_simulation("fail.mac", executable=self.executable)
        self.assertEqual(raised.exception.returncode, 7)

    def test_missing_executable_reports_error(self):
        self.executable.unlink()
        result = self.run_wrapper()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Could not start simulation:", result.stderr)
        self.assertNotIn("Traceback", result.stderr)


if __name__ == "__main__":
    unittest.main()

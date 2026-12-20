#!/usr/bin/env python3
"""Run the ComptonPET simulation in a subprocess."""

import argparse
from pathlib import Path
import subprocess
import sys


DEFAULT_EXECUTABLE = Path(__file__).resolve().parents[1] / "build" / "comptonpet"


def run_simulation(macro=None, *, geometry=None, input_file=None,
                   executable=DEFAULT_EXECUTABLE):
    """Run the simulation, raising an exception if it cannot run or fails."""
    command = [str(executable)]
    if geometry is not None:
        command.extend(("--geometry", str(geometry)))
    if input_file is not None:
        command.extend(("--input", str(input_file)))
    if macro is not None:
        command.append(str(macro))
    return subprocess.run(command, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("macro", nargs="?", help="Geant4 macro (omit for interactive UI)")
    parser.add_argument("--geometry", help="geometry JSON file")
    parser.add_argument("--input", dest="input_file", help="ROOT primary events file")
    parser.add_argument(
        "--executable", default=str(DEFAULT_EXECUTABLE),
        help="simulation executable (default: build/comptonpet in the project)",
    )
    args = parser.parse_args()

    try:
        run_simulation(
            args.macro, geometry=args.geometry, input_file=args.input_file,
            executable=args.executable,
        )
    except subprocess.CalledProcessError as error:
        return error.returncode if error.returncode > 0 else 128 - error.returncode
    except OSError as error:
        print(f"Could not start simulation: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

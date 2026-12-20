#!/usr/bin/env python3
"""Generate a ROOT tree of gamma-ray primaries for ComptonPET."""

import argparse
from array import array
import math
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="output ROOT file (overwritten)")
    parser.add_argument("-n", "--events", type=int, default=10, help="number of events")
    parser.add_argument("--energy", type=float, default=1.0, help="gamma energy in MeV")
    parser.add_argument(
        "--position", type=float, nargs=3, default=(0.0, 0.0, -200.0),
        metavar=("X", "Y", "Z"), help="position in mm",
    )
    parser.add_argument(
        "--direction", type=float, nargs=3, default=(0.0, 0.0, 1.0),
        metavar=("DX", "DY", "DZ"), help="momentum direction",
    )
    args = parser.parse_args()

    if args.events <= 0:
        parser.error("--events must be positive")
    if not math.isfinite(args.energy) or args.energy <= 0:
        parser.error("--energy must be finite and positive")
    if not all(math.isfinite(value) for value in args.position):
        parser.error("--position must contain finite values")
    magnitude = math.hypot(*args.direction)
    if not math.isfinite(magnitude) or magnitude == 0:
        parser.error("--direction must be finite and nonzero")

    try:
        import ROOT
    except ImportError:
        parser.exit(1, "ROOT generation failed: PyROOT is not available\n")

    try:
        output = ROOT.TFile.Open(str(args.output), "RECREATE")
    except OSError as error:
        parser.exit(1, f"ROOT generation failed: {error}\n")
    if not output or output.IsZombie():
        parser.exit(1, f"ROOT generation failed: cannot create {args.output}\n")
    try:
        tree = ROOT.TTree("primaries", "Gamma primaries")
        values = (
            args.energy, *args.position,
            *(component / magnitude for component in args.direction),
        )
        columns = {}
        for name, value in zip(
            ("energy_MeV", "x_mm", "y_mm", "z_mm", "dx", "dy", "dz"), values
        ):
            columns[name] = array("d", [value])
            tree.Branch(name, columns[name], f"{name}/D")
        for _ in range(args.events):
            if tree.Fill() < 0:
                raise OSError("failed to fill ROOT tree")
        if tree.Write() <= 0 or output.TestBit(ROOT.TFile.kWriteError):
            raise OSError("failed to write ROOT tree")
    except OSError as error:
        parser.exit(1, f"ROOT generation failed: {error}\n")
    finally:
        output.Close()


if __name__ == "__main__":
    main()

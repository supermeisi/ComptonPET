# Minimal Geant4 project

This project builds a small Geant4 application. It creates a 1 m
air world with a 10 cm water target, fires 1 MeV gamma particles through the
target, and uses Geant4's `FTFP_BERT` reference physics list.

## Build

Make sure Geant4 is installed with UI and visualization support, its
environment is configured, and the nlohmann-json CMake package is installed,
then run:

```sh
cmake -S . -B build
cmake --build build
```

## Run

Launch without arguments to open the Geant4 UI and display the geometry:

```sh
./build/comptonpet
```

Run a batch macro:

```sh
./build/comptonpet macros/run.mac
```

The default geometry display is configured by `macros/vis.mac`.

### Python subprocess wrapper

The wrapper runs the built simulation as a subprocess, forwarding its output
and exit status. Paths are relative to the current working directory:

```sh
python3 scripts/run_simulation.py macros/run.mac
python3 scripts/run_simulation.py --geometry geometry.json --input primaries.root macros/run.mac
```

Omit the macro for the interactive UI. Use `--executable` to select a
different build. The interactive UI expects `macros/vis.mac` relative to the
current working directory, just like the executable.

The wrapper can also be imported from Python:

```python
from scripts.run_simulation import run_simulation

run_simulation("macros/run.mac", geometry="geometry.json")
```

The function waits for completion and returns a `subprocess.CompletedProcess`.
It raises `subprocess.CalledProcessError` for a nonzero exit status and
`OSError` if the executable cannot be started.

## ROOT primary events

The generator requires Python 3 and PyROOT from a ROOT installation configured
for that Python interpreter (for example, by sourcing ROOT's `thisroot.sh`).
It creates a ROOT `TTree` named `primaries`, with one gamma per event:

```sh
python3 scripts/generate_primaries.py primaries.root --events 10 \
  --energy 0.511 --position 0 0 -200 --direction 0 0 1
./build/comptonpet --input primaries.root macros/run.mac
```

The output file is overwritten. Energy is in MeV, position is in mm, and
direction is normalized. Defaults match the built-in particle gun: a 1 MeV
gamma at (0, 0, -200) mm traveling along +z. Use `--help` for all options.
Each event is identical; this generator does not sample a distribution.

The tree contains scalar double branches `energy_MeV`, `x_mm`, `y_mm`,
`z_mm`, `dx`, `dy`, and `dz`. The application reads one row per Geant4 event,
in order, across successive runs; it reports an error if the file runs out.
Set `/run/beamOn` to at most the number of remaining rows. `--input` can be
combined with `--geometry`, in either order. Without `--input`, the original
particle gun and its Geant4 UI commands are unchanged. ROOT itself is not
required to build the application: Geant4's ROOT analysis reader reads the
file.

## Geometry from YAML

The converter requires Python 3 and PyYAML (`python3 -m pip install -r
requirements.txt`). Convert the example and load it with:

```sh
python3 scripts/geometry_converter.py geometry/example.yaml geometry.json
./build/comptonpet --geometry geometry.json macros/run.mac
```

Omit the macro to use the UI, or omit `--geometry` to use the original
hard-coded geometry. The macro and `--geometry` may appear in either order.

The YAML document has a `world` mapping and a `volumes` list. All volumes
are axis-aligned boxes placed directly in the world. `size` is the full
length in each of the x, y and z directions, and `position` is the center
relative to the world center; both are in millimeters. The world is centered
at the origin. Sizes must be positive, positions finite, names unique (and
not `World`), and materials must be Geant4 NIST material names. The converter
preserves the YAML structure as JSON; the application validates the geometry
when loading it. Geant4 reports overlaps during construction.

Run the converter and detector integration tests after building:

```sh
python3 -m unittest discover -s tests -v
```

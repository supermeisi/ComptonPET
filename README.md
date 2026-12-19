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

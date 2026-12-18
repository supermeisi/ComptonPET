# Minimal Geant4 project

This project builds a small Geant4 application. It creates a 1 m
air world with a 10 cm water target, fires 1 MeV gamma particles through the
target, and uses Geant4's `FTFP_BERT` reference physics list.

## Build

Make sure Geant4 is installed with UI and visualization support and its
environment is configured, then run:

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

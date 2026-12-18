# Minimal Geant4 project

This project builds a small batch-mode Geant4 application. It creates a 1 m
air world with a 10 cm water target, fires 1 MeV gamma particles through the
target, and uses Geant4's `FTFP_BERT` reference physics list.

## Build

Make sure Geant4 is installed and its environment is configured, then run:

```sh
cmake -S . -B build
cmake --build build
```

## Run

Run 10 events with the default configuration:

```sh
./build/comptonpet
```

Or execute a Geant4 macro:

```sh
./build/comptonpet macros/run.mac
```

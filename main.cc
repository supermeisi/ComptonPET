#include "ActionInitialization.hh"
#include "DetectorConstruction.hh"

#include "G4PhysListFactory.hh"
#include "G4RunManager.hh"
#include "G4UIExecutive.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"
#include "G4VModularPhysicsList.hh"
#include "G4ios.hh"

#include <exception>
#include <memory>
#include <string>

int main(int argc, char** argv) {
  std::string geometryPath;
  std::string inputPath;
  std::string macroPath;
  for (int i = 1; i < argc; ++i) {
    const std::string argument = argv[i];
    if (argument == "--geometry" && i + 1 < argc && geometryPath.empty()) {
      geometryPath = argv[++i];
      if (geometryPath.empty()) {
        G4cerr << "Geometry path must not be empty." << G4endl;
        return 1;
      }
    } else if (argument == "--input" && i + 1 < argc && inputPath.empty()) {
      inputPath = argv[++i];
      if (inputPath.empty()) {
        G4cerr << "Input path must not be empty." << G4endl;
        return 1;
      }
    } else if (!argument.empty() && argument[0] != '-' && macroPath.empty()) {
      macroPath = argument;
    } else {
      G4cerr << "Usage: " << argv[0]
             << " [--geometry geometry.json] [--input primaries.root] [macro-file]"
             << G4endl;
      return 1;
    }
  }

  auto runManager = std::make_unique<G4RunManager>();
  runManager->SetUserInitialization(
      new comptonpet::DetectorConstruction(geometryPath));

  G4PhysListFactory physicsListFactory;
  std::unique_ptr<G4VModularPhysicsList> physicsList(
      physicsListFactory.GetReferencePhysList("FTFP_BERT"));
  if (!physicsList) {
    G4cerr << "Could not create the FTFP_BERT physics list." << G4endl;
    return 1;
  }
  runManager->SetUserInitialization(physicsList.release());
  try {
    runManager->SetUserInitialization(
        new comptonpet::ActionInitialization(inputPath));
    runManager->Initialize();
  } catch (const std::exception& error) {
    G4cerr << "Failed to initialize simulation: " << error.what() << G4endl;
    return 1;
  }

  if (!macroPath.empty()) {
    const std::string command = "/control/execute " + macroPath;
    try {
      return G4UImanager::GetUIpointer()->ApplyCommand(command) == 0 ? 0 : 1;
    } catch (const std::exception& error) {
      G4cerr << "Simulation failed: " << error.what() << G4endl;
      return 1;
    }
  }

  auto visualizationManager = std::make_unique<G4VisExecutive>();
  visualizationManager->Initialize();

  G4UIExecutive ui(1, argv);
  const G4int status =
      G4UImanager::GetUIpointer()->ApplyCommand("/control/execute macros/vis.mac");
  if (status != 0) {
    return 1;
  }
  try {
    ui.SessionStart();
  } catch (const std::exception& error) {
    G4cerr << "Simulation failed: " << error.what() << G4endl;
    return 1;
  }
  return 0;
}

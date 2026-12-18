#include "ActionInitialization.hh"
#include "DetectorConstruction.hh"

#include "G4PhysListFactory.hh"
#include "G4RunManager.hh"
#include "G4UIExecutive.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"
#include "G4VModularPhysicsList.hh"
#include "G4ios.hh"

#include <memory>
#include <string>

int main(int argc, char** argv) {
  if (argc > 2) {
    G4cerr << "Usage: " << argv[0] << " [macro-file]" << G4endl;
    return 1;
  }

  auto runManager = std::make_unique<G4RunManager>();
  runManager->SetUserInitialization(new comptonpet::DetectorConstruction);

  G4PhysListFactory physicsListFactory;
  std::unique_ptr<G4VModularPhysicsList> physicsList(
      physicsListFactory.GetReferencePhysList("FTFP_BERT"));
  if (!physicsList) {
    G4cerr << "Could not create the FTFP_BERT physics list." << G4endl;
    return 1;
  }
  runManager->SetUserInitialization(physicsList.release());
  runManager->SetUserInitialization(new comptonpet::ActionInitialization);
  runManager->Initialize();

  if (argc == 2) {
    const std::string command = "/control/execute " + std::string(argv[1]);
    return G4UImanager::GetUIpointer()->ApplyCommand(command) == 0 ? 0 : 1;
  }

  auto visualizationManager = std::make_unique<G4VisExecutive>();
  visualizationManager->Initialize();

  G4UIExecutive ui(argc, argv);
  const G4int status =
      G4UImanager::GetUIpointer()->ApplyCommand("/control/execute macros/vis.mac");
  if (status != 0) {
    return 1;
  }
  ui.SessionStart();
  return 0;
}

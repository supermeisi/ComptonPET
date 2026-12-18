#include "G4Box.hh"
#include "G4Gamma.hh"
#include "G4LogicalVolume.hh"
#include "G4NistManager.hh"
#include "G4PVPlacement.hh"
#include "G4ParticleGun.hh"
#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "G4VModularPhysicsList.hh"
#include "G4VUserActionInitialization.hh"
#include "G4VUserDetectorConstruction.hh"
#include "G4VUserPrimaryGeneratorAction.hh"
#include "G4UImanager.hh"
#include "G4ios.hh"
#include "G4PhysListFactory.hh"

#include <memory>
#include <string>

namespace {

class DetectorConstruction final : public G4VUserDetectorConstruction {
 public:
  G4VPhysicalVolume* Construct() override {
    auto* materials = G4NistManager::Instance();
    auto* air = materials->FindOrBuildMaterial("G4_AIR");
    auto* water = materials->FindOrBuildMaterial("G4_WATER");

    auto* worldSolid = new G4Box("World", 50.0 * cm, 50.0 * cm, 50.0 * cm);
    auto* worldLogical = new G4LogicalVolume(worldSolid, air, "World");
    auto* world = new G4PVPlacement(nullptr, G4ThreeVector(), worldLogical,
                                    "World", nullptr, false, 0, true);

    auto* targetSolid = new G4Box("Target", 5.0 * cm, 5.0 * cm, 5.0 * cm);
    auto* targetLogical = new G4LogicalVolume(targetSolid, water, "Target");
    new G4PVPlacement(nullptr, G4ThreeVector(), targetLogical, "Target",
                      worldLogical, false, 0, true);

    return world;
  }
};

class PrimaryGeneratorAction final : public G4VUserPrimaryGeneratorAction {
 public:
  PrimaryGeneratorAction() : particleGun_(std::make_unique<G4ParticleGun>(1)) {
    particleGun_->SetParticleDefinition(G4Gamma::GammaDefinition());
    particleGun_->SetParticleEnergy(1.0 * MeV);
    particleGun_->SetParticlePosition(G4ThreeVector(0.0, 0.0, -20.0 * cm));
    particleGun_->SetParticleMomentumDirection(G4ThreeVector(0.0, 0.0, 1.0));
  }

  void GeneratePrimaries(G4Event* event) override {
    particleGun_->GeneratePrimaryVertex(event);
  }

 private:
  std::unique_ptr<G4ParticleGun> particleGun_;
};

class ActionInitialization final : public G4VUserActionInitialization {
 public:
  void Build() const override {
    SetUserAction(new PrimaryGeneratorAction);
  }
};

}  // namespace

int main(int argc, char** argv) {
  if (argc > 2) {
    G4cerr << "Usage: " << argv[0] << " [macro-file]" << G4endl;
    return 1;
  }

  auto runManager = std::make_unique<G4RunManager>();
  runManager->SetUserInitialization(new DetectorConstruction);

  G4PhysListFactory physicsListFactory;
  std::unique_ptr<G4VModularPhysicsList> physicsList(
      physicsListFactory.GetReferencePhysList("FTFP_BERT"));
  if (!physicsList) {
    G4cerr << "Could not create the FTFP_BERT physics list." << G4endl;
    return 1;
  }
  runManager->SetUserInitialization(physicsList.release());
  runManager->SetUserInitialization(new ActionInitialization);
  runManager->Initialize();

  if (argc == 2) {
    const std::string command = "/control/execute " + std::string(argv[1]);
    return G4UImanager::GetUIpointer()->ApplyCommand(command) == 0 ? 0 : 1;
  }

  runManager->BeamOn(10);
  return 0;
}

#include "DetectorConstruction.hh"

#include "G4Box.hh"
#include "G4Colour.hh"
#include "G4LogicalVolume.hh"
#include "G4NistManager.hh"
#include "G4PVPlacement.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "G4VisAttributes.hh"

namespace comptonpet {

G4VPhysicalVolume* DetectorConstruction::Construct() {
  auto* materials = G4NistManager::Instance();
  auto* air = materials->FindOrBuildMaterial("G4_AIR");
  auto* water = materials->FindOrBuildMaterial("G4_WATER");

  auto* worldSolid = new G4Box("World", 50.0 * cm, 50.0 * cm, 50.0 * cm);
  auto* worldLogical = new G4LogicalVolume(worldSolid, air, "World");
  worldLogical->SetVisAttributes(G4VisAttributes::GetInvisible());
  auto* world = new G4PVPlacement(nullptr, G4ThreeVector(), worldLogical,
                                  "World", nullptr, false, 0, true);

  auto* targetSolid = new G4Box("Target", 5.0 * cm, 5.0 * cm, 5.0 * cm);
  auto* targetLogical = new G4LogicalVolume(targetSolid, water, "Target");
  static const G4VisAttributes targetVisAttributes(G4Colour(0.1, 0.3, 0.9));
  targetLogical->SetVisAttributes(&targetVisAttributes);
  new G4PVPlacement(nullptr, G4ThreeVector(), targetLogical, "Target",
                    worldLogical, false, 0, true);

  return world;
}

}  // namespace comptonpet

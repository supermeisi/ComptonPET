#pragma once

#include "G4VUserDetectorConstruction.hh"

namespace comptonpet {

class DetectorConstruction final : public G4VUserDetectorConstruction {
 public:
  G4VPhysicalVolume* Construct() override;
};

}  // namespace comptonpet

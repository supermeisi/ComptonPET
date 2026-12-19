#pragma once

#include "G4VUserDetectorConstruction.hh"

#include <string>

namespace comptonpet {

class DetectorConstruction final : public G4VUserDetectorConstruction {
 public:
  explicit DetectorConstruction(std::string geometryPath = "");
  G4VPhysicalVolume* Construct() override;

 private:
  std::string geometryPath_;
};

}  // namespace comptonpet

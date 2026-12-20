#pragma once

#include "G4VUserActionInitialization.hh"

#include <string>

namespace comptonpet {

class ActionInitialization final : public G4VUserActionInitialization {
 public:
  explicit ActionInitialization(std::string inputPath = "");
  void Build() const override;

 private:
  std::string inputPath_;
};

}  // namespace comptonpet

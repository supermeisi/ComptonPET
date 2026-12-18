#pragma once

#include "G4VUserActionInitialization.hh"

namespace comptonpet {

class ActionInitialization final : public G4VUserActionInitialization {
 public:
  void Build() const override;
};

}  // namespace comptonpet

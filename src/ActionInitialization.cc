#include "ActionInitialization.hh"

#include "PrimaryGeneratorAction.hh"

namespace comptonpet {

void ActionInitialization::Build() const {
  SetUserAction(new PrimaryGeneratorAction);
}

}  // namespace comptonpet

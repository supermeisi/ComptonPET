#include "ActionInitialization.hh"

#include "PrimaryGeneratorAction.hh"

#include <utility>

namespace comptonpet {

ActionInitialization::ActionInitialization(std::string inputPath)
    : inputPath_(std::move(inputPath)) {}

void ActionInitialization::Build() const {
  SetUserAction(new PrimaryGeneratorAction(inputPath_));
}

}  // namespace comptonpet

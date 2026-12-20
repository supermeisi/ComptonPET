#pragma once

#include "G4VUserPrimaryGeneratorAction.hh"

#include <memory>
#include <string>

class G4ParticleGun;
class G4RootAnalysisReader;

namespace comptonpet {

class PrimaryGeneratorAction final : public G4VUserPrimaryGeneratorAction {
 public:
  explicit PrimaryGeneratorAction(const std::string& inputPath = "");
  ~PrimaryGeneratorAction() override;

  void GeneratePrimaries(G4Event* event) override;

 private:
  std::unique_ptr<G4ParticleGun> particleGun_;
  G4RootAnalysisReader* reader_ = nullptr;
  int ntupleId_ = -1;
  double energy_ = 0.0;
  double x_ = 0.0;
  double y_ = 0.0;
  double z_ = 0.0;
  double dx_ = 0.0;
  double dy_ = 0.0;
  double dz_ = 0.0;
};

}  // namespace comptonpet

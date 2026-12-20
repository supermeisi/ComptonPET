#include "PrimaryGeneratorAction.hh"

#include "G4Gamma.hh"
#include "G4ParticleGun.hh"
#include "G4RootAnalysisReader.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace comptonpet {

PrimaryGeneratorAction::PrimaryGeneratorAction(const std::string& inputPath)
    : particleGun_(std::make_unique<G4ParticleGun>(1)) {
  particleGun_->SetParticleDefinition(G4Gamma::GammaDefinition());
  particleGun_->SetParticleEnergy(1.0 * MeV);
  particleGun_->SetParticlePosition(G4ThreeVector(0.0, 0.0, -20.0 * cm));
  particleGun_->SetParticleMomentumDirection(G4ThreeVector(0.0, 0.0, 1.0));

  if (!inputPath.empty()) {
    reader_ = G4RootAnalysisReader::Instance();
    ntupleId_ = reader_->GetNtuple("primaries", inputPath);
    if (ntupleId_ < 0 ||
        !reader_->SetNtupleDColumn(ntupleId_, "energy_MeV", energy_) ||
        !reader_->SetNtupleDColumn(ntupleId_, "x_mm", x_) ||
        !reader_->SetNtupleDColumn(ntupleId_, "y_mm", y_) ||
        !reader_->SetNtupleDColumn(ntupleId_, "z_mm", z_) ||
        !reader_->SetNtupleDColumn(ntupleId_, "dx", dx_) ||
        !reader_->SetNtupleDColumn(ntupleId_, "dy", dy_) ||
        !reader_->SetNtupleDColumn(ntupleId_, "dz", dz_)) {
      throw std::runtime_error("cannot read primaries tree and its double columns from " +
                               inputPath);
    }
  }
}

PrimaryGeneratorAction::~PrimaryGeneratorAction() = default;

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* event) {
  if (reader_) {
    // Geant4's column binding can leave missing or incompatible columns untouched.
    energy_ = x_ = y_ = z_ = dx_ = dy_ = dz_ =
        std::numeric_limits<double>::quiet_NaN();
    if (!reader_->GetNtupleRow(ntupleId_)) {
      throw std::runtime_error("ROOT input has no more primary events");
    }
    const G4ThreeVector direction(dx_, dy_, dz_);
    const double magnitude = std::hypot(dx_, dy_, dz_);
    if (!std::isfinite(energy_) || energy_ <= 0.0 || !std::isfinite(x_) ||
        !std::isfinite(y_) || !std::isfinite(z_) ||
        !std::isfinite(magnitude) || magnitude == 0.0) {
      throw std::runtime_error("invalid primary event in ROOT input");
    }
    particleGun_->SetParticleDefinition(G4Gamma::GammaDefinition());
    particleGun_->SetParticleEnergy(energy_ * MeV);
    particleGun_->SetParticlePosition(G4ThreeVector(x_ * mm, y_ * mm, z_ * mm));
    particleGun_->SetParticleMomentumDirection(direction / magnitude);
  }
  particleGun_->GeneratePrimaryVertex(event);
}

}  // namespace comptonpet

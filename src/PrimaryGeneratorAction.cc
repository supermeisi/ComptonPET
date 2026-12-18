#include "PrimaryGeneratorAction.hh"

#include "G4Gamma.hh"
#include "G4ParticleGun.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"

namespace comptonpet {

PrimaryGeneratorAction::PrimaryGeneratorAction()
    : particleGun_(std::make_unique<G4ParticleGun>(1)) {
  particleGun_->SetParticleDefinition(G4Gamma::GammaDefinition());
  particleGun_->SetParticleEnergy(1.0 * MeV);
  particleGun_->SetParticlePosition(G4ThreeVector(0.0, 0.0, -20.0 * cm));
  particleGun_->SetParticleMomentumDirection(G4ThreeVector(0.0, 0.0, 1.0));
}

PrimaryGeneratorAction::~PrimaryGeneratorAction() = default;

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* event) {
  particleGun_->GeneratePrimaryVertex(event);
}

}  // namespace comptonpet

#include "DetectorConstruction.hh"

#include "G4Box.hh"
#include "G4Colour.hh"
#include "G4LogicalVolume.hh"
#include "G4NistManager.hh"
#include "G4PVPlacement.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "G4VisAttributes.hh"

#include <nlohmann/json.hpp>

#include <array>
#include <cmath>
#include <fstream>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>

namespace comptonpet {

namespace {

using json = nlohmann::json;

std::string ReadString(const json& object, const char* key) {
  const auto& value = object.at(key);
  if (!value.is_string() || value.get<std::string>().empty()) {
    throw std::runtime_error(std::string(key) + " must be a non-empty string");
  }
  return value.get<std::string>();
}

std::array<double, 3> ReadVector(const json& object, const char* key,
                                 bool positive) {
  const auto& value = object.at(key);
  if (!value.is_array() || value.size() != 3) {
    throw std::runtime_error(std::string(key) + " must be an array of three numbers");
  }
  std::array<double, 3> result;
  for (std::size_t i = 0; i < result.size(); ++i) {
    if (!value[i].is_number()) {
      throw std::runtime_error(std::string(key) + " must contain only numbers");
    }
    result[i] = value[i].get<double>();
    if (!std::isfinite(result[i]) || (positive && result[i] <= 0)) {
      throw std::runtime_error(std::string(key) +
                               (positive ? " must contain finite positive numbers"
                                         : " must contain finite numbers"));
    }
  }
  return result;
}

G4Material* ReadMaterial(G4NistManager* materials, const json& object) {
  const auto name = ReadString(object, "material");
  auto* material = materials->FindOrBuildMaterial(name);
  if (!material) {
    throw std::runtime_error("unknown NIST material: " + name);
  }
  return material;
}

G4VPhysicalVolume* ConstructFromJson(const std::string& path) {
  std::ifstream input(path);
  if (!input) {
    throw std::runtime_error("cannot open geometry file: " + path);
  }
  json geometry = json::parse(input);
  const auto& worldConfig = geometry.at("world");
  const auto worldSize = ReadVector(worldConfig, "size", true);
  const auto& volumes = geometry.at("volumes");
  if (!volumes.is_array()) {
    throw std::runtime_error("volumes must be an array");
  }

  auto* materials = G4NistManager::Instance();
  auto* worldMaterial = ReadMaterial(materials, worldConfig);
  auto* worldSolid = new G4Box("World", worldSize[0] * mm / 2,
                               worldSize[1] * mm / 2, worldSize[2] * mm / 2);
  auto* worldLogical = new G4LogicalVolume(worldSolid, worldMaterial, "World");
  worldLogical->SetVisAttributes(G4VisAttributes::GetInvisible());
  auto* world = new G4PVPlacement(nullptr, G4ThreeVector(), worldLogical,
                                  "World", nullptr, false, 0, true);

  std::set<std::string> names{"World"};
  for (const auto& volume : volumes) {
    const auto name = ReadString(volume, "name");
    if (!names.insert(name).second) {
      throw std::runtime_error("duplicate or reserved volume name: " + name);
    }
    const auto size = ReadVector(volume, "size", true);
    const auto position = ReadVector(volume, "position", false);
    auto* material = ReadMaterial(materials, volume);
    auto* solid = new G4Box(name, size[0] * mm / 2, size[1] * mm / 2,
                            size[2] * mm / 2);
    auto* logical = new G4LogicalVolume(solid, material, name);
    new G4PVPlacement(nullptr,
                      G4ThreeVector(position[0] * mm, position[1] * mm,
                                    position[2] * mm),
                      logical, name, worldLogical, false, 0, true);
  }
  return world;
}

}  // namespace

DetectorConstruction::DetectorConstruction(std::string geometryPath)
    : geometryPath_(std::move(geometryPath)) {}

G4VPhysicalVolume* DetectorConstruction::Construct() {
  if (!geometryPath_.empty()) {
    return ConstructFromJson(geometryPath_);
  }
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

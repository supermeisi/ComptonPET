cmake_minimum_required(VERSION 3.16)
project(ComptonPET LANGUAGES CXX)

find_package(Geant4 REQUIRED ui_all vis_all)
find_package(nlohmann_json 3.2 REQUIRED)
include(${Geant4_USE_FILE})

add_executable(comptonpet
  main.cc
  src/ActionInitialization.cc
  src/DetectorConstruction.cc
  src/PrimaryGeneratorAction.cc
)
target_include_directories(comptonpet PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(comptonpet PRIVATE ${Geant4_LIBRARIES} nlohmann_json::nlohmann_json)
target_compile_features(comptonpet PRIVATE cxx_std_17)

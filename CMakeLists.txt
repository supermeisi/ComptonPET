cmake_minimum_required(VERSION 3.16)
project(ComptonPET LANGUAGES CXX)

find_package(Geant4 REQUIRED ui_all vis_all)
include(${Geant4_USE_FILE})

add_executable(comptonpet
  main.cc
  src/ActionInitialization.cc
  src/DetectorConstruction.cc
  src/PrimaryGeneratorAction.cc
)
target_include_directories(comptonpet PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(comptonpet PRIVATE ${Geant4_LIBRARIES})
target_compile_features(comptonpet PRIVATE cxx_std_17)

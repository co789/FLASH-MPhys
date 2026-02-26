//
// crossSections_simple.cc
// Simple Geant4 program to show materials and processes
//

#include "NucTechDetectorConstruction.hh"
#include "G4Material.hh"
#include "G4RunManager.hh"
#include "G4VModularPhysicsList.hh"
#include "G4EmLivermorePhysics.hh"
#include "G4SystemOfUnits.hh"
#include "G4ParticleDefinition.hh"
#include "G4Gamma.hh"
#include "G4ProcessManager.hh"
#include <iostream>

int main() {
  std::cout << "=== Geant4 Cross-Section Calculator ===" << std::endl;
  std::cout << "Showing materials and processes for 50 MeV photons" << std::endl;
  
  // Initialize Geant4
  G4RunManager* runManager = new G4RunManager;
  
  // Set up detector construction (this creates our materials)
  NucTechDetectorConstruction* detector = new NucTechDetectorConstruction;
  runManager->SetUserInitialization(detector);
  
  // Set up physics list
  G4VModularPhysicsList* physics = new G4VModularPhysicsList;
  physics->RegisterPhysics(new G4EmLivermorePhysics);
  runManager->SetUserInitialization(physics);
  
  // Initialize
  runManager->Initialize();
  
  // Get photon definition
  G4ParticleDefinition* gamma = G4Gamma::Gamma();
  G4ProcessManager* processManager = gamma->GetProcessManager();
  
  // Energy of interest
  G4double energy = 50.0 * MeV;
  
  std::cout << "\nPhoton energy: " << energy/MeV << " MeV" << std::endl;
  std::cout << "\nMaterial properties:" << std::endl;
  
  // Get material table
  const G4MaterialTable* materialTable = G4Material::GetMaterialTable();
  
  for (size_t i = 0; i < materialTable->size(); ++i) {
    G4Material* material = (*materialTable)[i];
    std::cout << "\nMaterial: " << material->GetName() 
              << " (density = " << material->GetDensity()/(g/cm3) << " g/cm³)" << std::endl;
    
    // Print material composition
    std::cout << "  Elements:" << std::endl;
    for (size_t j = 0; j < material->GetNumberOfElements(); ++j) {
      const G4Element* element = material->GetElement(j);
      G4double fraction = material->GetFractionVector()[j];
      std::cout << "    " << element->GetName() 
                << " (Z=" << element->GetZ() << "): " 
                << fraction*100 << "%" << std::endl;
    }
  }
  
  // List available electromagnetic processes
  std::cout << "\nAvailable electromagnetic processes for photons:" << std::endl;
  G4ProcessVector* processList = processManager->GetProcessList();
  for (G4int i = 0; i < processList->size(); ++i) {
    G4VProcess* process = (*processList)[i];
    std::cout << "  " << process->GetProcessName() << std::endl;
  }
  
  std::cout << "\nNote: This shows the Geant4 materials and processes." << std::endl;
  std::cout << "For actual cross-section values, use the Python script or" << std::endl;
  std::cout << "run the full simulation and analyze interaction statistics." << std::endl;
  
  delete runManager;
  
  return 0;
}
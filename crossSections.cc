//
// crossSections.cc
// Calculate interaction probabilities for 50 MeV photons
//

#include "NucTechDetectorConstruction.hh"
#include "G4Material.hh"
#include "G4RunManager.hh"
#include "G4PhysListFactory.hh"
#include "G4VUserPhysicsList.hh"
#include "G4VModularPhysicsList.hh"
#include "G4EmLivermorePhysics.hh"
#include "G4SystemOfUnits.hh"
#include "G4ParticleDefinition.hh"
#include "G4Gamma.hh"
#include "G4VProcess.hh"
#include "G4ProcessManager.hh"
#include "G4VEmProcess.hh"
#include "G4ProductionCutsTable.hh"
#include <iostream>

int main() {
  // Initialize Geant4
  G4RunManager* runManager = new G4RunManager;
  
  // Set up physics list
  G4VModularPhysicsList* physics = new G4VModularPhysicsList;
  physics->RegisterPhysics(new G4EmLivermorePhysics);
  runManager->SetUserInitialization(physics);
  
  // Initialize detector (creates materials)
  runManager->SetUserInitialization(new NucTechDetectorConstruction);
  runManager->Initialize();
  
  // Get photon definition
  G4ParticleDefinition* gamma = G4Gamma::Gamma();
  G4ProcessManager* pManager = gamma->GetProcessManager();
  
  // Energy of interest
  G4double energy = 50.0 * MeV;
  
  G4cout << "\n=== Cross-Sections for 50 MeV Photons ===" << G4endl;
  G4cout << "Energy: " << energy/MeV << " MeV\n" << G4endl;
  
  // Get materials
  const G4MaterialTable* materialTable = G4Material::GetMaterialTable();
  
  for (auto material : *materialTable) {
    G4String matName = material->GetName();
    G4double density = material->GetDensity();
    
    G4cout << "Material: " << matName << G4endl;
    G4cout << "Density: " << density/(g/cm3) << " g/cm3" << G4endl;
    
    // Get process list
    G4ProcessVector* processList = pManager->GetProcessList();
    G4double totalCrossSection = 0.0;
    
    G4cout << "Process cross-sections:" << G4endl;
    
    for (size_t i = 0; i < processList->size(); ++i) {
      G4VProcess* process = (*processList)[i];
      G4VEmProcess* emProcess = dynamic_cast<G4VEmProcess*>(process);
      
      if (emProcess) {
        // Get the material cuts couple for this material
        G4ProductionCutsTable* cutsTable = G4ProductionCutsTable::GetProductionCutsTable();
        const G4MaterialCutsCouple* couple = cutsTable->GetMaterialCutsCouple(material, cutsTable->GetDefaultProductionCuts());
        
        G4double crossSection = emProcess->GetCrossSection(energy, couple);
        totalCrossSection += crossSection;
        
        G4cout << "  " << process->GetProcessName() 
               << ": " << crossSection/cm << " cm^-1" << G4endl;
      }
    }
    
    G4cout << "Total cross-section: " << totalCrossSection/cm << " cm^-1" << G4endl;
    G4cout << "Mean free path: " << (1.0/totalCrossSection)/cm << " cm" << G4endl;
    G4cout << "Interaction probability (per cm): " << (1.0 - exp(-totalCrossSection*cm)) * 100 << "%" << G4endl;
    G4cout << G4endl;
  }
  
  delete runManager;
  return 0;
}
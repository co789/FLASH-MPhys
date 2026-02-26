// Backup of original NucTechProcessSteppingAction.cc before 2D histogram changes
// Date: 2026-02-13

#include "NucTechProcessSteppingAction.hh"
#include "G4AnalysisManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4VProcess.hh"
#include "G4Run.hh"
#include "G4RunManager.hh"
#include "G4Track.hh"
#include "G4Step.hh"
#include "G4StepPoint.hh"
#include "G4ParticleDefinition.hh"
#include "G4Gamma.hh"
#include <iostream>
#include <iomanip>

NucTechProcessSteppingAction::NucTechProcessSteppingAction()
  : fV_hitEdep(), fV_hitPos(), fV_hitTime(),
    fTotalEvents(0), fEventsWithInteractions(0),
    fPrimaryPhotonsProcessed(0), fPrimaryPhotonsInteracted(0)
{}

void NucTechProcessSteppingAction::BeginOfEventAction() {
  fV_hitEdep.clear();
  fV_hitPos.clear();
  fV_hitTime.clear();
  fTotalEvents++;
}

void NucTechProcessSteppingAction::EndOfEventAction() {
  // Check if any hits happened during the event
  if (!fV_hitEdep.empty()) {
    fEventsWithInteractions++;
  }
  
  // Check at least one phantom hit happened during the event
  if (fV_hitEdep.empty())
    return;

  G4AnalysisManager *mgr = G4AnalysisManager::Instance();

  // Store the energy deposited inside the phantom during the event
  const G4double Edep_event =
      std::accumulate(fV_hitEdep.begin(), fV_hitEdep.end(), 0.);

  mgr->FillNtupleDColumn(1, 0, Edep_event / MeV);
  mgr->AddNtupleRow(1);

  // Then record the individual hit energy and coordinates of this event
  for (std::size_t i = 0; i < fV_hitEdep.size(); i++) {
    auto energy = fV_hitEdep[i] / MeV;
    auto position = fV_hitPos[i];
    auto time = fV_hitTime[i];

    mgr->FillNtupleDColumn(2, 0, energy);
    mgr->FillNtupleDColumn(2, 1, position.x() / cm);
    mgr->FillNtupleDColumn(2, 2, position.y() / cm);
    mgr->FillNtupleDColumn(2, 3, position.z() / cm);
    mgr->FillNtupleDColumn(2, 4, time);
    mgr->AddNtupleRow(2);
  }
}

void NucTechProcessSteppingAction::UserSteppingAction(const G4Step *step) {
  G4StepPoint *preStepPoint = step->GetPreStepPoint();
  G4StepPoint *postStepPoint = step->GetPostStepPoint();
  G4Track *track = step->GetTrack();
  
  // Track primary photon interactions
  if (track->GetParentID() == 0 && track->GetDefinition() == G4Gamma::Gamma()) {
    if (track->GetCurrentStepNumber() == 1) {
      fPrimaryPhotonsProcessed++;
    }
    
    // Check if this step involves an electromagnetic interaction
    const G4VProcess* process = postStepPoint->GetProcessDefinedStep();
    if (process && process->GetProcessName() != "Transportation") {
      fPrimaryPhotonsInteracted++;
    }
  }

  // To only record the interactions inside the phantom
  if (postStepPoint->GetPhysicalVolume() == nullptr)
    return;
  if (postStepPoint->GetPhysicalVolume()->GetName() != "Detector1" &&
      postStepPoint->GetPhysicalVolume()->GetName() != "GoldWaterSphere")
    return;

  // Track electromagnetic processes for all particles in detector
  const G4VProcess* process = postStepPoint->GetProcessDefinedStep();
  if (process && process->GetProcessName() != "Transportation") {
    std::string processName = process->GetProcessName();
    std::string volumeName = postStepPoint->GetPhysicalVolume()->GetName();
    
    // Count total interactions
    fProcessCounts[processName]++;
    
    // Count interactions by volume/material
    if (volumeName == "Detector1") {
      // Determine if we're in water or water-gold mixture part of detector
      G4ThreeVector pos = postStepPoint->GetPosition();
      G4double radius = std::sqrt(pos.x()*pos.x() + pos.y()*pos.y() + pos.z()*pos.z());
      
      if (radius <= 5.0*cm) {
        fProcessCountsMixture[processName]++;
      } else {
        fProcessCountsWater[processName]++;
      }
    } else if (volumeName == "GoldWaterSphere") {
      fProcessCountsMixture[processName]++;
    }
    
    // Track energy deposited by process
    G4double edep = step->GetTotalEnergyDeposit();
    fProcessEnergyDep[processName] += edep;
  }

  // Store the energy deposited in the phantom (original functionality)
  const G4double Edep = step->GetTotalEnergyDeposit();
  if (Edep <= 0.) {
    return;
  }

  fV_hitEdep.push_back(Edep);
  const G4ThreeVector hitPos = postStepPoint->GetPosition();
  fV_hitPos.push_back(hitPos);
  const G4double hitTime = postStepPoint->GetGlobalTime();
  fV_hitTime.push_back(hitTime / ns);
}

void NucTechProcessSteppingAction::EndOfRunAction() {
  std::cout << "\n" << std::string(80, '=') << std::endl;
  std::cout << "ELECTROMAGNETIC PROCESS STATISTICS" << std::endl;
  std::cout << std::string(80, '=') << std::endl;
  
  std::cout << "Run Summary:" << std::endl;
  std::cout << "  Total events: " << fTotalEvents << std::endl;
  std::cout << "  Events with detector interactions: " << fEventsWithInteractions 
            << " (" << std::fixed << std::setprecision(1) 
            << (100.0 * fEventsWithInteractions / fTotalEvents) << "%)" << std::endl;
  std::cout << "  Primary photons processed: " << fPrimaryPhotonsProcessed << std::endl;
  std::cout << "  Primary photons that interacted: " << fPrimaryPhotonsInteracted 
            << " (" << std::fixed << std::setprecision(1) 
            << (100.0 * fPrimaryPhotonsInteracted / fPrimaryPhotonsProcessed) << "%)" << std::endl;
  // ...existing code...
}

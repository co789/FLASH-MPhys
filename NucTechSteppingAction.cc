#include "NucTechSteppingAction.hh"

#include "G4AnalysisManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4VProcess.hh"

#include "G4Run.hh"
#include "G4RunManager.hh"

NucTechSteppingAction::NucTechSteppingAction()
  : fV_hitEdep(), fV_hitPos(), fV_hitTime()
{}

void NucTechSteppingAction::BeginOfEventAction() {
  fV_hitEdep.clear();
  fV_hitPos.clear();
  fV_hitTime.clear(); //makes sure vectors are cleared before new data is added
}

void NucTechSteppingAction::EndOfEventAction() {
  // Check at least one phantom hit happened during the event
  if (fV_hitEdep.empty())
    return; //if no hits were recorded, skip the rest of the function

  G4AnalysisManager *mgr = G4AnalysisManager::Instance(); //get the analysis manager that will write the ntuple data

  // Store the energy deposited inside the phantom during the event
  const G4double Edep_event =
      std::accumulate(fV_hitEdep.begin(), fV_hitEdep.end(), 0.); //gets event total Edep by summing per-hit energy deposits

  mgr->FillNtupleDColumn(1, 0, Edep_event / MeV);
  mgr->AddNtupleRow(1); //fills the ntuple with ID 1 (event total Edep)

  // Record the individual hit energy and coordinates of this event (only for hits in voxels)
  for (std::size_t i = 0; i < fV_hitEdep.size(); i++) {
    auto energy = fV_hitEdep[i] / MeV; //converts energy to MeV
    auto position = fV_hitPos[i];
    auto time = fV_hitTime[i]; //gets the time of the hit in ns
    double x = position.x() / cm;
    double y = position.y() / cm;
    double z = position.z() / cm;

    // Helper lambda for range check
    auto inRange = [](double val, double center) {
      return (val >= center - 0.5) && (val < center + 0.5);
    };

    int voxelIdx = -1;
    // y=-2,-1,0,1,2 for x=0 and z=29
    if (inRange(x, 0) && inRange(z, 29)) {
      if (inRange(y, -2)) voxelIdx = 0;
      else if (inRange(y, -1)) voxelIdx = 1;
      else if (inRange(y, 0)) voxelIdx = 2;
      else if (inRange(y, 1)) voxelIdx = 3;
      else if (inRange(y, 2)) voxelIdx = 4;
    }
    // y=-2,-1,0,1,2 for x=0 and z=15
    else if (inRange(x, 0) && inRange(z, 15)) {
      if (inRange(y, -2)) voxelIdx = 5;
      else if (inRange(y, -1)) voxelIdx = 6;
      else if (inRange(y, 0)) voxelIdx = 7;
      else if (inRange(y, 1)) voxelIdx = 8;
      else if (inRange(y, 2)) voxelIdx = 9;
    }
    // y=0, x=0 and z=3,9,15,21,29
    else if (inRange(x, 0) && inRange(y, 0)) {
      if (inRange(z, 3)) voxelIdx = 10;
      else if (inRange(z, 9)) voxelIdx = 11;
      else if (inRange(z, 15)) voxelIdx = 12;
      else if (inRange(z, 21)) voxelIdx = 13;
      else if (inRange(z, 29)) voxelIdx = 14;
    }

    if (voxelIdx >= 0) {
      mgr->FillNtupleDColumn(2, 0, energy);
      mgr->FillNtupleDColumn(2, 1, position.x() / cm);
      mgr->FillNtupleDColumn(2, 2, position.y() / cm);
      mgr->FillNtupleDColumn(2, 3, position.z() / cm);
      mgr->FillNtupleDColumn(2, 4, time);
      mgr->AddNtupleRow(2); //fills ntuple
    }
  }

  // Fill histograms for each voxel
  for (std::size_t i = 0; i < fV_hitEdep.size(); i++) {
    auto energy = fV_hitEdep[i] / MeV;
    auto position = fV_hitPos[i];
    auto time = fV_hitTime[i];
    double x = position.x() / cm;
    double y = position.y() / cm;
    double z = position.z() / cm;

    // Helper lambda for range check
    auto inRange = [](double val, double center) {
      return (val >= center - 0.5) && (val < center + 0.5);
    };

    int voxelIdx = -1;
    // y=-2,-1,0,1,2 for x=0 and z=29
    if (inRange(x, 0) && inRange(z, 29)) {
      if (inRange(y, -2)) voxelIdx = 0;
      else if (inRange(y, -1)) voxelIdx = 1;
      else if (inRange(y, 0)) voxelIdx = 2;
      else if (inRange(y, 1)) voxelIdx = 3;
      else if (inRange(y, 2)) voxelIdx = 4;
    }
    // y=-2,-1,0,1,2 for x=0 and z=15
    else if (inRange(x, 0) && inRange(z, 15)) {
      if (inRange(y, -2)) voxelIdx = 5;
      else if (inRange(y, -1)) voxelIdx = 6;
      else if (inRange(y, 0)) voxelIdx = 7;
      else if (inRange(y, 1)) voxelIdx = 8;
      else if (inRange(y, 2)) voxelIdx = 9;
    }
    // y=0, x=0 and z=3,9,15,21,29
    else if (inRange(x, 0) && inRange(y, 0)) {
      if (inRange(z, 3)) voxelIdx = 10;
      else if (inRange(z, 9)) voxelIdx = 11;
      else if (inRange(z, 15)) voxelIdx = 12;
      else if (inRange(z, 21)) voxelIdx = 13;
      else if (inRange(z, 29)) voxelIdx = 14;
    }

    if (voxelIdx >= 0) {
      mgr->FillH2(voxelIdx + 1, time, energy); // histogram IDs start at 1
    }
  }
}

void NucTechSteppingAction::UserSteppingAction(const G4Step *step) {
  G4StepPoint *postStepPoint = step->GetPostStepPoint();

  // To only record the interactions inside the phantom
  if (postStepPoint->GetPhysicalVolume() == nullptr) //skips step if outside any volume
    return;
  if (postStepPoint->GetPhysicalVolume()->GetName() != "Detector1" &&
      postStepPoint->GetPhysicalVolume()->GetName() != "GoldWaterSphere") //restricts hits to detectors
    return;

  // Store the energy deposited in the phantom
  const G4double Edep = step->GetTotalEnergyDeposit();

  if (Edep <= 0.) {
    return;
  }

  fV_hitEdep.push_back(Edep);

  // Store the hit position
  const G4ThreeVector hitPos = postStepPoint->GetPosition();
  fV_hitPos.push_back(hitPos);
  // Store the global time of the hit (in ns)
  const G4double hitTime = postStepPoint->GetGlobalTime();
  fV_hitTime.push_back(hitTime / ns);
}
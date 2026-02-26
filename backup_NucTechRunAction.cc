// Backup of original NucTechRunAction.cc before 2D histogram changes
// Date: 2026-02-13

#include "NucTechRunAction.hh"

#include "G4AnalysisManager.hh" //this creates and fills histograms and ntuples
#include "G4Run.hh"

NucTechRunAction::NucTechRunAction(const G4String& outFileName) 
: fOutputFileName(outFileName)
{}

NucTechRunAction::~NucTechRunAction() = default;

void NucTechRunAction::BeginOfRunAction(const G4Run* /*run*/)
{
  G4AnalysisManager* mgr = G4AnalysisManager::Instance(); //tells manager to create histograms and ntuples
  
  mgr->SetVerboseLevel(0); 
  mgr->SetNtupleMerging(true); //merges ntuples when running in parallel

  const G4bool fileOpen = mgr->OpenFile(fOutputFileName); //opens the output file where histograms are stored

  if (fileOpen)
  {
    if (IsMaster())
    {
      G4cout << "Opening: " << mgr->GetFileName() << G4endl;
    }
  }
  
  else
  {
    std::string errorMessage = "Could not open the output file: " + mgr->GetFileName();
    G4Exception(
        "NucTechRunAction::BeginOfRunAction",
        "FileOpenError",
        FatalException,
        errorMessage.c_str());
  }

  mgr->SetFirstNtupleId(1); //1 is the ntuple ID
  mgr->CreateNtuple("EnergySpectrum", "NucTech"); //creates the ntuple with the name "EnergySpectrum" and title "NucTech"
  mgr->CreateNtupleDColumn("EventEdep"); //creates a column in the ntuple with the name "EventEdep"
  mgr->FinishNtuple(); //after this the next ntuple has ID 2
  
  mgr->CreateNtuple("IndividualHits", "Per-hit energy and position/time data"); //creates the ntuple with the name "IndividualHits" and title "Per-hit energy and position/time data"
  mgr->CreateNtupleDColumn("HitEdep"); //column index of 0  (MeV)
  mgr->CreateNtupleDColumn("HitX"); //column index of 1 (cm)
  mgr->CreateNtupleDColumn("HitY"); //column index of 2 (cm)
  mgr->CreateNtupleDColumn("HitZ"); //column index of 3 (cm)
  // Add per-hit time (in ns) for each individual hit with index of 4
  mgr->CreateNtupleDColumn("HitTime"); //(ns)
  mgr->FinishNtuple();

  if (IsMaster())
  {
    fTimer.Start();
  } 
}

void NucTechRunAction::EndOfRunAction(const G4Run* /*run*/)
{
  if (IsMaster())
  {
    fTimer.Stop();
    G4cout << "\nReal simulation time = "
           << fTimer.GetRealElapsed() << "s \n" << G4endl;
  }

  G4AnalysisManager* mgr = G4AnalysisManager::Instance();
  mgr->Write();
  mgr->CloseFile();
  mgr->Clear();
}

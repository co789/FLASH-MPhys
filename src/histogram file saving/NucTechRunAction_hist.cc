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
  // mgr->FinishNtuple(); // Commented out: not needed for histogram-only output
  
  // Create separate 2D histograms for each voxel (time vs energy)
  const char* voxelNames[15] = {
    "Y_-2_Z29", "Y_-1_Z29", "Y_0_Z29", "Y_1_Z29", "Y_2_Z29",
    "Y_-2_Z15", "Y_-1_Z15", "Y_0_Z15", "Y_1_Z15", "Y_2_Z15",
    "Y_0_Z3", "Y_0_Z9", "Y_0_Z15", "Y_0_Z21", "Y_0_Z29"
  };
  for (int i = 0; i < 15; ++i) {
    char hname[64];
    char htitle[128];
    snprintf(hname, sizeof(hname), "hTimeVsEnergy_%s", voxelNames[i]);
    snprintf(htitle, sizeof(htitle), "Time vs. Energy for Voxel %s;Time (ns);Energy (MeV)", voxelNames[i]);
    mgr->CreateH2(hname, htitle, 2000, 0., 5., 2000, 0., 50.);
  }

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

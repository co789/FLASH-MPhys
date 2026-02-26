void printEnergyDepositions(const char* filename = "build/100MeV_photon_10000.root") {
  TFile *file = TFile::Open(filename);
  if (!file || file->IsZombie()) {
    std::cout << "Error opening file: " << filename << std::endl;
    return;
  }
  TTree *tree = (TTree*)file->Get("IndividualHits");
  if (!tree) {
    std::cout << "Error: Could not find IndividualHits tree" << std::endl;
    file->Close();
    return;
  }
  double energy;
  tree->SetBranchAddress("HitEdep", &energy);
  int count = 0;
  Long64_t start = 10000;
  std::cout << "20 HitEdep values starting from entry 10000:" << std::endl;
  for (Long64_t i = start; i < tree->GetEntries() && count < 20; i++) {
    tree->GetEntry(i);
    std::cout << "Entry " << i << ": Edep = " << energy << " MeV" << std::endl;
    count++;
  }
  file->Close();
}

// listHistograms.C
// ROOT macro to list all histograms in a file and print their entry counts

void listHistograms(const char* filename = "build/out.root") {
    TFile* file = TFile::Open(filename);
    if (!file || file->IsZombie()) {
        std::cout << "Error opening file: " << filename << std::endl;
        return;
    }
    std::cout << "Listing TH2 histograms for voxels 0 and 1 and their entries:" << std::endl;
    // Names must match those used in your simulation code
    const char* voxelNames[2] = {"Y_-2_Z29", "Y_-1_Z29"};
    for (int i = 0; i < 2; ++i) {
        TString hname = Form("hTimeVsEnergy_%s", voxelNames[i]);
        TH2* h2 = (TH2*)file->Get(hname);
        if (h2) {
            std::cout << h2->GetName() << " : entries = " << h2->GetEntries() << std::endl;
        } else {
            std::cout << hname << " : HISTOGRAM NOT FOUND" << std::endl;
        }
    }
    file->Close();
}

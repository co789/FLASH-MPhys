

// ROOT macro to print number of entries in time for each voxel ID
// Assumes histogram name is "hVoxelID_vs_Time" in the output ROOT file
#include <TFile.h>
#include <TH2.h>
#include <iostream>

void printVoxelEntriesByTime(const char* filename = "out.root") {
    TFile* f = TFile::Open(filename);
    if (!f || f->IsZombie()) {
        std::cout << "Cannot open file: " << filename << std::endl;
        return;
    }
    TH2* h = (TH2*)f->Get("hVoxelID_vs_Time");
    if (!h) {
        std::cout << "Histogram hVoxelID_vs_Time not found." << std::endl;
        f->Close();
        return;
    }
    std::cout << "Entries by VoxelID:" << std::endl;
    int nVoxels = h->GetYaxis()->GetNbins();
    int nTimeBins = h->GetXaxis()->GetNbins();
    for (int v = 1; v <= nVoxels; ++v) {
        double hist_entries = 0;
        for (int t = 1; t <= nTimeBins; ++t) {
            hist_entries += h->GetBinContent(t, v);
        }
        int voxelID = h->GetYaxis()->GetBinCenter(v);
        std::cout << "VoxelID " << voxelID << ": " << hist_entries << " entries" << std::endl;
    }
    f->Close();
}

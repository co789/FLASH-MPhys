// printVoxelEntries_TTree_vs_Hist.C
// ROOT macro to print the number of entries in each voxel from both histograms and TTree

#include <TFile.h>
#include <TTree.h>
#include <TH2D.h>
#include <iostream>
#include <vector>
#include <string>

struct VoxelInfo {
  std::string name;
  double xMin, xMax, yMin, yMax, zMin, zMax;
};

void printVoxelEntries_TTree_vs_Hist(const char* filename = "build/out.root") {
    TFile* file = TFile::Open(filename);
    if (!file || file->IsZombie()) {
        std::cout << "Error opening file: " << filename << std::endl;
        return;
    }

    // Define voxel names for mapping (order must match simulation VoxelID assignment, now 13 voxels)
    std::vector<std::string> voxelNames = {
        "Y_-2_Z29", "Y_-1_Z29", "Y_0_Z29", "Y_1_Z29", "Y_2_Z29",
        "Y_-2_Z15", "Y_-1_Z15", "Y_0_Z15", "Y_1_Z15", "Y_2_Z15",
        "Y_0_Z3", "Y_0_Z9", "Y_0_Z21"
    };

    // Prepare TTree voxel counts from IndividualHits (ntuple 2)
    TTree* hitsTree = (TTree*)file->Get("IndividualHits");
    if (!hitsTree) {
        std::cout << "Error: Could not find IndividualHits tree" << std::endl;
        file->Close();
        return;
    }
    int voxelID;
    hitsTree->SetBranchAddress("VoxelID", &voxelID);
    std::vector<int> voxelCounts(voxelNames.size(), 0);
    for (Long64_t i = 0; i < hitsTree->GetEntries(); i++) {
        hitsTree->GetEntry(i);
        if (voxelID >= 0 && voxelID < (int)voxelNames.size()) {
            voxelCounts[voxelID]++;
        }
    }

    // Print both histogram and TTree entries in the same order, explicitly showing voxelID <-> histogram name mapping
    std::cout << "voxelID | Histogram name             | Histogram entries | TTree entries" << std::endl;
    std::cout << "---------------------------------------------------------------------" << std::endl;
    for (size_t v = 0; v < voxelNames.size(); ++v) {
        TString hname = Form("hTimeVsEnergy_%s", voxelNames[v].c_str());
        TH2D* h2 = (TH2D*)file->Get(hname);
        Long64_t histEntries = h2 ? h2->GetEntries() : -1;
        std::cout << std::setw(7) << v << " | "
                  << std::setw(25) << voxelNames[v] << " | "
                  << std::setw(16) << (histEntries >= 0 ? std::to_string(histEntries) : "HIST NOT FOUND") << " | "
                  << voxelCounts[v] << std::endl;
    }
    file->Close();
}
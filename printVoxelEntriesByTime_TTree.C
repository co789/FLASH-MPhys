// ROOT macro to print number of entries in time for each voxel ID from the TTree
// Assumes TTree name is "IndividualHits" and voxel ID branch is "VoxelID"
#include <TFile.h>
#include <TTree.h>
#include <iostream>
#include <map>

void printVoxelEntriesByTime_TTree(const char* filename = "out.root") {
    TFile* f = TFile::Open(filename);
    if (!f || f->IsZombie()) {
        std::cout << "Cannot open file: " << filename << std::endl;
        return;
    }
    TTree* t = (TTree*)f->Get("IndividualHits");
    if (!t) {
        std::cout << "TTree IndividualHits not found." << std::endl;
        f->Close();
        return;
    }
    int voxelID;
    t->SetBranchAddress("VoxelID", &voxelID);
    std::map<int, Long64_t> voxelCounts;
    Long64_t nEntries = t->GetEntries();
    for (Long64_t i = 0; i < nEntries; ++i) {
        t->GetEntry(i);
        voxelCounts[voxelID]++;
    }
    std::cout << "Entries by VoxelID (TTree):" << std::endl;
    for (int v = 0; v < 13; ++v) {
        Long64_t count = voxelCounts.count(v) ? voxelCounts[v] : 0;
        std::cout << "VoxelID " << v << ": " << count << " entries" << std::endl;
    }
    f->Close();
}

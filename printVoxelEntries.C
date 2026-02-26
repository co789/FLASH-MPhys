// printVoxelEntries.C
// ROOT macro to print the number of entries in each voxel histogram

#include <TFile.h>
#include <TH2D.h>
#include <iostream>
#include <vector>

void printVoxelEntries(const char* filename = "build/out.root") {
    TFile* file = TFile::Open(filename);
    if (!file || file->IsZombie()) {
        std::cout << "Error opening file: " << filename << std::endl;
        return;
    }
    std::vector<std::string> voxelNames = {
        "Y_-2_Z29", "Y_-1_Z29", "Y_0_Z29", "Y_1_Z29", "Y_2_Z29",
        "Y_-2_Z15", "Y_-1_Z15", "Y_0_Z15", "Y_1_Z15", "Y_2_Z15",
        "Y_0_Z3", "Y_0_Z9", "Y_0_Z15", "Y_0_Z21", "Y_0_Z29"
    };
    for (const auto& name : voxelNames) {
        TString hname = Form("hTimeVsEnergy_%s", name.c_str());
        TH2D* h2 = (TH2D*)file->Get(hname);
        if (!h2) {
            std::cout << hname << ": NOT FOUND" << std::endl;
            continue;
        }
        std::cout << hname << ": " << h2->GetEntries() << " entries";
        // Find min and max time with nonzero entries
        int nTimeBins = h2->GetNbinsX();
        int nEnergyBins = h2->GetNbinsY();
        double minTime = std::numeric_limits<double>::max();
        double maxTime = std::numeric_limits<double>::lowest();
        for (int ix = 1; ix <= nTimeBins; ++ix) {
            double t = h2->GetXaxis()->GetBinCenter(ix);
            double sum = 0.0;
            for (int iy = 1; iy <= nEnergyBins; ++iy) {
                sum += h2->GetBinContent(ix, iy);
            }
            if (sum > 0) {
                if (t < minTime) minTime = t;
                if (t > maxTime) maxTime = t;
            }
        }
        if (minTime < std::numeric_limits<double>::max()) {
            std::cout << ", min time = " << minTime << " ns, max time = " << maxTime << " ns";
        }
        std::cout << std::endl;
    }
    file->Close();
}

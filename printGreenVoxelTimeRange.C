// printGreenVoxelTimeRange.C
// ROOT macro to print the minimum and maximum time in the green voxel (Y_0_Z29)

#include <TFile.h>
#include <TH2D.h>
#include <iostream>
#include <limits>

void printGreenVoxelTimeRange(const char* filename = "build/out.root") {
    TFile* file = TFile::Open(filename);
    if (!file || file->IsZombie()) {
        std::cout << "Error opening file: " << filename << std::endl;
        return;
    }
    TString hname = "hTimeVsEnergy_Y_0_Z29";
    TH2D* h2 = (TH2D*)file->Get(hname);
    if (!h2) {
        std::cout << hname << ": NOT FOUND" << std::endl;
        file->Close();
        return;
    }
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
    std::cout << "Green voxel (Y_0_Z29) time range: min = " << minTime << " ns, max = " << maxTime << " ns" << std::endl;
    file->Close();
}

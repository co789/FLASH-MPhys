// drawSingleVoxelHist.C
// ROOT macro to plot the 2D histogram (energy vs time) for a single voxel
// Usage: root -l -b -q 'drawSingleVoxelHist.C("build/out.root", "hTimeVsEnergy_Y_0_Z29", "SingleVoxelHist.png")'

void drawSingleVoxelHist(const char* filename = "build/out.root", const char* histname = "hTimeVsEnergy_Y_0_Z29", const char* outputName = "SingleVoxelHist.png") {
    TFile* file = TFile::Open(filename);
    if (!file || file->IsZombie()) {
        std::cout << "Error opening file: " << filename << std::endl;
        return;
    }
    TH2D* h2 = (TH2D*)file->Get(histname);
    if (!h2) {
        std::cout << "Histogram not found: " << histname << std::endl;
        file->Close();
        return;
    }
    // Project 2D histogram onto time axis, summing energy in each time bin
    int nTimeBins = h2->GetNbinsX();
    int nEnergyBins = h2->GetNbinsY();
    std::vector<double> timeCenters(nTimeBins);
    std::vector<double> cumEnergy(nTimeBins, 0.0);
    for (int ix = 1; ix <= nTimeBins; ++ix) {
        double t = h2->GetXaxis()->GetBinCenter(ix);
        timeCenters[ix-1] = t;
        double sumE = 0.0;
        for (int iy = 1; iy <= nEnergyBins; ++iy) {
            double e = h2->GetYaxis()->GetBinCenter(iy);
            double content = h2->GetBinContent(ix, iy);
            sumE += content * e;
        }
        cumEnergy[ix-1] = sumE;
    }
    // Compute cumulative sum
    for (int ix = 1; ix < nTimeBins; ++ix) {
        cumEnergy[ix] += cumEnergy[ix-1];
    }
    // Plot cumulative energy vs time
    TCanvas* canvas = new TCanvas("canvas", "Cumulative Energy vs Time", 1000, 800);
    TGraph* gr = new TGraph(nTimeBins);
    for (int i = 0; i < nTimeBins; ++i) {
        gr->SetPoint(i, timeCenters[i], cumEnergy[i]);
    }
    gr->SetTitle("Cumulative Energy vs Time;Time (ns);Cumulative Energy (MeV)");
    gr->SetLineWidth(2);
    gr->Draw("AL");
    gPad->SetLeftMargin(0.12);
    gPad->SetBottomMargin(0.12);
    canvas->SaveAs(outputName);
    std::cout << "Cumulative energy plot saved as: " << outputName << std::endl;
    file->Close();
}

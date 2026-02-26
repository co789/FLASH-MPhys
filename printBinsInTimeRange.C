// printBinsInTimeRange.C
// Usage: root -l -b -q 'printBinsInTimeRange.C("build/out.root", "hTimeVsEnergy_Y_0_Z29", 0.0, 0.1)'

void printBinsInTimeRange(const char* filename = "build/out.root", const char* histname = "hTimeVsEnergy_Y_0_Z29", double tmin = 0.0, double tmax = 1.5) {
    TFile* file = TFile::Open(filename);
    if (!file || file->IsZombie()) {
        std::cout << "Error opening file: " << filename << std::endl;
        return;
    }
    TH2D* h = (TH2D*)file->Get(histname);
    if (!h) {
        std::cout << "Histogram not found: " << histname << std::endl;
        file->Close();
        return;
    }
    int xbin_min = h->GetXaxis()->FindBin(tmin);
    int xbin_max = h->GetXaxis()->FindBin(tmax);
    int ybins = h->GetNbinsY();
    std::cout << "Nonzero bins for " << histname << " in time range [" << tmin << ", " << tmax << "] ns:" << std::endl;
    for (int ix = xbin_min; ix <= xbin_max; ++ix) {
        for (int iy = 1; iy <= ybins; ++iy) {
            double content = h->GetBinContent(ix, iy);
            if (content != 0) {
                double x = h->GetXaxis()->GetBinCenter(ix);
                double y = h->GetYaxis()->GetBinCenter(iy);
                std::cout << "x=" << x << " ns, y=" << y << " MeV, content=" << content << std::endl;
            }
        }
    }
    file->Close();
}

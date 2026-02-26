// drawVoxelOverlayFromHist_Z15.C
// ROOT macro to overlay time vs energy histograms for all voxels
// Reads histograms (TH2D) from a ROOT file and overlays their projections

#include <TFile.h>
#include <TH2D.h>
#include <TCanvas.h>
#include <TLegend.h>
#include <TStyle.h>
#include <TString.h>
#include <iostream>
#include <vector>

void drawVoxelOverlayFromHist_Z15(const char* filename = "build/out.root", const char* outputName = "VoxelOverlay_Hist.png") {
    gStyle->SetOptStat(0);
    gStyle->SetPadTopMargin(0.1);
    gStyle->SetPadRightMargin(0.15);
    gStyle->SetPadBottomMargin(0.12);
    gStyle->SetPadLeftMargin(0.12);

    TFile* file = TFile::Open(filename);
    if (!file || file->IsZombie()) {
        std::cout << "Error opening file: " << filename << std::endl;
        return;
    }

    // Only plot voxels at x=0, z=15, y=-2,-1,0,1,2
    // Assuming histogram naming convention: hTimeVsEnergy_Y_[y]_Z15
    std::vector<std::string> voxelNames = {
        "Y_-3_Z15", "Y_-2_Z15", "Y_-1_Z15", "Y_0_Z15", "Y_1_Z15", "Y_2_Z15", "Y_3_Z15"
    };
    std::vector<int> colors = {kRed+1, kBlue+1, kGreen+2, kMagenta+2, kOrange+2};

    std::vector<TH2D*> hists2D;
    std::vector<std::string> foundNames;

    // Get each 2D histogram (time vs energy) for the selected voxels
    for (size_t i = 0; i < voxelNames.size(); ++i) {
        TString hname = Form("hTimeVsEnergy_%s", voxelNames[i].c_str());
        TH2D* h2 = (TH2D*)file->Get(hname);
        if (!h2) {
            std::cout << "Warning: Histogram " << hname << " not found." << std::endl;
            continue;
        }
        hists2D.push_back(h2);
        foundNames.push_back(voxelNames[i]);
    }

    if (hists2D.empty()) {
        std::cout << "No histograms found in file." << std::endl;
        file->Close();
        return;
    }

    // Overlay normalized entries per time bin (matching TTree logic)
    int n = hists2D.size();
    TCanvas* canvas = new TCanvas("canvas", "Normalized Entries Overlay", 1200, 800);
    std::vector<TGraph*> entryGraphs(n);
    for (int i = 0; i < n; ++i) {
        int nTimeBins = hists2D[i]->GetNbinsX();
        int nEnergyBins = hists2D[i]->GetNbinsY();
        std::vector<double> timeCenters(nTimeBins);
        std::vector<double> entries(nTimeBins, 0.0);
        double totalEntries = 0.0;
        for (int ix = 1; ix <= nTimeBins; ++ix) {
            double t = hists2D[i]->GetXaxis()->GetBinCenter(ix);
            timeCenters[ix-1] = t;
            double sum = 0.0;
            for (int iy = 1; iy <= nEnergyBins; ++iy) {
                double content = hists2D[i]->GetBinContent(ix, iy);
                sum += content;
            }
            entries[ix-1] = sum;
            totalEntries += sum;
        }
        // Normalize so area (sum) is 1
        if (totalEntries > 0) {
            for (int ix = 0; ix < nTimeBins; ++ix) {
                entries[ix] /= totalEntries;
            }
        }
        TGraph* gr = new TGraph(nTimeBins);
        for (int j = 0; j < nTimeBins; ++j) {
            gr->SetPoint(j, timeCenters[j], entries[j]);
        }
        gr->SetLineColor(colors[i % colors.size()]);
        gr->SetLineWidth(2);
        gr->SetTitle(foundNames[i].c_str());
        entryGraphs[i] = gr;
    }
    // Draw all entry graphs overlayed
    bool firstDraw = true;
    for (int i = 0; i < n; ++i) {
        if (entryGraphs[i]->GetN() > 0) {
            if (firstDraw) {
                entryGraphs[i]->SetTitle("Normalized Energy Deposition vs Time;Time (ns);Normalized Entries");
                entryGraphs[i]->Draw("AL");
                // Set x-axis range to 3.5 - 5.2 ns
                entryGraphs[i]->GetXaxis()->SetLimits(3.5, 5.2);
                // Set y-axis range to 0 - 0.2
                entryGraphs[i]->GetYaxis()->SetRangeUser(0, 0.2);
                // Autoscale y-axis (do not set range)
                firstDraw = false;
            } else {
                entryGraphs[i]->Draw("L SAME");
            }
        }
    }
    // Add legend
    TLegend* legend = new TLegend(0.70, 0.35, 0.98, 0.55);
    legend->SetBorderSize(1);
    legend->SetFillStyle(1001);
    legend->SetFillColor(0);
    legend->SetTextSize(0.025);
    for (int i = 0; i < n; ++i) {
        legend->AddEntry(entryGraphs[i], foundNames[i].c_str(), "l");
    }
    legend->Draw();
    canvas->SaveAs(outputName);
    std::cout << "Overlay plot with normalized entries saved as: " << outputName << std::endl;
    file->Close();
}

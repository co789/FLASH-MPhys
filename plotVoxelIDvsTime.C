// ROOT macro to plot the hVoxelID_vs_Time histogram from out.root
#include <TFile.h>
#include <TH2.h>
#include <TCanvas.h>
#include <iostream>

void plotVoxelIDvsTime(const char* filename = "out.root") {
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
    TCanvas* c = new TCanvas("c_voxelid_time", "VoxelID vs Time", 900, 600);
    h->SetStats(0);
    h->Draw("COLZ");
    c->SetRightMargin(0.15);
    c->SetLeftMargin(0.12);
    c->SetBottomMargin(0.12);
    h->GetXaxis()->SetTitleOffset(1.2);
    h->GetYaxis()->SetTitleOffset(1.2);
    c->Update();
    // Optionally save the plot
    c->SaveAs("voxelID_vs_time.png");
    // Keep canvas open if running interactively
    if (gROOT->IsBatch() == kFALSE) {
        std::cout << "Close the canvas window to exit." << std::endl;
    }
    // f->Close(); // Don't close file if histogram is still in use
}

// New version for 2D histogram (time vs. energy) analysis
// This script reads the "hTimeVsEnergy" TH2 histogram from the ROOT file
// and displays it as a color map, with projections and fits if needed.

#include <TFile.h>
#include <TH2.h>
#include <TCanvas.h>
#include <TStyle.h>
#include <TString.h>
#include <TProfile.h>
#include <TF1.h>
#include <TPaveText.h>
#include <iostream>
#include <vector>

void drawTimeVsEnergy2D(const char* filename = "build/out.root", 
                        const char* outputName = "TimeVsEnergy2D.png",
                        double minTime = 0.0, double maxTime = 1000.0,
                        double minEnergy = 0.0, double maxEnergy = 10.0) {
  gStyle->SetOptStat(0);
  gStyle->SetPalette(kViridis);
  gStyle->SetPadTopMargin(0.1);
  gStyle->SetPadRightMargin(0.15);
  gStyle->SetPadBottomMargin(0.12);
  gStyle->SetPadLeftMargin(0.12);

  TFile *file = TFile::Open(filename);
  if (!file || file->IsZombie()) {
    std::cout << "Error opening file: " << filename << std::endl;
    return;
  }

  // Voxel histogram names and colors
  const char* voxelNames[5] = {"Y_m2", "Y_m1", "Y_0", "Y_1", "Y_2"};
  int voxelColors[5] = {kRed+1, kBlue+1, kGreen+2, kMagenta+2, kOrange+2};
  std::vector<TH2*> hists;
  std::vector<TProfile*> profiles;

  // Load histograms for each voxel
  for (int i = 0; i < 5; ++i) {
    char hname[64];
    snprintf(hname, sizeof(hname), "hTimeVsEnergy_%s", voxelNames[i]);
    TH2* h2 = (TH2*)file->Get(hname);
    if (!h2) {
      std::cout << "Warning: Could not find " << hname << std::endl;
      hists.push_back(nullptr);
      profiles.push_back(nullptr);
      continue;
    }
    h2->GetXaxis()->SetRangeUser(minTime, maxTime);    // Time on x-axis
    h2->GetYaxis()->SetRangeUser(minEnergy, maxEnergy); // Energy on y-axis
    hists.push_back(h2);
    TProfile* profY = h2->ProfileY(Form("profE_%s", voxelNames[i])); // Profile of energy vs time
    profiles.push_back(profY);
  }

  // Draw all voxel histograms as color maps in subpads
  TCanvas *canvas = new TCanvas("canvas", "Time vs Energy 2D Histograms (Voxels)", 1800, 900);
  canvas->Divide(3,2);
  for (int i = 0; i < 5; ++i) {
    canvas->cd(i+1);
    if (hists[i]) {
      hists[i]->SetTitle(Form("Voxel %s;Time (ns);Energy (MeV)", voxelNames[i]));
      hists[i]->Draw("COLZ");
      if (profiles[i]) {
        profiles[i]->SetLineColor(voxelColors[i]);
        profiles[i]->SetLineWidth(2);
        profiles[i]->Draw("SAME");
      }
    }
  }
  canvas->cd(6);
  TLegend* leg = new TLegend(0.1,0.1,0.9,0.9);
  for (int i = 0; i < 5; ++i) {
    if (hists[i]) leg->AddEntry(hists[i], Form("Voxel %s", voxelNames[i]), "f");
  }
  leg->Draw();

  canvas->SaveAs(outputName);
  std::cout << "Voxel 2D histogram plots saved as: " << outputName << std::endl;

  // Print number of entries in each histogram
  for (int i = 0; i < 5; ++i) {
    if (hists[i]) {
      std::cout << "Voxel " << voxelNames[i] << ": " << hists[i]->GetEntries() << " entries" << std::endl;
    } else {
      std::cout << "Voxel " << voxelNames[i] << ": histogram not found" << std::endl;
    }
  }
  file->Close();
}

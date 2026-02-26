#include <TFile.h>
#include <TTree.h>
#include <TCanvas.h>
#include <TH1D.h>
#include <TLegend.h>
#include <TStyle.h>
#include <TString.h>
#include <TF1.h>
#include <TFitResult.h>
#include <TPaveText.h>
#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <TFile.h>
#include <TTree.h>
#include <TCanvas.h>
#include <TH1D.h>
#include <TLegend.h>
#include <TStyle.h>
#include <TString.h>
#include <TF1.h>
#include <TFitResult.h>
#include <TPaveText.h>
#include <iostream>
#include <vector>
#include <string>
#include <iomanip>

struct VoxelInfo {
  std::string name;
  double xMin, xMax, yMin, yMax, zMin, zMax;
  int color;
};

void drawVoxelOverlayWithFits(const char* filename = "build/out.root", 
                              const char* outputName = "VoxelOverlay_Fits.png",
                              double minTime = 0.0, double maxTime = 10.0, 
                              int timeBins = 1000,
                              const char* particleFilter = "photon",
                              double minEnergy = 0.0,
                              double beamEnergy = 100.0) {

  gStyle->SetOptStat(0);
  gStyle->SetPadTopMargin(0.1);
  gStyle->SetPadRightMargin(0.15);
  gStyle->SetPadBottomMargin(0.12);
  gStyle->SetPadLeftMargin(0.12);
  
  TFile *file = TFile::Open(filename);
  if (!file || file->IsZombie()) {
    std::cout << "Error opening file: " << filename << std::endl;
    return;
  }

  TTree *tree = (TTree*)file->Get("IndividualHits");
  TTree *voxelTree = (TTree*)file->Get("VoxelIDs");
  if (!tree || !voxelTree) {
    std::cout << "Error: Could not find IndividualHits or VoxelIDs tree" << std::endl;
    file->Close();
    return;
  }

  // Define voxel names and colors (matching simulation order)
  std::vector<VoxelInfo> voxels = {
    {"Y_-2_Z29", 0, 0, 0, 0, 0, 0, kRed+1},
    {"Y_-1_Z29", 0, 0, 0, 0, 0, 0, kBlue+1},
    {"Y_0_Z29", 0, 0, 0, 0, 0, 0, kGreen+2},
    {"Y_1_Z29", 0, 0, 0, 0, 0, 0, kMagenta+2},
    {"Y_2_Z29", 0, 0, 0, 0, 0, 0, kOrange+2},
    {"Y_-2_Z15", 0, 0, 0, 0, 0, 0, kRed},
    {"Y_-1_Z15", 0, 0, 0, 0, 0, 0, kBlue},
    {"Y_0_Z15", 0, 0, 0, 0, 0, 0, kGreen},
    {"Y_1_Z15", 0, 0, 0, 0, 0, 0, kMagenta},
    {"Y_2_Z15", 0, 0, 0, 0, 0, 0, kOrange},
    {"Y_0_Z3", 0, 0, 0, 0, 0, 0, kCyan+1},
    {"Y_0_Z9", 0, 0, 0, 0, 0, 0, kViolet+1},
    {"Y_0_Z15", 0, 0, 0, 0, 0, 0, kGray+1},
    {"Y_0_Z21", 0, 0, 0, 0, 0, 0, kBlack},
    {"Y_0_Z29", 0, 0, 0, 0, 0, 0, kYellow+1}
  };
  int voxelCount = voxels.size();
  std::vector<TH1D*> histograms;

  // Set up variables for tree reading
  double energy, time;
  int voxelID;
  tree->SetBranchAddress("HitEdep", &energy);
  tree->SetBranchAddress("HitTime", &time);
  voxelTree->SetBranchAddress("VoxelID", &voxelID);

  // Fill histograms using VoxelID
  for (int v = 0; v < voxelCount; v++) {
    TString histName = Form("hist_%s", voxels[v].name.c_str());
    TString histTitle = Form("%s Energy vs Time", voxels[v].name.c_str());
    TH1D *hist = new TH1D(histName, histTitle, timeBins, minTime, maxTime);
    hist->SetLineColor(voxels[v].color);
    hist->SetLineWidth(2);
    hist->SetFillStyle(0);
    histograms.push_back(hist);
  }

  Long64_t nEntries = tree->GetEntries();
  if (voxelTree->GetEntries() != nEntries) {
    std::cout << "Error: IndividualHits and VoxelIDs trees have different entry counts!" << std::endl;
    file->Close();
    return;
  }

  for (Long64_t i = 0; i < nEntries; i++) {
    tree->GetEntry(i);
    voxelTree->GetEntry(i);
    if (energy < minEnergy) continue;
    if (voxelID >= 0 && voxelID < voxelCount) {
      histograms[voxelID]->Fill(time, energy);
    }
  }

  // Create canvas
  TCanvas *canvas = new TCanvas("canvas", "Voxel Energy vs Time Overlay with Fits", 1200, 800);
  canvas->cd();

  // Create histograms for each voxel
  for (int v = 0; v < voxelCount; v++) {
    TString histName = Form("hist_%s", voxels[v].name.c_str());
    TString histTitle = Form("%s Energy vs Time", voxels[v].name.c_str());
    
    TH1D *hist = new TH1D(histName, histTitle, timeBins, minTime, maxTime);
    hist->SetLineColor(voxels[v].color);
    hist->SetLineWidth(2);
    hist->SetFillStyle(0);
    
    histograms.push_back(hist);
  }

  // First pass: find actual time range in the data using voxelID
  std::cout << "Finding time range in data..." << std::endl;
  double actualMinTime = 1e9, actualMaxTime = -1e9;
  int totalValidHits = 0;
  for (Long64_t i = 0; i < tree->GetEntries(); i++) {
    tree->GetEntry(i);
    voxelTree->GetEntry(i);
    if (energy < minEnergy) continue;
    if (voxelID >= 0 && voxelID < voxelCount) {
      if (time < actualMinTime) actualMinTime = time;
      if (time > actualMaxTime) actualMaxTime = time;
      totalValidHits++;
    }
  }
  std::cout << "Found time range: " << actualMinTime << " to " << actualMaxTime << " ns" << std::endl;
  std::cout << "Total hits in voxels: " << totalValidHits << std::endl;
  
  // Use specified time range (default: 3-6 ns)
  double plotMinTime = minTime;
  double plotMaxTime = maxTime;
  
  // Clear and recreate histograms with correct time range
  histograms.clear();
  for (int v = 0; v < voxelCount; v++) {
    TString histName = Form("hist_%s", voxels[v].name.c_str());
    TString histTitle = Form("%s Energy vs Time", voxels[v].name.c_str());
    
    TH1D *hist = new TH1D(histName, histTitle, timeBins, plotMinTime, plotMaxTime);
    hist->SetLineColor(voxels[v].color);
    hist->SetLineWidth(2);
    hist->SetFillStyle(0);
    
    histograms.push_back(hist);
  }

  // Fill histograms with actual time range (sum energy in each time bin)
  std::cout << "Processing " << tree->GetEntries() << " entries..." << std::endl;
  for (Long64_t i = 0; i < tree->GetEntries(); i++) {
    // ...existing code...
    // This block is obsolete; histogram filling is now done using voxelID above.

  // Normalize and overlay histograms
  double maxY = 0;
  for (int v = 0; v < voxelCount; v++) {
    double integral = histograms[v]->Integral();
    if (integral > 0) histograms[v]->Scale(1.0 / integral);
    double currentMax = histograms[v]->GetMaximum();
    if (currentMax > maxY) maxY = currentMax;
  }
  bool firstDraw = true;
  for (int v = 0; v < voxelCount; v++) {
    if (histograms[v]->GetEntries() > 0) {
      histograms[v]->SetMaximum(1.1 * maxY);
      histograms[v]->SetTitle("Normalized Energy Deposition vs Time;Time (ns);Normalized Entries");
      if (firstDraw) {
        histograms[v]->Draw("HIST");
        firstDraw = false;
      } else {
        histograms[v]->Draw("HIST SAME");
      }
    }
  }
  // Create legend
  TLegend *legend = new TLegend(0.70, 0.35, 0.98, 0.55);
  legend->SetBorderSize(1);
  legend->SetFillStyle(1001);
  legend->SetFillColor(0);
  legend->SetTextSize(0.025);
  for (int v = 0; v < voxelCount; v++) {
    legend->AddEntry(histograms[v], voxels[v].name.c_str(), "l");
  }
  legend->Draw();

  canvas->SaveAs(outputName);
  std::cout << "\nOverlay plot with normalized histograms saved as: " << outputName << std::endl;

  file->Close();

// End of function
}
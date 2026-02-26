//
// drawTimeDepth.C
// Create time vs Z (depth) plots from ROOT simulation data
//

#include <TFile.h>
#include <TTree.h>
#include <TH2D.h>
#include <TH1D.h>
#include <TCanvas.h>
#include <TStyle.h>
#include <TString.h>
#include <iostream>
#include <TLeaf.h>
#include <TBranch.h>

void drawTimeDepth(const char* inName="out_fixed.root", const char* outPng="TimeDepth.png",
                   double timeMax=20.0, double zMin=0.0, double zMax=50.0,
                   int timeBins=400, int zBins=400) {
  
  std::cout << "=== drawTimeDepth: Creating time vs depth plots ===" << std::endl;
  std::cout << "Input: " << inName << std::endl;
  std::cout << "Output: " << outPng << std::endl;
  std::cout << "Time range: [0, " << timeMax << "] ns" << std::endl;
  std::cout << "Depth range: [" << zMin << ", " << zMax << "] cm" << std::endl;

  // Open input file
  TFile *f = TFile::Open(inName);
  if (!f || f->IsZombie()) {
    std::cerr << "Error: Cannot open " << inName << std::endl;
    return;
  }

  // Get the tree
  TTree *tree = (TTree*)f->Get("IndividualHits");
  if (!tree) {
    std::cerr << "Error: Cannot find tree IndividualHits" << std::endl;
    f->Close();
    return;
  }

  Long64_t nEntries = tree->GetEntries();
  std::cout << "Found " << nEntries << " entries in tree" << std::endl;

  // Check branch availability
  bool haveHitTime = (tree->GetBranch("HitTime") != nullptr);
  bool haveHitZ = (tree->GetBranch("HitZ") != nullptr);
  bool haveHitEdep = (tree->GetBranch("HitEdep") != nullptr);

  if (!haveHitZ) {
    std::cerr << "Error: HitZ branch not found" << std::endl;
    f->Close();
    return;
  }

  if (!haveHitTime) {
    std::cerr << "Warning: HitTime branch not found - using entry number as proxy" << std::endl;
  }

  if (!haveHitEdep) {
    std::cerr << "Warning: HitEdep branch not found - using unit weights" << std::endl;
  }

  // Set up branch addresses
  double hitTime = 0.0;
  float hitTimeF = 0.0f;
  double hitZ = 0.0;
  double hitEdep = 0.0;
  bool useFloatTime = false;

  tree->SetBranchAddress("HitZ", &hitZ);
  
  if (haveHitEdep) {
    tree->SetBranchAddress("HitEdep", &hitEdep);
  }

  if (haveHitTime) {
    // Detect time data type
    TLeaf *timeLeaf = tree->GetLeaf("HitTime");
    if (timeLeaf) {
      const char *typeName = timeLeaf->GetTypeName();
      std::cout << "HitTime data type: " << (typeName ? typeName : "(unknown)") << std::endl;
      if (typeName && (strcmp(typeName, "Float_t") == 0 || strcmp(typeName, "float") == 0)) {
        tree->SetBranchAddress("HitTime", &hitTimeF);
        useFloatTime = true;
      } else {
        tree->SetBranchAddress("HitTime", &hitTime);
      }
    } else {
      tree->SetBranchAddress("HitTime", &hitTime);
    }
  }

  // Create histograms
  TH2D *h2D_TimeZ = new TH2D("h2D_TimeZ", 
                             "Hit Distribution: Time vs Depth;Time (ns);Depth Z (cm);Hits per bin",
                             timeBins, 0.0, timeMax, 
                             zBins, zMin, zMax);

  TH2D *h2D_TimeZ_Edep = new TH2D("h2D_TimeZ_Edep",
                                  "Energy Deposition: Time vs Depth;Time (ns);Depth Z (cm);Energy deposited (MeV)",
                                  timeBins, 0.0, timeMax,
                                  zBins, zMin, zMax);

  TH1D *h1D_Time = new TH1D("h1D_Time",
                            "Time Distribution;Time (ns);Hits",
                            timeBins, 0.0, timeMax);

  TH1D *h1D_Depth = new TH1D("h1D_Depth",
                             "Depth Distribution;Depth Z (cm);Hits", 
                             zBins, zMin, zMax);

  // Fill histograms
  std::cout << "Filling histograms..." << std::endl;
  Long64_t validEntries = 0;
  Long64_t invalidTime = 0;
  Long64_t invalidZ = 0;

  for (Long64_t i = 0; i < nEntries; i++) {
    if (tree->GetEntry(i) <= 0) continue;

    // Get current time value
    double currentTime = 0.0;
    if (haveHitTime) {
      currentTime = useFloatTime ? (double)hitTimeF : hitTime;
    } else {
      // Use entry number scaled to time range as proxy
      currentTime = (double(i) / double(nEntries)) * timeMax;
    }

    // Validate data
    if (!std::isfinite(hitZ)) {
      invalidZ++;
      continue;
    }
    
    if (haveHitTime && !std::isfinite(currentTime)) {
      invalidTime++;
      continue;
    }

    if (!haveHitEdep) {
      hitEdep = 1.0; // Unit weight
    }

    // Fill histograms
    if (currentTime >= 0.0 && currentTime <= timeMax && 
        hitZ >= zMin && hitZ <= zMax) {
      
      h2D_TimeZ->Fill(currentTime, hitZ);
      if (haveHitEdep && std::isfinite(hitEdep) && hitEdep > 0) {
        h2D_TimeZ_Edep->Fill(currentTime, hitZ, hitEdep);
      }
      h1D_Time->Fill(currentTime);
      h1D_Depth->Fill(hitZ);
      validEntries++;
    }

    if (i % 100000 == 0) {
      std::cout << "Processed " << i << "/" << nEntries << " entries..." << std::endl;
    }
  }

  std::cout << "Processing complete:" << std::endl;
  std::cout << "  Valid entries: " << validEntries << std::endl;
  std::cout << "  Invalid time: " << invalidTime << std::endl;
  std::cout << "  Invalid Z: " << invalidZ << std::endl;

  // Set up canvas
  gStyle->SetOptStat(0);
  gStyle->SetPalette(kViridis);

  TCanvas *c = new TCanvas("c_timeDepth", "Time vs Depth Analysis", 1400, 1000);
  c->Divide(2, 2);

  // Plot 1: 2D histogram - Hit count
  c->cd(1);
  gPad->SetLogz(1);
  h2D_TimeZ->SetMinimum(0.5);
  h2D_TimeZ->Draw("COLZ");
  gPad->SetRightMargin(0.15);

  // Plot 2: 2D histogram - Energy deposition
  c->cd(2);
  if (haveHitEdep && h2D_TimeZ_Edep->GetEntries() > 0) {
    gPad->SetLogz(1);
    h2D_TimeZ_Edep->SetMinimum(1e-6);
    h2D_TimeZ_Edep->Draw("COLZ");
  } else {
    // Show hit count if no energy data
    gPad->SetLogz(1);
    h2D_TimeZ->SetMinimum(0.5);
    h2D_TimeZ->Draw("COLZ");
  }
  gPad->SetRightMargin(0.15);

  // Plot 3: Time distribution
  c->cd(3);
  h1D_Time->SetLineColor(kBlue);
  h1D_Time->SetLineWidth(2);
  h1D_Time->Draw("HIST");
  gPad->SetLogy(1);

  // Plot 4: Depth distribution  
  c->cd(4);
  h1D_Depth->SetLineColor(kRed);
  h1D_Depth->SetLineWidth(2);
  h1D_Depth->Draw("HIST");
  gPad->SetLogy(1);

  // Save canvas
  c->SaveAs(outPng);
  std::cout << "Saved plot: " << outPng << std::endl;

  // Clean up
  f->Close();
  delete c;

  std::cout << "=== drawTimeDepth complete ===" << std::endl;
}

// Wrapper function with debug-style parameters
void drawTimeDepthDebug(const char* inName="out_fixed.root", const char* outPng="TimeDepth_debug.png") {
  drawTimeDepth(inName, outPng, 20.0, 0.0, 50.0, 200, 100);
}

// Wrapper function for high-resolution analysis
void drawTimeDepthHiRes(const char* inName="out_fixed.root", const char* outPng="TimeDepth_hires.png") {
  drawTimeDepth(inName, outPng, 20.0, 0.0, 50.0, 400, 200);
}
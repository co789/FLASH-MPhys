//
// drawVoxelEdepTime.C
// Analyze energy deposition vs time for specific voxel regions
//

#include <TFile.h>
#include <TTree.h>
#include <TCanvas.h>
#include <TH1D.h>
#include <TH2D.h>
#include <TLegend.h>
#include <TStyle.h>
#include <TString.h>
#include <TLine.h>
#include <TText.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>

// Particle velocity calculator for relativistic particles
class ParticleVelocityCalculator {
private:
  static const double c; // Speed of light in cm/ns
  
public:
  // Calculate velocity for electrons (or any particle with known rest mass)
  static double calculateElectronVelocity(double kineticEnergyMeV) {
    const double electron_rest_mass = 0.511; // MeV/c²
    double total_energy = kineticEnergyMeV + electron_rest_mass;
    double gamma = total_energy / electron_rest_mass;
    double beta = sqrt(1.0 - 1.0/(gamma*gamma));
    return beta * c;
  }
  
  // Calculate velocity for any particle given kinetic energy and rest mass
  static double calculateVelocity(double kineticEnergyMeV, double restMassMeV) {
    double total_energy = kineticEnergyMeV + restMassMeV;
    double gamma = total_energy / restMassMeV;
    double beta = sqrt(1.0 - 1.0/(gamma*gamma));
    return beta * c;
  }
  
  // For photons, velocity is always c
  static double getPhotonVelocity() {
    return c;
  }
  
  // Print velocity analysis for given particle
  static void printVelocityAnalysis(const char* particleName, double kineticEnergyMeV, 
                                   double restMassMeV = 0.0) {
    std::cout << "\n=== " << particleName << " Velocity Analysis ===" << std::endl;
    std::cout << "Kinetic Energy: " << kineticEnergyMeV << " MeV" << std::endl;
    
    if (restMassMeV > 0) {
      double velocity = calculateVelocity(kineticEnergyMeV, restMassMeV);
      double total_energy = kineticEnergyMeV + restMassMeV;
      double gamma = total_energy / restMassMeV;
      double beta = velocity / c;
      
      std::cout << "Rest Mass: " << restMassMeV << " MeV/c²" << std::endl;
      std::cout << "Total Energy: " << total_energy << " MeV" << std::endl;
      std::cout << "Gamma factor: " << gamma << std::endl;
      std::cout << "Beta (v/c): " << std::fixed << std::setprecision(6) << beta << std::endl;
      std::cout << "Velocity: " << velocity << " cm/ns" << std::endl;
      std::cout << "Velocity: " << velocity/c << " * c" << std::endl;
      
      // Compare time-of-flight for different distances
      std::vector<double> distances = {3.0, 9.0, 15.0, 21.0, 27.0}; // cm
      std::cout << "\n--- Time-of-Flight Comparison vs Photons ---" << std::endl;
      std::cout << "Distance (cm) | Photon (ps) | " << particleName << " (ps) | Difference (ps) | Rel. Diff (%)" << std::endl;
      std::cout << "--------------|-------------|----------------|-----------------|---------------" << std::endl;
      
      for (double dist : distances) {
        double photon_time = (dist / c) * 1000.0; // Convert to ps
        double particle_time = (dist / velocity) * 1000.0; // Convert to ps
        double diff = particle_time - photon_time;
        double rel_diff = (diff / photon_time) * 100.0;
        
        std::cout << std::setw(12) << std::fixed << std::setprecision(1) << dist << " | " 
                  << std::setw(10) << std::setprecision(3) << photon_time << "  | "
                  << std::setw(13) << std::setprecision(3) << particle_time << "  | "
                  << std::setw(14) << std::setprecision(3) << diff << "  | "
                  << std::setw(12) << std::setprecision(4) << rel_diff << std::endl;
      }
    } else {
      // Photon case
      std::cout << "Rest Mass: 0 (photon)" << std::endl;
      std::cout << "Velocity: " << c << " cm/ns (speed of light)" << std::endl;
    }
  }
};

// Define static constant
const double ParticleVelocityCalculator::c = 29.9792458; // cm/ns

struct VoxelRegion {
  double xMin, xMax, yMin, yMax, zMin, zMax;
  TString name;
  int color;
  
  VoxelRegion(double x1, double x2, double y1, double y2, double z1, double z2, 
              const char* n, int c) : 
    xMin(x1), xMax(x2), yMin(y1), yMax(y2), zMin(z1), zMax(z2), name(n), color(c) {}
  
  bool contains(double x, double y, double z) const {
    return (x >= xMin && x <= xMax && y >= yMin && y <= yMax && z >= zMin && z <= zMax);
  }
  
  void print() const {
    std::cout << "  " << name << ": X[" << xMin << "," << xMax << "] Y[" 
              << yMin << "," << yMax << "] Z[" << zMin << "," << zMax << "] cm" << std::endl;
  }
};

void drawVoxelEdepTime(const char* inName="out_fixed.root", const char* outPng="VoxelEdepTime.png",
                       double timeMin=-0.05, double timeMax=0.7, int timeBins=1000000,
                       const char* particleType="electron", double particleEnergyMeV=50.0) {
  
  std::cout << "=== Voxel Energy Deposition vs Time Analysis ===" << std::endl;
  std::cout << "Input: " << inName << std::endl;
  std::cout << "Output: " << outPng << std::endl;
  std::cout << "Time range: [" << timeMin << ", " << timeMax << "] ps" << std::endl;
  std::cout << "Particle: " << particleType << " (" << particleEnergyMeV << " MeV)" << std::endl;
  
  // Calculate particle velocity based on type
  double particleVelocity = ParticleVelocityCalculator::getPhotonVelocity(); // Default to photon
  
  if (strcmp(particleType, "electron") == 0) {
    particleVelocity = ParticleVelocityCalculator::calculateElectronVelocity(particleEnergyMeV);
    ParticleVelocityCalculator::printVelocityAnalysis("Electron", particleEnergyMeV, 0.511);
  } else if (strcmp(particleType, "photon") == 0) {
    ParticleVelocityCalculator::printVelocityAnalysis("Photon", particleEnergyMeV, 0.0);
  } else {
    std::cout << "Warning: Unknown particle type '" << particleType << "', using photon velocity" << std::endl;
    ParticleVelocityCalculator::printVelocityAnalysis("Unknown (using photon)", particleEnergyMeV, 0.0);
  }

  // Define voxel regions of interest
  std::vector<VoxelRegion> voxels;
  
  // 5 equally spaced 1×1×1 cm voxels along Z-axis, centered at X=0, Y=0
  // Z positions: 3, 9, 15, 21, 27 cm (spanning 0-30 cm with ~6 cm spacing)
  // Each voxel is 1 cm³ (from center±0.5 cm in each dimension)
  voxels.push_back(VoxelRegion(-0.5, 0.5, -0.5, 0.5, 2.5, 3.5, "Voxel_Z3", kRed));
  voxels.push_back(VoxelRegion(-0.5, 0.5, -0.5, 0.5, 8.5, 9.5, "Voxel_Z9", kBlue));
  voxels.push_back(VoxelRegion(-0.5, 0.5, -0.5, 0.5, 14.5, 15.5, "Voxel_Z15", kGreen+2));
  voxels.push_back(VoxelRegion(-0.5, 0.5, -0.5, 0.5, 20.5, 21.5, "Voxel_Z21", kOrange+2));
  voxels.push_back(VoxelRegion(-0.5, 0.5, -0.5, 0.5, 26.5, 27.5, "Voxel_Z27", kMagenta+2));

  std::cout << "\nDefined voxel regions:" << std::endl;
  for (const auto& voxel : voxels) {
    voxel.print();
  }

  // Constants for individual hit time-of-flight corrections
  const double sourceDistance = 100.0; // cm, source to detector front
  const double speedOfLight = 29.9792458; // cm/ns (for reference)
  
  std::cout << "\nTime-of-Flight Correction Details:" << std::endl;
  std::cout << "Using particle velocity: " << std::fixed << std::setprecision(6) 
            << particleVelocity << " cm/ns" << std::endl;
  std::cout << "Speed of light: " << speedOfLight << " cm/ns" << std::endl;
  std::cout << "Velocity ratio (v/c): " << particleVelocity/speedOfLight << std::endl;

  // Open input file
  TFile *f = TFile::Open(inName);
  if (!f || f->IsZombie()) {
    std::cerr << "Error: Cannot open " << inName << std::endl;
    return;
  }

  TTree *tree = (TTree*)f->Get("IndividualHits");
  if (!tree) {
    std::cerr << "Error: Cannot find tree IndividualHits" << std::endl;
    f->Close();
    return;
  }

  Long64_t n = tree->GetEntries();
  std::cout << "\nFound " << n << " entries in tree" << std::endl;

  // Set up branch addresses
  Double_t HitEdep, HitX, HitY, HitZ, HitTime;
  tree->SetBranchAddress("HitEdep", &HitEdep);
  tree->SetBranchAddress("HitX", &HitX);
  tree->SetBranchAddress("HitY", &HitY);
  tree->SetBranchAddress("HitZ", &HitZ);
  tree->SetBranchAddress("HitTime", &HitTime);

  // Create histograms for each voxel
  std::vector<TH1D*> histograms;
  for (size_t i = 0; i < voxels.size(); ++i) {
    TString histName = Form("h_voxel_%zu", i);
    TString histTitle = Form("Energy vs Time: %s;Time (ps);Energy deposited (MeV)", 
                           voxels[i].name.Data());
    TH1D* h = new TH1D(histName, histTitle, timeBins, timeMin, timeMax);
    h->SetLineColor(voxels[i].color);
    h->SetLineWidth(2);
    h->SetFillColorAlpha(voxels[i].color, 0.3);
    histograms.push_back(h);
  }

  // Fill histograms
  std::cout << "Processing hits..." << std::endl;
  std::vector<long long> voxelCounts(voxels.size(), 0);
  long long totalHits = 0;
  
  for (Long64_t i = 0; i < n; ++i) {
    if (tree->GetEntry(i) <= 0) continue;
    
    // Skip invalid entries
    if (!std::isfinite(HitTime) || !std::isfinite(HitEdep) || 
        !std::isfinite(HitX) || !std::isfinite(HitY) || !std::isfinite(HitZ)) continue;
    
    if (HitTime <= 0 || HitEdep <= 0) continue;
    
    totalHits++;
    
    // Check which voxels contain this hit
    for (size_t v = 0; v < voxels.size(); ++v) {
      if (voxels[v].contains(HitX, HitY, HitZ)) {
        // Calculate precise time-of-flight correction using actual hit position and particle velocity
        double actualDistance = sqrt(pow(sourceDistance + HitZ, 2) + 
                                   pow(HitX, 2) + pow(HitY, 2));
        double actualTimeCorrection = actualDistance / particleVelocity; // Use particle velocity instead of c
        
        // Apply individual hit time-of-flight correction and convert to picoseconds
        double correctedTime = (HitTime - actualTimeCorrection) * 1000.0; // Convert ns to ps
        
        // Only fill if corrected time is within our range
        if (correctedTime >= timeMin && correctedTime <= timeMax) {
          histograms[v]->Fill(correctedTime, HitEdep);
          voxelCounts[v]++;
        }
      }
    }
    
    if (i % 20000 == 0) {
      std::cout << "  Processed " << i << "/" << n << " entries..." << std::endl;
    }
  }

  std::cout << "\nVoxel statistics:" << std::endl;
  for (size_t v = 0; v < voxels.size(); ++v) {
    double totalE = histograms[v]->Integral() * (timeMax / timeBins); // Approximate
    std::cout << "  " << voxels[v].name << ": " << voxelCounts[v] 
              << " hits, " << histograms[v]->GetEntries() << " entries" << std::endl;
  }

  // Calculate temporal statistics for each voxel
  std::cout << "\nTemporal Analysis:" << std::endl;
  for (size_t v = 0; v < voxels.size(); ++v) {
    if (histograms[v]->GetEntries() > 0) {
      double mean = histograms[v]->GetMean();
      double stdDev = histograms[v]->GetStdDev();
      double totalEnergy = histograms[v]->Integral(); // Sum of all energy depositions
      
      // Find first and last hit times from histogram
      double firstHitTime = 0, lastHitTime = 0;
      bool foundFirst = false;
      
      for (int bin = 1; bin <= histograms[v]->GetNbinsX(); ++bin) {
        if (histograms[v]->GetBinContent(bin) > 0) {
          if (!foundFirst) {
            firstHitTime = histograms[v]->GetBinCenter(bin);
            foundFirst = true;
          }
          lastHitTime = histograms[v]->GetBinCenter(bin);
        }
      }
      
      double temporalSpread = lastHitTime - firstHitTime;
      
      std::cout << "  " << voxels[v].name << ": " << std::endl;
      std::cout << "    Total energy: " << std::fixed << std::setprecision(6) << totalEnergy << " MeV" << std::endl;
      std::cout << "    Mean time: " << mean << " ps" << std::endl;
      std::cout << "    Std deviation: " << stdDev << " ps" << std::endl;
      std::cout << "    First hit: " << firstHitTime << " ps" << std::endl;
      std::cout << "    Last hit: " << lastHitTime << " ps" << std::endl;
      std::cout << "    Temporal spread: " << temporalSpread << " ps" << std::endl;
    } else {
      std::cout << "  " << voxels[v].name << ": No hits recorded" << std::endl;
    }
  }

  // Create canvas with single plot - energy deposition vs time for all voxels
  gStyle->SetOptStat(0);
  TCanvas *c = new TCanvas("c_voxels", "Energy Deposition vs Time - All Voxels", 1000, 700);
  c->SetLeftMargin(0.12);
  c->SetRightMargin(0.12);
  c->SetTopMargin(0.10);
  c->SetBottomMargin(0.12);

  // Find maximum Y value for scaling
  double maxY = 0;
  for (auto* h : histograms) {
    if (h->GetMaximum() > maxY) maxY = h->GetMaximum();
  }
  
  // Plot individual voxel time profiles
  bool first = true;
  for (auto* h : histograms) {
    if (h->GetEntries() > 0) {
      h->SetMaximum(maxY * 1.1);
      h->SetTitle("Energy Deposition vs Time - Time-of-Flight Corrected;Time - ToF correction (ps);Energy deposited (MeV)");
      h->Draw(first ? "HIST" : "HIST SAME");
      first = false;
    }
  }
  
  // Create legend
  TLegend* leg = new TLegend(0.65, 0.6, 0.88, 0.88);
  leg->SetTextSize(0.04);
  leg->SetFillColor(0);
  leg->SetBorderSize(1);
  for (size_t v = 0; v < voxels.size(); ++v) {
    if (histograms[v]->GetEntries() > 0) {
      leg->AddEntry(histograms[v], voxels[v].name, "lf");
    }
  }
  leg->Draw();

  c->Update();
  c->Print(outPng);

  // Save histograms
  TFile fout("voxel_histograms.root", "RECREATE");
  for (size_t v = 0; v < voxels.size(); ++v) {
    histograms[v]->Write();
  }
  fout.Close();

  f->Close();
  std::cout << "Saved: " << outPng << " and voxel_histograms.root" << std::endl;
}

// Wrapper function for specific voxel analysis
void analyzeSpecificVoxel(const char* inName="out_fixed.root", 
                          double xMin=-2.5, double xMax=2.5,
                          double yMin=-2.5, double yMax=2.5, 
                          double zMin=-2.5, double zMax=2.5,
                          const char* voxelName="CustomVoxel",
                          const char* outPng="SingleVoxel.png") {
  
  std::cout << "=== Single Voxel Analysis ===" << std::endl;
  std::cout << "Analyzing voxel: " << voxelName << std::endl;
  std::cout << "Region: X[" << xMin << "," << xMax << "] Y[" << yMin << "," << yMax 
            << "] Z[" << zMin << "," << zMax << "] cm" << std::endl;

  TFile *f = TFile::Open(inName);
  if (!f || f->IsZombie()) {
    std::cerr << "Error: Cannot open " << inName << std::endl;
    return;
  }

  TTree *tree = (TTree*)f->Get("IndividualHits");
  if (!tree) {
    std::cerr << "Error: Cannot find tree IndividualHits" << std::endl;
    f->Close();
    return;
  }

  // Create detailed analysis for single voxel
  TH1D* hTime = new TH1D("hTime", Form("%s: Energy vs Time;Time (ns);Energy deposited (MeV)", voxelName), 
                         400, 0, 20);
  TH1D* hEnergy = new TH1D("hEnergy", Form("%s: Energy Distribution;Energy (MeV);Hits", voxelName), 
                           100, 0, 10);
  TH2D* h2d = new TH2D("h2d", Form("%s: Energy vs Time 2D;Time (ns);Energy (MeV)", voxelName), 
                       200, 0, 20, 100, 0, 6);

  Double_t HitEdep, HitX, HitY, HitZ, HitTime;
  tree->SetBranchAddress("HitEdep", &HitEdep);
  tree->SetBranchAddress("HitX", &HitX);
  tree->SetBranchAddress("HitY", &HitY);
  tree->SetBranchAddress("HitZ", &HitZ);
  tree->SetBranchAddress("HitTime", &HitTime);

  Long64_t n = tree->GetEntries();
  long long voxelHits = 0;
  double totalEnergy = 0;

  for (Long64_t i = 0; i < n; ++i) {
    if (tree->GetEntry(i) <= 0) continue;
    
    if (!std::isfinite(HitTime) || !std::isfinite(HitEdep) || HitTime <= 0 || HitEdep <= 0) continue;
    
    if (HitX >= xMin && HitX <= xMax && HitY >= yMin && HitY <= yMax && 
        HitZ >= zMin && HitZ <= zMax) {
      hTime->Fill(HitTime, HitEdep);
      hEnergy->Fill(HitEdep);
      h2d->Fill(HitTime, HitEdep);
      voxelHits++;
      totalEnergy += HitEdep;
    }
  }

  std::cout << "Results:" << std::endl;
  std::cout << "  Total hits: " << voxelHits << std::endl;
  std::cout << "  Total energy: " << totalEnergy << " MeV" << std::endl;
  std::cout << "  Average energy per hit: " << (voxelHits > 0 ? totalEnergy/voxelHits : 0) << " MeV" << std::endl;

  gStyle->SetOptStat(0);
  TCanvas *c = new TCanvas("c_single", "Single Voxel Analysis", 1200, 900);
  c->Divide(2, 2);

  c->cd(1);
  gPad->SetLeftMargin(0.12);
  hTime->SetFillColor(kAzure+3);
  hTime->SetLineColor(kBlue+2);
  hTime->Draw("HIST");

  c->cd(2);
  gPad->SetLeftMargin(0.12);
  hEnergy->SetFillColor(kGreen+3);
  hEnergy->SetLineColor(kGreen+2);
  hEnergy->Draw("HIST");

  c->cd(3);
  gPad->SetLeftMargin(0.12);
  gPad->SetRightMargin(0.15);
  h2d->Draw("COLZ");

  c->cd(4);
  gPad->SetLeftMargin(0.12);
  // Add statistics text
  TString statsText = Form("Voxel: %s\nHits: %lld\nTotal E: %.3f MeV\nAvg E: %.3f MeV", 
                          voxelName, voxelHits, totalEnergy, 
                          voxelHits > 0 ? totalEnergy/voxelHits : 0);
  
  TText *text = new TText(0.1, 0.5, statsText);
  text->SetTextSize(0.06);
  text->Draw();

  c->Update();
  c->Print(outPng);

  f->Close();
  std::cout << "Saved: " << outPng << std::endl;
}
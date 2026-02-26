#include <TCanvas.h>
#include <TFile.h>
#include <TH1.h>
#include <TH2.h>
#include <TRandom.h>
#include <TStyle.h>
#include <TString.h>
#include <TTree.h>
#include <TTreeReader.h>

#include <iomanip>
#include <iostream>

// Struct to encapsulate histogram decoration parameters
struct HistogramDecoration
{
  int         lineWidth      = -1;
  int         lineColor      = -1;
  const char *xTitle        = nullptr;
  const char *yTitle        = nullptr;
  const char *zTitle        = nullptr;
  double      xRangeMin      = 0.;
  double      xRangeMax      = 0.;
  double      yRangeMin      = 0.;
  double      yRangeMax      = 0.;
};

// Function to show the progress bar
void PrintProgressBar(
  const int progress, 
  const int nHits, 
  const int barWidth = 50);

void DecorateHistogram(TH1 *hist, const HistogramDecoration &decoration);

void processSim(
  const TString inFileName   = "out.root", //input file name
  const TString outFileName  = "energyDistribution.png",
  const int     nEvts        = -1,
  const double  E_threshold  = 0.,
  const double  E_resolution = 0.) //energy resolution in percent (FWHM) (used to smear measured Edep)
{
  // Open the input file
  TFile *file_input = TFile::Open(inFileName);
  if (!file_input || file_input->IsZombie())
  {
    std::cerr << "Error: Unable to open file " 
              << inFileName << std::endl;
    return;
  }

  // Process the energy spectrum TTree
  TTree *tree1 = (TTree*)file_input->Get("EnergySpectrum");
  if (!tree1)
  {
    std::cerr << "Error: TTree 'EnergySpectrum' not found in file " 
              << inFileName << std::endl;
    return;
  }

  TTreeReader reader1(tree1); //simplifies access to TTree data
  TTreeReaderValue<double> EdepEvent(reader1, "EventEdep");
  const int nEvents = tree1->GetEntries(); //reads number of entries in the TTree
  std::cout << nEvents << " primary particles found." << std::endl;

  constexpr int spectrumBins = 50;
  constexpr double spectrumMin  = 0.0;

  // Scan the TTree to find the maximum EdepEvent during the simulation
  double spectrumMax = -1.0;
  while (reader1.Next()) //iterates through all entries in the TTree to find max EventEdep to set histogram upper bound
  {
    if (*EdepEvent > spectrumMax)
        spectrumMax = *EdepEvent;
  }

  spectrumMax *= 1.1; // Add 10% margin to the maximum value for better visualization

  reader1.Restart();

  TH1D *spectrum = new TH1D("spectrum", "",
                            spectrumBins, spectrumMin, spectrumMax); //creates the histogram for the energy spectrum

  // Count detected particles for efficiency
  int count = 0;
  double resolutionFactor = E_resolution / (100. * 2.355); //converts FWHM to standard deviation

  while (reader1.Next()) 
  {
    double Edep_meas = gRandom->Gaus(
      *EdepEvent, resolutionFactor * (*EdepEvent)); //smears the energy deposited to simulate detector resolution with gaussian

    if (Edep_meas > E_threshold)
    {
      ++count;
      spectrum->Fill(Edep_meas); //fill spectrum with smeared energy deposit
    }
  }

  if (nEvts > 0)
  {
    double efficiency = static_cast<double>(count) * 100. / nEvts; //compute detection efficiency
    std::cout << "Detection efficiency = " 
              << std::setprecision(3) << efficiency << "%" 
              << std::endl;
  }

  // Process the individual hits TTree
  TTree *tree2 = (TTree*)file_input->Get("IndividualHits");
  if (!tree2)
  {
    std::cerr << "Error: TTree 'IndividualHits' not found in file " 
              << inFileName << std::endl;
    return;
  }

  // We'll use SetBranchAddress + GetEntry for robust access. TTreeReader can crash
  // on files with corrupted baskets; SetBranchAddress lets us detect bad entries
  // and skip them.

  const int nHits = static_cast<int>(tree2->GetEntries()); //reads number of hit rows
  std::cout  << "Processing " << nHits << " hits" << std::endl;

  // Helper: safe sampling function to compute an approximate maximum HitTime
  auto SafeComputeTimeMax = [&](TTree *t, double defaultMax = 100.0, int samples = 10000) {
    double ht = 0.0;
    if (!t) return defaultMax;
    Long64_t n = t->GetEntries();
    if (n <= 0) return defaultMax;

    // attach branch to a local variable
    if (t->SetBranchAddress("HitTime", &ht) < 0) return defaultMax;

    Long64_t maxSamples = std::min<Long64_t>(samples, n);
    double maxFound = -1.0;
    int consecutiveErrors = 0;
    const int maxConsecErrors = 100; // abort if too many bad reads

    for (Long64_t i = 0; i < maxSamples; ++i) {
      Long64_t idx = (i * n) / maxSamples; // evenly spaced sampling
      if (t->GetEntry(idx) < 0) {
        ++consecutiveErrors;
        if (consecutiveErrors > maxConsecErrors) {
          // give up and return fallback
          return defaultMax;
        }
        continue; // skip this sample
      }
      consecutiveErrors = 0;
      if (ht > maxFound) maxFound = ht;
    }

    if (maxFound <= 0.0) return defaultMax;
    return maxFound * 1.1; // add 10% headroom
  };

  constexpr int zBins = 300; //create histograms
  constexpr int xyBins = 300;
  constexpr int xzBins = 300;
  constexpr double xRange = 15.0;
  constexpr double yRange = 15.0;
  constexpr double zMax = 30.0;

  TH1D *EdepZ_distr = new TH1D("EdepZ_distr", "",
                               zBins, 0.0, zMax);

  TH2D *EdepXY_distr = new TH2D("EdepXY_distr", "",
                                xyBins, -xRange, xRange, 
                                xyBins, -yRange, yRange);

  TH2D *EdepZY_distr = new TH2D("EdepZY_distr", "",
                                zBins, 0.0, zMax, 
                                xyBins, -yRange, yRange);

  // Prepare branch addresses for robust access
  double hitEdep_val = 0.0;
  double hitX_val = 0.0;
  double hitY_val = 0.0;
  double hitZ_val = 0.0;
  double hitTime_val = 0.0;

  if (tree2->SetBranchAddress("HitEdep", &hitEdep_val) < 0) {
    std::cerr << "Warning: cannot attach branch HitEdep; continuing with zeros\n";
  }
  if (tree2->SetBranchAddress("HitX", &hitX_val) < 0) {
    std::cerr << "Warning: cannot attach branch HitX; continuing with zeros\n";
  }
  if (tree2->SetBranchAddress("HitY", &hitY_val) < 0) {
    std::cerr << "Warning: cannot attach branch HitY; continuing with zeros\n";
  }
  if (tree2->SetBranchAddress("HitZ", &hitZ_val) < 0) {
    std::cerr << "Warning: cannot attach branch HitZ; continuing with zeros\n";
  }
  if (tree2->SetBranchAddress("HitTime", &hitTime_val) < 0) {
    std::cerr << "Warning: cannot attach branch HitTime; continuing with zeros\n";
  }

  // Attempt to compute an autoscaled max time using sampling; if it fails,
  // fall back to 100 ns fixed range.
  double computedTimeMax = SafeComputeTimeMax(tree2, 100.0, 10000);
  constexpr int timeBins = 200;
  const double timeMin = 0.0;
  const double timeMax = computedTimeMax;
  TH1D *HitTime_distr = new TH1D("HitTime_distr", "",
                                 timeBins, timeMin, timeMax);

  int progressCount = 0; // Initialize progress counter
  int badEntries = 0;

  for (int i = 0; i < nHits; ++i) {
    if (i % 10000 == 0 || i == nHits - 1) PrintProgressBar(i, nHits);

    Long64_t got = tree2->GetEntry(i);
    if (got <= 0) {
      ++badEntries;
       //skip bad entry but continue scanning (do not crash)
      continue;
    }

    ++progressCount;
    EdepZ_distr->Fill(hitZ_val, hitEdep_val);
    EdepXY_distr->Fill(hitX_val, hitY_val, hitEdep_val);
    EdepZY_distr->Fill(hitZ_val, hitY_val, hitEdep_val);
    HitTime_distr->Fill(hitTime_val);
  }


  PrintProgressBar(nHits, nHits);

  if (badEntries > 0) {
    std::cerr << "Warning: skipped " << badEntries << " bad hit entries while reading tree\n";
  }

  // Apply decorations
  HistogramDecoration spectrumDecoration = 
  {
    2, 
    kBlack, 
    "Energy deposited (MeV)", 
    "Count", 
    nullptr, 
    0., 
    spectrumMax, 
    0., 
    0.
  };

  HistogramDecoration depthDecoration = 
  {
    2, 
    kRed, 
    "Depth (cm)", 
    "Energy deposited (MeV)", 
    nullptr, 
    0., 
    zMax, 
    0., 
    0.
  };

  HistogramDecoration xyDecoration = 
  {
    -1, 
    -1, 
    "X (cm)", 
    "Y (cm)", 
    "Energy deposited (MeV)", 
    -xRange, 
    xRange, 
    -yRange, 
    yRange
  };

  HistogramDecoration zyDecoration = 
  {
    -1, 
    -1, 
    "Depth (cm)", 
    "Y (cm)", 
    "Energy deposited (MeV)", 
    0., 
    zMax, 
    -xRange, 
    xRange
  };

  // Apply decorations to histograms
  DecorateHistogram(spectrum, spectrumDecoration);
  DecorateHistogram(EdepZ_distr, depthDecoration);
  DecorateHistogram(EdepXY_distr, xyDecoration);
  DecorateHistogram(EdepZY_distr, zyDecoration);
  DecorateHistogram(HitTime_distr, HistogramDecoration{2, kBlue, "Time (ns)", "Count", nullptr, timeMin, timeMax, 0., 0.});

  // Plot histograms
  gStyle->SetOptStat(0);

  TCanvas *C1 = new TCanvas("C1", "Histograms", 900, 825);

  C1->Divide(2, 2);  // Divide canvas into 4 pads
  gStyle->SetPalette(kRainBow);
  gStyle->SetNumberContours(100);

  // Pad 1 (Energy spectrum)
  C1->cd(1);
  gPad->SetLeftMargin(0.15);
  gPad->SetRightMargin(0.05);
  spectrum->Draw("HIST");

  // Pad 2 (Energy deposited vs. phantom depth)
  C1->cd(2);
  gPad->SetLeftMargin(0.15);
  gPad->SetRightMargin(0.05);
  EdepZ_distr->Draw("HIST");

  // Pad 3 (Energy distribution in the XY plane)
  C1->cd(3);
  gPad->SetLeftMargin(0.15);
  gPad->SetRightMargin(0.20); 
  EdepXY_distr->Draw("COLZ");

  // Pad 4 (Energy distribution in the ZY plane)
  C1->cd(4);
  gPad->SetLeftMargin(0.15);
  gPad->SetRightMargin(0.20);
  EdepZY_distr->Draw("COLZ");

  // Update canvas and save output
  C1->Update();
  C1->Print(outFileName);
}

// Function to apply uniform decorations to histograms
void DecorateHistogram(TH1 *hist, const HistogramDecoration &decoration)
{
  // Apply line width and color for 1D histograms
  if (decoration.lineWidth > 0)
  {
    hist->SetLineWidth(decoration.lineWidth);
  }

  if (decoration.lineColor > 0)
  {
    hist->SetLineColor(decoration.lineColor);
  }

  // Set axis ranges if specified
  if (decoration.xRangeMax > decoration.xRangeMin)
  {
    hist->GetXaxis()->SetRangeUser(decoration.xRangeMin,
                                   decoration.xRangeMax);
  }

  if (decoration.yRangeMax > decoration.yRangeMin)
  {
    hist->GetYaxis()->SetRangeUser(decoration.yRangeMin,
                                   decoration.yRangeMax);
  }

  // Set axis titles
  hist->GetXaxis()->SetTitle(decoration.xTitle);
  hist->GetYaxis()->SetTitle(decoration.yTitle);

  if (decoration.zTitle)
  {
    hist->GetZaxis()->SetTitle(decoration.zTitle);
  }

  // Center axis titles
  hist->GetXaxis()->CenterTitle();
  hist->GetYaxis()->CenterTitle();

  if (decoration.zTitle)
  {
    hist->GetZaxis()->CenterTitle();
  }

  // Set title and label sizes
  hist->GetXaxis()->SetTitleOffset(0.9);
  hist->GetYaxis()->SetTitleOffset(1.5);
  hist->GetXaxis()->SetLabelSize(0.04);
  hist->GetYaxis()->SetLabelSize(0.04);
  hist->GetXaxis()->SetTitleSize(0.05);
  hist->GetYaxis()->SetTitleSize(0.05);

  if (decoration.zTitle)
  {
    hist->GetZaxis()->SetTitleSize(0.05);
    hist->GetZaxis()->SetTitleOffset(1.3);
  }
}

void PrintProgressBar(const int progress, const int total, const int barWidth) 
{
  const float percentage = (float)progress / total;
  const int pos = barWidth * percentage;

  std::cout << "[";

  for (int i = 0; i < barWidth; ++i) 
  {
    if (i < pos)
    {
      std::cout << "=";
    }

    else if (i == pos)
    {
      std::cout << ">";
    }

    else 
    {
      std::cout << " ";
    }
  }
  
  std::cout << "] " << int(percentage * 100.) << "%\r";
  std::cout.flush();
}
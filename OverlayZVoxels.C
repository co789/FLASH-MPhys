void OverlayZVoxels() {
    // Open the ROOT file
    TFile *f = TFile::Open("out.root");
    if (!f || f->IsZombie()) {
        std::cerr << "Cannot open file!" << std::endl;
        return;
    }

    // Settings: adjust these as needed
    int z_min = 25; // First z voxel to include
    int z_max = 35; // Last z voxel to include
    int color_offset = 1; // ROOT color index offset

    // Create a canvas
    TCanvas *c = new TCanvas("c", "Overlay Z Voxels", 800, 600);

    // Create a legend
    TLegend *leg = new TLegend(0.7, 0.7, 0.9, 0.9);

    // Loop over z voxels and overlay histograms
    bool first = true;
    for (int z = z_min; z <= z_max; ++z) {
        TString hname = Form("hTimeVsEnergy_Y_-1_Z%d", z);
        TH1 *h = (TH1*)f->Get(hname);
        if (!h) {
            std::cout << "Histogram " << hname << " not found, skipping." << std::endl;
            continue;
        }
        h->SetLineColor(color_offset + (z - z_min));
        h->SetLineWidth(2);
        if (first) {
            h->Draw("hist");
            first = false;
        } else {
            h->Draw("hist same");
        }
        leg->AddEntry(h, Form("Z = %d", z), "l");
    }

    leg->Draw();
    c->BuildLegend();
    c->SetLogy(); // Optional: log scale for better visibility

    // Save the canvas as a PNG file
    c->SaveAs("OverlayZVoxels.png");
}

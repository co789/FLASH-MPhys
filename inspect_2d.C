{
  TFile f("histograms.root");
  TH2D *h = (TH2D*)f.Get("EdepTime_distr");
  if (!h) { std::cout<<"EdepTime_distr not found in histograms.root\n"; return; }
  std::cout<<"EdepTime_distr: xRange=["<<h->GetXaxis()->GetXmin()<<","<<h->GetXaxis()->GetXmax()<<"] yRange=["<<h->GetYaxis()->GetXmin()<<","<<h->GetYaxis()->GetXmax()<<"] bins=["<<h->GetNbinsX()<<","<<h->GetNbinsY()<<"]\n";
}

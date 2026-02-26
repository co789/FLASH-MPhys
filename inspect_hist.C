{
  TFile f("histograms.root");
  TH1D *h = (TH1D*)f.Get("TotalE_vs_Time");
  if (!h) { std::cout<<"TotalE_vs_Time not found in histograms.root\n"; return; }
  std::cout<<"Entries="<<h->GetEntries()<<" Integral="<<h->Integral()<<"\n";
  int first=-1,last=-1;
  for (int i=1;i<=h->GetNbinsX(); ++i) {
    if (h->GetBinContent(i) > 0) { if (first==-1) first=i; last=i; }
  }
  if (first!=-1) std::cout<<"Non-zero bins: ["<<h->GetBinLowEdge(first)<<","<<h->GetBinLowEdge(last+1)<<"]\n";
  else std::cout<<"All bins zero\n";
}

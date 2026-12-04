#include "jet_candidate.h"

jet_candidate::jet_candidate(float pt_in, float eta_in, float phi_in, float E_in, float btag_in, TString year, int flavor_in, int ind_in, int NtopObj_in, int Nsub_in, int Nbsub_in, float mass_in, float toptag_in, float Wtag_in){
  pt_ = pt_in;
  eta_ = eta_in;
  phi_ = phi_in;
  btagM_ = isbM(btag_in,year);
  btagL_ = isbL(btag_in,year);
  btag_in_ = btag_in;
  toptag_in_=toptag_in;
//  toptag_ = istop(toptag_in,year, mass_in);
  Wtag_ = isW(Wtag_in,year);
  p4_.SetPtEtaPhiM(pt_, eta_, phi_, mass_in) ;
  flavor_ = flavor_in;
  indice_ = ind_in;
  NtopObj_ = NtopObj_in;
  Nsub_ = Nsub_in;
  Nbsub_ = Nbsub_in;
  mass_ = mass_in;
  lepFlavor_=-1;
  lepIndex_=-1;
  selectedLepIndex_=-1;
  bIndex_=-1;
  selectedBIndex_=-1;
}


int jet_candidate::isbM(float btag_in , TString year) const{
  int R = 0;
  if (year == "2016" && btag_in > 0.6321) R=1;
  if (year == "2017" && btag_in > 0.4941) R=1;
  if (year == "2018" && btag_in > 0.1272) R=1;
  if (year == "2024" && btag_in > 0.1272) R=1;  
  return R;
}

int jet_candidate::isbL(float btag_in , TString year) const{
  int R = 0;
  if (year == "2016" && btag_in > 0.6321) R=1;
  if (year == "2017" && btag_in > 0.4941) R=1;
  if (year == "2018" && btag_in > 0.1272) R=1;
  if (year == "2024" && btag_in > 0.0246) R=1;
  return R;
}

int jet_candidate::istop(float t, TString year) const{
  float topTagWP=0;
  if(lepFlavor_==1) topTagWP=0.85;
  if(lepFlavor_==10) topTagWP=0.86;
  int R = 0;
  if (t > topTagWP) R=1;
  return R;
}

int jet_candidate::isW(float Wtag_in , TString year) const{
  int R = 0;
  if (year == "2016" && Wtag_in > 0.918) R=1;
  if (year == "2017" && Wtag_in > 0.475) R=1;
  if (year == "2018" && Wtag_in > 0.918) R=1;
  return R;
}

jet_candidate::~jet_candidate(){}





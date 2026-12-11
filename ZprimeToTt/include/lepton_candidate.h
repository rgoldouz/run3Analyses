#ifndef MY_lepton_candidate
#define MY_lepton_candidate

#include<cmath>
#include<string>
#include<iostream>
#include<vector>
#include<complex>
#include <TLorentzVector.h>

using namespace std;
//using namespace math;
class lepton_candidate {
  
public:
  lepton_candidate(float pt_in, float eta_in, float phi_in, int charge_in, int ind_in, int lep_in , int pdgid, bool iso2d);
  virtual ~lepton_candidate();
  float pt_;
  float eta_;
  float phi_;
  int charge_;
  int indice_;
  int lep_;
  int pdgid_;
  bool iso2d_;
  TLorentzVector p4_;


private:
  
};

#endif


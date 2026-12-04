#ifndef MY_jet_candidate
#define MY_jet_candidate

#include<cmath>
#include<string>
#include<iostream>
#include<vector>
#include<complex>
#include <TLorentzVector.h>
#include "TString.h"

using namespace std;
//using namespace math;
class jet_candidate {

public:
  jet_candidate(float, float, float, float, float, TString, int ,int,int,int,int,float,float,float);
  ~jet_candidate();
  float pt_;
  float eta_;
  float phi_;
  int flavor_;
  int indice_;
  int btagM_;
  int btagL_;
  int toptag_;
  float toptag_in_;
  float btag_in_;
  int Wtag_;
  int NtopObj_;
  int Nsub_;
  int Nbsub_;
  int isbM(float, TString) const;
  int isbL(float, TString) const;
  int istop(float, TString) const;
  int isW(float, TString) const;
  TLorentzVector p4_;
  float mass_;
  int lepFlavor_;
  int lepIndex_;
  int selectedLepIndex_;
  int bIndex_;
  int selectedBIndex_;
  float topTagBDT_;

private:

};

#endif

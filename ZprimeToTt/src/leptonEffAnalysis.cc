#include "MyAnalysis.h"
#include "TH1F.h"
#include<array> 

//TrigObj_filterBits : Int_t extra bits of associated information:   *
// 15 : 2e (CaloIdL_MW seeded)
// 16 : 2e (CaloIdL_MW unseeded)

//  1 : Iso
// 10 : 1mu (Mu50)
// 11 : 1mu (Mu100)
//
//
constexpr double Z_MASS = 91.1876; // GeV
struct TagProbePair {
    int tagIdx = -1;
    int probeIdx = -1;
    double mass = -1.0;
    bool isValid = false;
};

double blPt[]={20,30, 40, 50, 80, 120, 300, 800};
double blEta[]={-2.5,-2.1,-1.7,-1.2,-0.9,0.0,0.9,1.2,1.7,2.1,2.5};
double blEta2d[]={-2.5,-1.7,-0.9,0,0.9,1.7,2.5};
double blMz[]={70.0, 71.0256, 72.0513, 73.0769, 74.1026, 75.1282, 76.1538, 77.1795, 78.2051, 79.2308,80.2564, 81.2821, 82.3077, 83.3333, 84.3590, 85.3846, 86.4103, 87.4359, 88.4615, 89.4872,90.5128, 91.5385, 92.5641, 93.5897, 94.6154, 95.6410, 96.6667, 97.6923, 98.7179, 99.7436,100.7692, 101.7949, 102.8205, 103.8462, 104.8718, 105.8974, 106.9231, 107.9487, 108.9744, 110.0};
const std::map<TString, std::tuple<int, int, const double*>> MyAnalysis::varsleptonEff =
{
 {"leptonEffPt",                     {0,       sizeof(blPt)/sizeof(double) - 1, blPt}},
 {"leptonEffEta",                    {1,       sizeof(blEta)/sizeof(double) - 1, blEta}},
 {"leptonEffMll",                    {2,       sizeof(blMz)/sizeof(double) - 1, blMz}},
};

const std::map<TString, std::tuple<int, int, const double*,int, const double*>> MyAnalysis::vars2DleptonEff =
{
 {"leptonEffPtEta",                     {0,       sizeof(blPt)/sizeof(double) - 1, blPt,sizeof(blEta2d)/sizeof(double) - 1, blEta2d}},
 }; 

void MyAnalysis::leptonEffAnalysis_init(){
  cout<<"Start initiating lepton efficiency Histograms"<<endl;
  std::stringstream name;

  HistsleptonEff.resize(leptonEffType.size());
  for (int i=0;i<leptonEffType.size();++i){
    HistsleptonEff[i].resize(varsleptonEff.size());
  }

  for (int i=0;i<leptonEffType.size();++i){
    for( auto it = varsleptonEff.cbegin() ; it != varsleptonEff.cend() ; ++it ){
          name<<leptonEffType[i]<<"_"<<it->first;
          h_testNormal = new TH1F((name.str()).c_str(),(name.str()).c_str(),std::get<1>(it->second), std::get<2>(it->second));
          h_testNormal->SetDirectory(0);
          h_testNormal->StatOverflows(kTRUE);
         // h_test->Sumw2(kTRUE);
          HistsleptonEff[i][std::get<0>(it->second)] = h_testNormal;
          name.str("");
    }
  }

  Hists2DleptonEff.resize(leptonEffType.size());
  for (int i=0;i<leptonEffType.size();++i){
    Hists2DleptonEff[i].resize(vars2DleptonEff.size());
  }

  for (int i=0;i<leptonEffType.size();++i){
    for( auto it = vars2DleptonEff.cbegin() ; it != vars2DleptonEff.cend() ; ++it ){
          name<<leptonEffType[i]<<"_"<<it->first;
          h_testNormal2D = new TH2F((name.str()).c_str(),(name.str()).c_str(),std::get<1>(it->second), std::get<2>(it->second),std::get<3>(it->second), std::get<4>(it->second));
          h_testNormal2D->SetDirectory(0);
          h_testNormal2D->StatOverflows(kTRUE);
         // h_test->Sumw2(kTRUE);
          Hists2DleptonEff[i][std::get<0>(it->second)] = h_testNormal2D;
          name.str("");
    }
  }  
  cout<<"End initiating lepton efficiency Histograms"<<endl;
}  


void MyAnalysis::leptonEffAnalysis_end(){
  for (int i=0;i<leptonEffType.size();++i){
    for (int l=0;l<varsleptonEff.size();++l){
      HistsleptonEff[i][l]  ->Write("",TObject::kOverwrite);
      delete HistsleptonEff[i][l];
    }
  }
  HistsleptonEff.clear();
  HistsleptonEff.shrink_to_fit();

  for (int i=0;i<leptonEffType.size();++i){
    for (int l=0;l<vars2DleptonEff.size();++l){
      Hists2DleptonEff[i][l]  ->Write("",TObject::kOverwrite);
      delete Hists2DleptonEff[i][l];
    }
  }
  Hists2DleptonEff.clear();
  Hists2DleptonEff.shrink_to_fit();  
}


bool MyAnalysis::leptonEffAnalysis_isTagMu(int l){
  if(Muon_pt[l] <26 || abs(Muon_eta[l])>2.4 || !Muon_tightId[l]) return false;
  int ProbeMatchedTO=-1;
  for(int j=0;j<nTrigObj;j++){
    if (abs(TrigObj_id[j])  != 13 ) continue;
    float tag_objDR=dR(Muon_eta[l],  Muon_phi[l], TrigObj_eta[j], TrigObj_phi[j]);
    if(tag_objDR<0.1) ProbeMatchedTO=j ;
  }
  if(ProbeMatchedTO<0) return false;
  if(TrigObj_l1pt[ProbeMatchedTO]<24) return false;
  if(abs(TrigObj_id[ProbeMatchedTO])==13  && ((TrigObj_filterBits[ProbeMatchedTO] >> 1) & 1)) return true;
  return false;
}

bool MyAnalysis::leptonEffAnalysis_isTagEle(int l){
  if(Electron_pt_corr[l] <32 || abs(Electron_eta[l])>1.44 || Electron_cutBased[l]<4) return 0;
  int ProbeMatchedTO=-1;
  for(int j=0;j<nTrigObj;j++){
    if (abs(TrigObj_id[j])  != 11 ) continue;
    float tag_objDR=dR(Electron_eta[l],  Electron_phi[l], TrigObj_eta[j], TrigObj_phi[j]);
    if(tag_objDR<0.1) ProbeMatchedTO=j ;
  }
  if(ProbeMatchedTO<0) return false;
  if(TrigObj_l1pt[ProbeMatchedTO]<32) return false;
  if(abs(TrigObj_id[ProbeMatchedTO])==11  && ((TrigObj_filterBits[ProbeMatchedTO] >> 1) & 1)) return true;
  return false;
}


void MyAnalysis::leptonEffAnalysis_analysis(float weight){

// First apply the single lepton trigger
  bool triggerPass=false;
  bool triggerPassEE = false;
  bool triggerPassMu = false;
  if(data == "mc" && year == "2024"){
    if(HLT_IsoMu24 || HLT_Ele30_WPTight_Gsf) triggerPass =true;
  }
  if(data == "data"){
    if(year == "2024"){
      triggerPassMu = (HLT_IsoMu24);
      triggerPassEE = (HLT_Ele30_WPTight_Gsf);
      if(dataset=="Muon"){
        if (triggerPassMu) triggerPass=true;
      }
      if(dataset=="EGamma"){
        if (!triggerPassMu && triggerPassEE) triggerPass=true;
      }
    }
  }
  if(!triggerPass) return;

   TagProbePair bestPairEle;
   double minMassDiffEle = std::numeric_limits<double>::max();
   double massDiff;    
   for (unsigned int i = 0; i < nElectron; ++i) {
     // --- Tag Requirements ---
     if (!leptonEffAnalysis_isTagEle(i)) continue;
     for (unsigned int j = 0; j < nElectron; ++j) {
       if (i == j) continue; // Tag and probe must be distinct objects
       // --- Probe Requirements ---
       // Loose baseline acceptance
       if (Electron_pt_corr[j] <= 30.0 || std::abs(Electron_eta[j]) >= 2.5) continue;
       // Opposite charge selection
       if (Electron_charge[i] * Electron_charge[j] >= 0) continue;
       // --- Pair Invariant Mass ---
       TLorentzVector tag, probe;
       tag.SetPtEtaPhiM(Electron_pt_corr[i], Electron_eta[i], Electron_phi[i], Electron_mass[i]);
       probe.SetPtEtaPhiM(Electron_pt_corr[j], Electron_eta[j], Electron_phi[j], Electron_mass[j]);
       double pairMass = (tag + probe).M();
       // Z-mass window check (60 - 120 GeV)
       if (pairMass < 76.0 || pairMass > 115.0) continue;
       // Select pair closest to the Z pole mass
       massDiff = std::abs(pairMass - Z_MASS);
       if (massDiff < minMassDiffEle) {
         minMassDiffEle = massDiff;
         bestPairEle.tagIdx = i;
         bestPairEle.probeIdx = j;
         bestPairEle.mass = pairMass;
         bestPairEle.isValid = true;
       }
     }
   }
    
    // =========================================================================
    // 2. Muon Tag & Probe Selection
    // =========================================================================
    TagProbePair bestPairMu;
    double minMassDiffMu = std::numeric_limits<double>::max();
    for (unsigned int i = 0; i < nMuon; ++i) {
      if (!leptonEffAnalysis_isTagMu(i)) continue;
      for (unsigned int j = 0; j < nMuon; ++j) {
        if (i == j) continue; // Tag and probe must be distinct objects
        // Loose baseline acceptance
        if (Muon_pt[j] <= 30.0 || std::abs(Muon_eta[j]) >= 2.4) continue;
        // Opposite charge selection
        if (Muon_charge[i] * Muon_charge[j] >= 0) continue;
        // --- Pair Invariant Mass ---
        TLorentzVector tag, probe;
        tag.SetPtEtaPhiM(Muon_pt[i], Muon_eta[i], Muon_phi[i], Muon_mass[i]);
        probe.SetPtEtaPhiM(Muon_pt[j], Muon_eta[j], Muon_phi[j], Muon_mass[j]);
        double pairMass = (tag + probe).M();
        // Z-mass window check (60 - 120 GeV)
        if (pairMass < 76.0 || pairMass > 115.0) continue;
        // Select pair closest to the Z pole mass
        massDiff = std::abs(pairMass - Z_MASS);
        if (massDiff < minMassDiffMu) {
          minMassDiffMu = massDiff;
          bestPairMu.tagIdx = i;
          bestPairMu.probeIdx = j;
          bestPairMu.mass = pairMass;
          bestPairMu.isValid = true;
        }
      }
    }
   float wgt=weight;
   unsigned int p;
   int ProbeMatchedTO=-1;
   if(bestPairEle.isValid){
     p=bestPairEle.probeIdx;
     for(int j=0;j<nTrigObj;j++){
       if (abs(TrigObj_id[j])  != 11 ) continue;
       float tag_objDR=dR(Electron_eta[p],  Electron_phi[p], TrigObj_eta[j], TrigObj_phi[j]);
       if(tag_objDR<0.1) ProbeMatchedTO=j ;
     }

     bool pass2dIso = false;
     bool jetlepfail = false;

     TLorentzVector p4_lep;
     p4_lep.SetPtEtaPhiM(Electron_pt_corr[p], Electron_eta[p], Electron_phi[p], Electron_mass[p]);

     for (int k = 0; k < nJet; ++k) {
       if (std::fabs(Jet_eta[k]) >= 2.4 || !passAK4PuppiJetID(Jet_neHEF[k],Jet_neEmEF[k],Jet_nConstituents[k],Jet_chHEF[k],Jet_chMultiplicity[k],Jet_muEF[k],Jet_chEmEF[k])) continue;

       TLorentzVector p4_jet;
       p4_jet.SetPtEtaPhiM(Jet_pt_corr[k], Jet_eta[k], Jet_phi[k], Jet_mass[k]);

       if (p4_lep.DeltaR(p4_jet) < 0.4) {
         // Subtract the lepton itself so an isolated lepton's own PF jet is ignored
         if (p4_jet.E() <= p4_lep.E()) continue;
         p4_jet -= p4_lep;
         if (p4_jet.Pt() > 15.0) {
           jetlepfail = true;
         }
       }
     }

     if (Electron_jetPtRelv2[p] > 25.0 || !jetlepfail) {
       pass2dIso = true;
     }
     bool triggerPassSingle  = (((TrigObj_filterBits[ProbeMatchedTO] >> 1) & 1) || ((TrigObj_filterBits[ProbeMatchedTO] >> 12) & 1));
     bool triggerPassUnSeeded  = (((TrigObj_filterBits[ProbeMatchedTO] >> 1) & 1) || ((TrigObj_filterBits[ProbeMatchedTO] >> 16) & 1) || ((TrigObj_filterBits[ProbeMatchedTO] >> 12) & 1));
     bool triggerPassSeeded  = (((TrigObj_filterBits[ProbeMatchedTO] >> 1) & 1) || ((TrigObj_filterBits[ProbeMatchedTO] >> 15) & 1) || ((TrigObj_filterBits[ProbeMatchedTO] >> 12) & 1));
     ///electron trigger scale factor
     if(Electron_mvaNoIso_WP90[p]){
       HistsleptonEff[getVecPos(leptonEffType,"ele_triggerSeeded_den")][vInd(varsleptonEff,"leptonEffPt")]->Fill(Electron_pt_corr[p], wgt);
       HistsleptonEff[getVecPos(leptonEffType,"ele_triggerSeeded_den")][vInd(varsleptonEff,"leptonEffEta")]->Fill(Electron_eta[p], wgt);
       HistsleptonEff[getVecPos(leptonEffType,"ele_triggerSeeded_den")][vInd(varsleptonEff,"leptonEffMll")]->Fill(bestPairEle.mass, wgt);
       HistsleptonEff[getVecPos(leptonEffType,"ele_triggerUnseeded_den")][vInd(varsleptonEff,"leptonEffPt")]->Fill(Electron_pt_corr[p], wgt);
       HistsleptonEff[getVecPos(leptonEffType,"ele_triggerUnseeded_den")][vInd(varsleptonEff,"leptonEffEta")]->Fill(Electron_eta[p], wgt);
       HistsleptonEff[getVecPos(leptonEffType,"ele_triggerUnseeded_den")][vInd(varsleptonEff,"leptonEffMll")]->Fill(bestPairEle.mass, wgt);
       HistsleptonEff[getVecPos(leptonEffType,"ele_triggerSingle_den")][vInd(varsleptonEff,"leptonEffPt")]->Fill(Electron_pt_corr[p], wgt);
       HistsleptonEff[getVecPos(leptonEffType,"ele_triggerSingle_den")][vInd(varsleptonEff,"leptonEffEta")]->Fill(Electron_eta[p], wgt);
       HistsleptonEff[getVecPos(leptonEffType,"ele_triggerSingle_den")][vInd(varsleptonEff,"leptonEffMll")]->Fill(bestPairEle.mass, wgt);
       Hists2DleptonEff[getVecPos(leptonEffType,"ele_triggerSeeded_den")][0]->Fill(Electron_pt_corr[p], Electron_eta[p], wgt);
       Hists2DleptonEff[getVecPos(leptonEffType,"ele_triggerUnseeded_den")][0]->Fill(Electron_pt_corr[p], Electron_eta[p], wgt);	 
       Hists2DleptonEff[getVecPos(leptonEffType,"ele_triggerSingle_den")][0]->Fill(Electron_pt_corr[p], Electron_eta[p], wgt);

       if(ProbeMatchedTO>=0 && triggerPassSeeded){
         HistsleptonEff[getVecPos(leptonEffType,"ele_triggerSeeded_num")][vInd(varsleptonEff,"leptonEffPt")]->Fill(Electron_pt_corr[p], wgt);
         HistsleptonEff[getVecPos(leptonEffType,"ele_triggerSeeded_num")][vInd(varsleptonEff,"leptonEffEta")]->Fill(Electron_eta[p], wgt);
         HistsleptonEff[getVecPos(leptonEffType,"ele_triggerSeeded_num")][vInd(varsleptonEff,"leptonEffMll")]->Fill(bestPairEle.mass, wgt);	     
         Hists2DleptonEff[getVecPos(leptonEffType,"ele_triggerSeeded_num")][0]->Fill(Electron_pt_corr[p], Electron_eta[p], wgt);
       }
       if(ProbeMatchedTO>=0 && triggerPassUnSeeded){
         HistsleptonEff[getVecPos(leptonEffType,"ele_triggerUnseeded_num")][vInd(varsleptonEff,"leptonEffPt")]->Fill(Electron_pt_corr[p], wgt);
         HistsleptonEff[getVecPos(leptonEffType,"ele_triggerUnseeded_num")][vInd(varsleptonEff,"leptonEffEta")]->Fill(Electron_eta[p], wgt);
         HistsleptonEff[getVecPos(leptonEffType,"ele_triggerUnseeded_num")][vInd(varsleptonEff,"leptonEffMll")]->Fill(bestPairEle.mass, wgt);
         Hists2DleptonEff[getVecPos(leptonEffType,"ele_triggerUnseeded_num")][0]->Fill(Electron_pt_corr[p],Electron_eta[p], wgt);
       }
       if(ProbeMatchedTO>=0 && triggerPassSingle){
         HistsleptonEff[getVecPos(leptonEffType,"ele_triggerSingle_num")][vInd(varsleptonEff,"leptonEffPt")]->Fill(Electron_pt_corr[p], wgt);
         HistsleptonEff[getVecPos(leptonEffType,"ele_triggerSingle_num")][vInd(varsleptonEff,"leptonEffEta")]->Fill(Electron_eta[p], wgt);
         HistsleptonEff[getVecPos(leptonEffType,"ele_triggerSingle_num")][vInd(varsleptonEff,"leptonEffMll")]->Fill(bestPairEle.mass, wgt);
         Hists2DleptonEff[getVecPos(leptonEffType,"ele_triggerSingle_num")][0]->Fill(Electron_pt_corr[p],Electron_eta[p], wgt);
       }
     }   

     if(Electron_mvaNoIso_WP90[p] && ProbeMatchedTO>=0 && triggerPassUnSeeded){
       HistsleptonEff[getVecPos(leptonEffType,"ele_iso_den")][vInd(varsleptonEff,"leptonEffPt")]->Fill(Electron_pt_corr[p], wgt);
       HistsleptonEff[getVecPos(leptonEffType,"ele_iso_den")][vInd(varsleptonEff,"leptonEffEta")]->Fill(Electron_eta[p], wgt);
       HistsleptonEff[getVecPos(leptonEffType,"ele_iso_den")][vInd(varsleptonEff,"leptonEffMll")]->Fill(bestPairEle.mass, wgt);
       Hists2DleptonEff[getVecPos(leptonEffType,"ele_iso_den")][0]->Fill(Electron_pt_corr[p], Electron_eta[p], wgt);

       if(pass2dIso){
         HistsleptonEff[getVecPos(leptonEffType,"ele_iso_num")][vInd(varsleptonEff,"leptonEffPt")]->Fill(Electron_pt_corr[p], wgt);
         HistsleptonEff[getVecPos(leptonEffType,"ele_iso_num")][vInd(varsleptonEff,"leptonEffEta")]->Fill(Electron_eta[p], wgt);
         HistsleptonEff[getVecPos(leptonEffType,"ele_iso_num")][vInd(varsleptonEff,"leptonEffMll")]->Fill(bestPairEle.mass, wgt);
         Hists2DleptonEff[getVecPos(leptonEffType,"ele_iso_num")][0]->Fill(Electron_pt_corr[p],Electron_eta[p], wgt);
       }
     }       
   }

   if(bestPairMu.isValid){
     p=bestPairMu.probeIdx;
     ProbeMatchedTO=-1;
     for(int j=0;j<nTrigObj;j++){
       if (abs(TrigObj_id[j])  != 13 ) continue;
       float tag_objDR=dR(Muon_eta[p],  Muon_phi[p], TrigObj_eta[j], TrigObj_phi[j]);
       if(tag_objDR<0.1) ProbeMatchedTO=j ;
     }
     bool pass2dIso = false;
     bool jetlepfail = false;
 
     TLorentzVector p4_lep;
     p4_lep.SetPtEtaPhiM(Muon_pt[p], Muon_eta[p], Muon_phi[p], Muon_mass[p]);
 
     for (int k = 0; k < nJet; ++k) {
       if (std::fabs(Jet_eta[k]) >= 2.4 || !passAK4PuppiJetID(Jet_neHEF[k],Jet_neEmEF[k],Jet_nConstituents[k],Jet_chHEF[k],Jet_chMultiplicity[k],Jet_muEF[k],Jet_chEmEF[k])) continue;
 
       TLorentzVector p4_jet;
       p4_jet.SetPtEtaPhiM(Jet_pt_corr[k], Jet_eta[k], Jet_phi[k], Jet_mass[k]);
 
       if (p4_lep.DeltaR(p4_jet) < 0.4) {
         // Subtract the lepton itself so an isolated lepton's own PF jet is ignored
         if (p4_jet.E() <= p4_lep.E()) continue;
         p4_jet -= p4_lep;
         if (p4_jet.Pt() > 15.0) {
           jetlepfail = true;
         }
       }
     }
 
     if (Muon_jetPtRelv2[p] > 25.0 || !jetlepfail) {
       pass2dIso = true;
     }
   
     bool trigger = (((TrigObj_filterBits[ProbeMatchedTO] >> 1) & 1) || ((TrigObj_filterBits[ProbeMatchedTO] >> 10) & 1) || ((TrigObj_filterBits[ProbeMatchedTO] >> 11) & 1)); 
     //muon dxy-dz cut
     if(Muon_highPtId[p]>0){
       HistsleptonEff[getVecPos(leptonEffType,"mu_dxydz_den")][vInd(varsleptonEff,"leptonEffPt")]->Fill(Muon_pt[p], wgt);
       HistsleptonEff[getVecPos(leptonEffType,"mu_dxydz_den")][vInd(varsleptonEff,"leptonEffEta")]->Fill(Muon_eta[p], wgt);
       HistsleptonEff[getVecPos(leptonEffType,"mu_dxydz_den")][vInd(varsleptonEff,"leptonEffMll")]->Fill(bestPairMu.mass, wgt);
       Hists2DleptonEff[getVecPos(leptonEffType,"mu_dxydz_den")][0]->Fill(Muon_pt[p], Muon_eta[p], wgt);
       if(abs(Muon_dxy[p])<0.05 && abs(Muon_dz[p])<0.1){
         HistsleptonEff[getVecPos(leptonEffType,"mu_dxydz_num")][vInd(varsleptonEff,"leptonEffPt")]->Fill(Muon_pt[p], wgt);
         HistsleptonEff[getVecPos(leptonEffType,"mu_dxydz_num")][vInd(varsleptonEff,"leptonEffEta")]->Fill(Muon_eta[p], wgt);
         HistsleptonEff[getVecPos(leptonEffType,"mu_dxydz_num")][vInd(varsleptonEff,"leptonEffMll")]->Fill(bestPairMu.mass, wgt);	  
         Hists2DleptonEff[getVecPos(leptonEffType,"mu_dxydz_num")][0]->Fill(Muon_pt[p], Muon_eta[p], wgt);	 
       }
     }
     //muon trigger SF  
     if(Muon_highPtId[p]>0 && abs(Muon_dxy[p])<0.05 && abs(Muon_dz[p])<0.1){
       HistsleptonEff[getVecPos(leptonEffType,"mu_trigger_den")][vInd(varsleptonEff,"leptonEffPt")]->Fill(Muon_pt[p], wgt);
       HistsleptonEff[getVecPos(leptonEffType,"mu_trigger_den")][vInd(varsleptonEff,"leptonEffEta")]->Fill(Muon_eta[p], wgt);
       HistsleptonEff[getVecPos(leptonEffType,"mu_trigger_den")][vInd(varsleptonEff,"leptonEffMll")]->Fill(bestPairMu.mass, wgt);
       Hists2DleptonEff[getVecPos(leptonEffType,"mu_trigger_den")][0]->Fill(Muon_pt[p], Muon_eta[p], wgt);
       if(ProbeMatchedTO>=0 && trigger){
         HistsleptonEff[getVecPos(leptonEffType,"mu_trigger_num")][vInd(varsleptonEff,"leptonEffPt")]->Fill(Muon_pt[p], wgt);
         HistsleptonEff[getVecPos(leptonEffType,"mu_trigger_num")][vInd(varsleptonEff,"leptonEffEta")]->Fill(Muon_eta[p], wgt);
         HistsleptonEff[getVecPos(leptonEffType,"mu_trigger_num")][vInd(varsleptonEff,"leptonEffMll")]->Fill(bestPairMu.mass, wgt);
	 Hists2DleptonEff[getVecPos(leptonEffType,"mu_trigger_num")][0]->Fill(Muon_pt[p], Muon_eta[p], wgt);
       }	 
     }
     //muon iso
     if(Muon_highPtId[p]>0 && abs(Muon_dxy[p])<0.05 && abs(Muon_dz[p])<0.1 && trigger){
       HistsleptonEff[getVecPos(leptonEffType,"mu_iso_den")][vInd(varsleptonEff,"leptonEffPt")]->Fill(Muon_pt[p], wgt);
       HistsleptonEff[getVecPos(leptonEffType,"mu_iso_den")][vInd(varsleptonEff,"leptonEffEta")]->Fill(Muon_eta[p], wgt);
       HistsleptonEff[getVecPos(leptonEffType,"mu_iso_den")][vInd(varsleptonEff,"leptonEffMll")]->Fill(bestPairMu.mass, wgt);
       Hists2DleptonEff[getVecPos(leptonEffType,"mu_iso_den")][0]->Fill(Muon_pt[p], Muon_eta[p], wgt);
       if(pass2dIso){
         HistsleptonEff[getVecPos(leptonEffType,"mu_iso_num")][vInd(varsleptonEff,"leptonEffPt")]->Fill(Muon_pt[p], wgt);
         HistsleptonEff[getVecPos(leptonEffType,"mu_iso_num")][vInd(varsleptonEff,"leptonEffEta")]->Fill(Muon_eta[p], wgt);
         HistsleptonEff[getVecPos(leptonEffType,"mu_iso_num")][vInd(varsleptonEff,"leptonEffMll")]->Fill(bestPairMu.mass, wgt);
         Hists2DleptonEff[getVecPos(leptonEffType,"mu_iso_num")][0]->Fill(Muon_pt[p], Muon_eta[p], wgt);
       }	 
    }
  }
}  


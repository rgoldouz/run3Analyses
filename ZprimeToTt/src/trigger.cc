#include "MyAnalysis.h"
#include "TH1EFT.h"

bool MyAnalysis::trigger(){

  bool triggerPass=false;
  bool triggerPassEE = false;
  bool triggerPassMu = false;
//trigger MC

    if(data == "mc" && year == "2024"){
      if(HLT_IsoMu24 || HLT_Mu50 || HLT_CascadeMu100 || HLT_HighPtTkMu100 || HLT_Ele30_WPTight_Gsf || HLT_Ele115_CaloIdVT_GsfTrkIdT || HLT_DoubleEle25_CaloIdL_MW) triggerPass =true;
    }

//trigger DATA
    if(data == "data"){
      if(year == "2024"){
        triggerPassMu = (HLT_IsoMu24 || HLT_Mu50 || HLT_CascadeMu100 || HLT_HighPtTkMu100);
        triggerPassEE = (HLT_Ele30_WPTight_Gsf || HLT_Ele115_CaloIdVT_GsfTrkIdT || HLT_DoubleEle25_CaloIdL_MW);
        if(dataset=="Muon"){
          if (triggerPassMu) triggerPass=true;
        }
        if(dataset=="EGamma"){
          if (!triggerPassMu && triggerPassEE) triggerPass=true;
        }
      }
    }
  return triggerPass;  

}

float MyAnalysis::getTriggerSF(
    const lepton_candidate* lep0,
    const lepton_candidate* lep1,
    const TString& uncert
) {
  const int sumFlavour = lep0->lep_ + lep1->lep_;

  if (sumFlavour == 11) {
    const float muEta = (lep0->lep_ == 10) ? lep0->eta_ : lep1->eta_;
    const float muPt = (lep0->lep_ == 10) ? lep0->pt_ : lep1->pt_;

    if(muPt<50){
      return csetMuTriggerExtra->evaluate({muEta,  muPt, "nominal"});
    }	    
    else{
      return scale_factor1D(Sf_muTrigger_H, muEta, uncert);
    }  
  }

  if (sumFlavour == 20) {
    float sf0 = 1; scale_factor1D(Sf_muTrigger_H, lep0->eta_, uncert);
    float sf1 = 1; 
    scale_factor1D(Sf_muTrigger_H, lep1->eta_, uncert);
    if(lep0->pt_<50){
      sf0 = csetMuTriggerExtra->evaluate({lep0->eta_,  lep0->pt_, "nominal"});
    }
    else{
      sf0 = scale_factor1D(Sf_muTrigger_H, lep0->eta_, uncert);
    }
    if(lep1->pt_<50){
      sf1 = csetMuTriggerExtra->evaluate({lep1->eta_,  lep1->pt_, "nominal"});
    }
    else{
      sf1 = scale_factor1D(Sf_muTrigger_H, lep1->eta_, uncert);
    }

    return 1.0f - ((1.0f - sf0) * (1.0f - sf1));
  }

  return 1.0f;
}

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
  float sf0;
  float sf1;

  if (sumFlavour == 2) {
    sf0 = scale_factor(Sf_eleTriggerUnseeded, lep0->pt_, lep0->eta_, "central",false, true);
    sf1 = scale_factor(Sf_eleTriggerUnseeded, lep1->pt_, lep1->eta_, "central",false, true);
  }	  

  if (sumFlavour == 11) {
    if(lep0->lep_ == 10){
      sf0 = scale_factor(Sf_muTrigger, lep0->pt_, lep0->eta_, "central",false, true);
      sf1 = scale_factor(Sf_eleTriggerSingle, lep1->pt_, lep1->eta_, "central",false, true);  	    
    }
    else{
      sf0 = scale_factor(Sf_eleTriggerSingle, lep0->pt_, lep0->eta_, "central",false, true);
      sf1 = scale_factor(Sf_muTrigger, lep1->pt_, lep1->eta_, "central",false, true);
    }      
  }

  if (sumFlavour == 20) {
    sf0 = scale_factor(Sf_muTrigger, lep0->pt_, lep0->eta_, "central",false, true);
    sf1 = scale_factor(Sf_muTrigger, lep1->pt_, lep1->eta_, "central",false, true); 
  }
  return 1.0f - ((1.0f - sf0) * (1.0f - sf1));
}

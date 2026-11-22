#include "MyAnalysis.h"
#include "TH1EFT.h"

bool MyAnalysis::trigger(TString data,TString dataset,string year){

  bool triggerPass=false;
  bool triggerPassEE = false;
  bool triggerPassMu = false;
//trigger MC

    if(data == "mc" && year == "2024"){
      if(HLT_Mu50 || HLT_CascadeMu100 || HLT_HighPtTkMu100 || HLT_DoubleEle25_CaloIdL_MW) triggerPass =true;
    }

//trigger DATA
    if(data == "data"){
      if(year == "2024"){
        triggerPassMu = (HLT_Mu50 || HLT_CascadeMu100 || HLT_HighPtTkMu100);
        triggerPassEE = (HLT_DoubleEle25_CaloIdL_MW);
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
    return scale_factor1D(Sf_muTrigger_H, muEta, uncert);
  }

  if (sumFlavour == 20) {
    const float sf0 = scale_factor1D(Sf_muTrigger_H, lep0->eta_, uncert);
    const float sf1 = scale_factor1D(Sf_muTrigger_H, lep1->eta_, uncert);
    return 1.0f - ((1.0f - sf0) * (1.0f - sf1));
  }

  return 1.0f;
}

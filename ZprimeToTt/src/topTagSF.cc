#include "MyAnalysis.h"
#include "TH1F.h"

struct topTagProbePair {
    int tagLepIdx = -1;
    int probeLepIdx = -1;
    int probeFatJetIdx = -1;
    int probeBJetIdx = -1;
    bool isValid = false;
};

double bTOP_Pt[]={150, 200, 240, 300, 380, 500,1000};
double bTOP_lPt[]={40, 50, 80, 110, 150, 200, 250, 300, 400, 500}; 
double bTOP_PtM[]={0,15,30,45,60,75,90,110,150, 200, 250, 350};
double bTOP_Phi[]={-3.2,-3,-2,-1,0,1,2,3.2};
double bTOP_Eta[]={-3,-2.5,-2,-1.5,-1,-0.5,0,0.5,1,1.5,2,2.5,3};
double bTOP_Prob[]={0.00, 0.10, 0.20, 0.30, 0.40, 0.50, 0.60, 0.70, 0.80, 0.90, 1.00,1.2};
const std::map<TString, std::tuple<int, int, const double*>> MyAnalysis::varsTopTagSF =
{
 {"jetPt",                         {0,       sizeof(bTOP_Pt)/sizeof(double) - 1,   bTOP_Pt}},
 {"jetPhi",                        {1,       sizeof(bTOP_Phi)/sizeof(double) - 1,  bTOP_Phi}},
 {"jetMass",                       {2,       sizeof(bTOP_PtM)/sizeof(double) - 1,  bTOP_PtM}},    
 {"jetEta",                        {3,       sizeof(bTOP_Eta)/sizeof(double) - 1,  bTOP_Eta}},
 {"jetLepFrac",                    {4,       sizeof(bTOP_Prob)/sizeof(double) - 1, bTOP_Prob}},
 {"lepPtOjetPt",                   {5,       sizeof(bTOP_Prob)/sizeof(double) - 1, bTOP_Prob}},
 {"jetTagScore",                   {6,       sizeof(bTOP_Prob)/sizeof(double) - 1, bTOP_Prob}}, 
 {"lepPt",                         {7,       sizeof(bTOP_lPt)/sizeof(double) - 1,  bTOP_lPt}}, 
 {"lepEta",                        {8,       sizeof(bTOP_Eta)/sizeof(double) - 1,  bTOP_Eta}}, 
};

void MyAnalysis::topTagEffAnalysis_init(){
  cout<<"Start initiating top tagging SF module"<<endl;
  std::stringstream name;

  HistsTopTagSF.resize(catTopTagSF.size());
  for (int i=0;i<catTopTagSF.size();++i){
    HistsTopTagSF[i].resize(channelsTopTagSF.size());
    for (int k=0;k<channelsTopTagSF.size();++k){
      HistsTopTagSF[i][k].resize(regionsTopTagSF.size());
      for (int n=0;n<regionsTopTagSF.size();++n){
        HistsTopTagSF[i][k][n].resize(varsTopTagSF.size());
      }
    }
  }

  for (int i=0;i<catTopTagSF.size();++i){
    for (int k=0;k<channelsTopTagSF.size();++k){
      for (int n=0;n<regionsTopTagSF.size();++n){
        for( auto it = varsTopTagSF.cbegin() ; it != varsTopTagSF.cend() ; ++it ){	      
          name<<catTopTagSF[i]<<"_"<<channelsTopTagSF[k]<<"_"<<regionsTopTagSF[n]<<"_"<<it->first;
          h_testNormal = new TH1F((name.str()).c_str(),(name.str()).c_str(),std::get<1>(it->second), std::get<2>(it->second));
          h_testNormal->SetDirectory(0);
          h_testNormal->StatOverflows(kTRUE);
          //h_test->Sumw2(kTRUE);
          HistsTopTagSF[i][k][n][std::get<0>(it->second)] = h_testNormal;
          name.str("");
        }
      }
    }
  }  
  cout<<"End initiating top tagging SF module"<<endl;
}

bool MyAnalysis::topTagEffAnalysis_isTagMu(int l){
  if(Muon_pt[l] <26 || abs(Muon_eta[l])>2.4 || !Muon_tightId[l] || Muon_pfIsoId[l]<2) return false;
  if(Muon_pt[l] > 50) return false;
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

bool MyAnalysis::topTagEffAnalysis_isTagEle(int l){
  if(Electron_pt_corr[l] <32 || abs(Electron_eta[l])>2.5 || !Electron_mvaIso_WP80[l]) return false;
  if (abs(Electron_eta[l])> 1.4442 && abs(Electron_eta[l])< 1.566) return false;
  if(Electron_pt_corr[l]>50) return false;
  int ProbeMatchedTO=-1;
  for(int j=0;j<nTrigObj;j++){
    if (abs(TrigObj_id[j])  != 11 ) continue;
    float tag_objDR=dR(Electron_eta[l],  Electron_phi[l], TrigObj_eta[j], TrigObj_phi[j]);
    if(tag_objDR<0.1) ProbeMatchedTO=j ;
  }
  if(ProbeMatchedTO<0) return false;
  if(TrigObj_l1pt[ProbeMatchedTO]<30) return false;
  if(abs(TrigObj_id[ProbeMatchedTO])==11  && ((TrigObj_filterBits[ProbeMatchedTO] >> 1) & 1)) return true;
  return false;
}

void MyAnalysis::topTagEffAnalysis(float weight){
  std::string yearPrompt=year;
  if (year == "2024"){
    yearPrompt = year + "Prompt";
  }
  else cout<<"Error: year name is not consistant"<<endl;	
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
  if(!triggerPass || vetoMap || !metFilterPass) return;	

  //Top jets with muons
  topTagProbePair topTagEleProbeMu;
  for (unsigned int i = 0; i < nElectron && topTagEleProbeMu.tagLepIdx < 0; ++i) {
    if (!topTagEffAnalysis_isTagEle(i)) continue;	
    for (unsigned int j = 0; j < nMuon; ++j) {
      if (Muon_pt[j] <= 50.0 || std::abs(Muon_eta[j]) >= 2.4) continue;
      if (Muon_highPtId[j]>0 && abs(Muon_dxy[j])<0.005 && abs(Muon_dz[j])<0.01){
        topTagEleProbeMu.tagLepIdx = i;
        topTagEleProbeMu.probeLepIdx = j;
        break;
      }
    }      
  }

  if (topTagEleProbeMu.tagLepIdx >= 0 && topTagEleProbeMu.probeLepIdx >= 0) {
    for(int j=0; j<selectedJets08->size(); j++){ 
      auto* jet = (*selectedJets08)[j];
      if(deltaR(Muon_eta[topTagEleProbeMu.probeLepIdx], Muon_phi[topTagEleProbeMu.probeLepIdx], jet->eta_, jet->phi_) < 0.8){
        topTagEleProbeMu.probeFatJetIdx = j;
        break;
      }
    }
  }

  int nbjet=0;  
  for(int i=0; i<selectedJets->size(); i++){
      if(!(*selectedJets)[i]->btagM_) continue;
      topTagEleProbeMu.probeBJetIdx = i;
      nbjet++;
  }  

  float w=weight;
  if(topTagEleProbeMu.tagLepIdx >= 0 && topTagEleProbeMu.probeLepIdx >= 0 && topTagEleProbeMu.probeFatJetIdx >=0 && topTagEleProbeMu.probeBJetIdx >= 0) topTagEleProbeMu.isValid = true;
  if(topTagEleProbeMu.isValid && nbjet==1){
    float eleHLT = csetEleHLT->evaluate({yearPrompt, "sf", "HLT_SF_Ele30_MVAiso80ID", Electron_eta[topTagEleProbeMu.tagLepIdx],Electron_pt_corr[topTagEleProbeMu.tagLepIdx]});	 
    float eleIDSF = csetEleIdReco->evaluate({yearPrompt, "sf", "wp80iso", Electron_eta[topTagEleProbeMu.tagLepIdx],Electron_pt_corr[topTagEleProbeMu.tagLepIdx]});
    float eleReco = csetEleIdReco->evaluate({yearPrompt, "sf", "Reco20to75", Electron_eta[topTagEleProbeMu.tagLepIdx],Electron_pt_corr[topTagEleProbeMu.tagLepIdx]});    
    float muID = csetMuReco->evaluate({abs(Muon_eta[topTagEleProbeMu.probeLepIdx]),  Muon_pt[topTagEleProbeMu.probeLepIdx], "nominal"}) * csetMuId->evaluate({abs(Muon_eta[topTagEleProbeMu.probeLepIdx]),  Muon_pt[topTagEleProbeMu.probeLepIdx], "nominal"}) * scale_factor1D(Sf_muDxydz_H,Muon_eta[topTagEleProbeMu.probeLepIdx],"central");
    if(data == "mc") w = w*nominalWeights[getVecPos(sys,"pu")]*nominalWeights[getVecPos(sys,"bcTagSfUnCorr")]*eleHLT*eleIDSF*eleReco*muID;  
    auto* J = (*selectedJets08)[topTagEleProbeMu.probeFatJetIdx];	  
    bool lepFromTop = false;
    if(data == "mc") lepFromTop = isFromTop(Muon_genPartIdx[topTagEleProbeMu.probeLepIdx]);
    int genIdx = FatJet_genJetAK8Idx[J->indice_];
    bool isBFlavour = genIdx >= 0 && abs(GenJetAK8_partonFlavour[genIdx]) == 5;
    const bool isPromptB = data == "mc" && isBFlavour && lepFromTop;
    int cat=getVecPos(catTopTagSF,  "lPnonb");
    if(data == "mc" && isBFlavour && J->bIndex_ >= 0 && lepFromTop) cat  = getVecPos(catTopTagSF,  "top");
    if(data == "mc" && isBFlavour && J->bIndex_ <0 && lepFromTop) cat  = getVecPos(catTopTagSF,  "lPb");
    if(data == "mc" && isBFlavour && !lepFromTop) cat  = getVecPos(catTopTagSF,  "nonlPb");
    int ch = getVecPos(channelsTopTagSF, "M2l_em_1b");

    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetPt"),J->pt_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetPhi"),J->phi_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetMass"),J->mass_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetEta"),J->eta_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetLepFrac"),FatJet_chEmEF[J->indice_] + FatJet_muEF[J->indice_],w); 
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"lepPt"),Muon_pt[topTagEleProbeMu.probeLepIdx],w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"lepEta"),Muon_eta[topTagEleProbeMu.probeLepIdx],w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"lepPtOjetPt"),Muon_pt[topTagEleProbeMu.probeLepIdx]/J->pt_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetTagScore"),J->topTagBDT_,w);
    if(J->istop(J->topTagBDT_,year)){
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetPt"),J->pt_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetPhi"),J->phi_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetMass"),J->mass_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetEta"),J->eta_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetLepFrac"),FatJet_chEmEF[J->indice_] + FatJet_muEF[J->indice_],w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"lepPt"),Muon_pt[topTagEleProbeMu.probeLepIdx],w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"lepEta"),Muon_eta[topTagEleProbeMu.probeLepIdx],w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"lepPtOjetPt"),Muon_pt[topTagEleProbeMu.probeLepIdx]/J->pt_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetTagScore"),J->topTagBDT_,w);
    }	  
    if(!J->istop(J->topTagBDT_,year)){
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetPt"),J->pt_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetPhi"),J->phi_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetMass"),J->mass_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetEta"),J->eta_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetLepFrac"),FatJet_chEmEF[J->indice_] + FatJet_muEF[J->indice_],w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"lepPt"),Muon_pt[topTagEleProbeMu.probeLepIdx],w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"lepEta"),Muon_eta[topTagEleProbeMu.probeLepIdx],w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"lepPtOjetPt"),Muon_pt[topTagEleProbeMu.probeLepIdx]/J->pt_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetTagScore"),J->topTagBDT_,w);      
    }
  }  


  //Top jets with electron
  w=weight;
  topTagProbePair topTagMuProbeEle;
  for (unsigned int i = 0; i < nMuon && topTagMuProbeEle.tagLepIdx < 0; ++i) {
    if (!topTagEffAnalysis_isTagMu(i)) continue;
    for (unsigned int j = 0; j < nElectron; ++j) {
      if (Electron_pt_corr[j] <= 50.0 || std::abs(Electron_eta[j]) >= 2.5) continue;
      if (abs(Electron_eta[j])> 1.4442 && abs(Electron_eta[j])< 1.566) continue;
      if (Electron_mvaNoIso_WP90[j]){
        topTagMuProbeEle.tagLepIdx = i;
        topTagMuProbeEle.probeLepIdx = j;
        break;
      }
    }
  }

  if (topTagMuProbeEle.tagLepIdx >= 0 && topTagMuProbeEle.probeLepIdx >= 0) {
    for(int j=0; j<selectedJets08->size(); j++){
      auto* jet = (*selectedJets08)[j];
      if(deltaR(Electron_eta[topTagMuProbeEle.probeLepIdx], Electron_phi[topTagMuProbeEle.probeLepIdx], jet->eta_, jet->phi_) < 0.8){
        topTagMuProbeEle.probeFatJetIdx = j;
        break;
      }
    }
  }

  nbjet=0;
  for(int i=0; i<selectedJets->size(); i++){
      if(!(*selectedJets)[i]->btagM_) continue;
      topTagMuProbeEle.probeBJetIdx = i;
      nbjet++;
  }  

  if(topTagMuProbeEle.tagLepIdx >= 0 && topTagMuProbeEle.probeLepIdx >= 0 && topTagMuProbeEle.probeFatJetIdx >=0 && topTagMuProbeEle.probeBJetIdx >= 0) topTagMuProbeEle.isValid = true;
  if(topTagMuProbeEle.isValid && nbjet==1){
    float eleID = 1;
    if (Electron_pt_corr[topTagMuProbeEle.probeLepIdx]<75) eleID = csetEleIdReco->evaluate({yearPrompt, "sf", "Reco20to75", Electron_eta[topTagMuProbeEle.probeLepIdx],Electron_pt_corr[topTagMuProbeEle.probeLepIdx]}) * csetEleIdReco->evaluate({yearPrompt, "sf", "wp90noiso", Electron_eta[topTagMuProbeEle.probeLepIdx],Electron_pt_corr[topTagMuProbeEle.probeLepIdx]});
    else eleID = csetEleIdReco->evaluate({yearPrompt, "sf", "RecoAbove75", Electron_eta[topTagMuProbeEle.probeLepIdx],Electron_pt_corr[topTagMuProbeEle.probeLepIdx]}) * csetEleIdReco->evaluate({yearPrompt, "sf", "wp90noiso", Electron_eta[topTagMuProbeEle.probeLepIdx],Electron_pt_corr[topTagMuProbeEle.probeLepIdx]});

    float muIDISO=  csetMuIdExtra->evaluate({Muon_eta[topTagMuProbeEle.tagLepIdx],  Muon_pt[topTagMuProbeEle.tagLepIdx], "nominal"}) * csetMuIsoExtra->evaluate({Muon_eta[topTagMuProbeEle.tagLepIdx],  Muon_pt[topTagMuProbeEle.tagLepIdx], "nominal"})*csetMuTriggerExtra->evaluate({Muon_eta[topTagMuProbeEle.tagLepIdx],  Muon_pt[topTagMuProbeEle.tagLepIdx], "nominal"});
    if(data == "mc") w = w*nominalWeights[getVecPos(sys,"pu")]*nominalWeights[getVecPos(sys,"bcTagSfUnCorr")]*eleID*muIDISO;
    auto* J = (*selectedJets08)[topTagMuProbeEle.probeFatJetIdx];
    bool lepFromTop = false;
    if(data == "mc") lepFromTop = isFromTop(Electron_genPartIdx[topTagMuProbeEle.probeLepIdx]);
    int genIdx = FatJet_genJetAK8Idx[J->indice_];
    bool isBFlavour = genIdx >= 0 && abs(GenJetAK8_partonFlavour[genIdx]) == 5;
    const bool isPromptB = data == "mc" && isBFlavour && lepFromTop;
    int cat=getVecPos(catTopTagSF,  "lPnonb");
    if(data == "mc" && isBFlavour && J->bIndex_ >= 0 && lepFromTop) cat  = getVecPos(catTopTagSF,  "top");
    if(data == "mc" && isBFlavour && J->bIndex_ <0 && lepFromTop) cat  = getVecPos(catTopTagSF,  "lPb");
    if(data == "mc" && isBFlavour && !lepFromTop) cat  = getVecPos(catTopTagSF,  "nonlPb");
    int ch = getVecPos(channelsTopTagSF, "E2l_em_1b");
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetPt"),J->pt_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetPhi"),J->phi_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetMass"),J->mass_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetEta"),J->eta_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetLepFrac"),FatJet_chEmEF[J->indice_] + FatJet_muEF[J->indice_],w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"lepPt"),Electron_pt_corr[topTagMuProbeEle.probeLepIdx],w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"lepEta"),Electron_eta[topTagMuProbeEle.probeLepIdx],w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"lepPtOjetPt"),Electron_pt_corr[topTagMuProbeEle.probeLepIdx]/J->pt_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetTagScore"),J->topTagBDT_,w);
    if(J->istop(J->topTagBDT_,year)){
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetPt"),J->pt_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetPhi"),J->phi_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetMass"),J->mass_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetEta"),J->eta_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetLepFrac"),FatJet_chEmEF[J->indice_] + FatJet_muEF[J->indice_],w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"lepPt"),Electron_pt_corr[topTagMuProbeEle.probeLepIdx],w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"lepEta"),Electron_eta[topTagMuProbeEle.probeLepIdx],w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"lepPtOjetPt"),Electron_pt_corr[topTagMuProbeEle.probeLepIdx]/J->pt_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetTagScore"),J->topTagBDT_,w);
    }
    if(!J->istop(J->topTagBDT_,year)){
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetPt"),J->pt_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetPhi"),J->phi_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetMass"),J->mass_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetEta"),J->eta_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetLepFrac"),FatJet_chEmEF[J->indice_] + FatJet_muEF[J->indice_],w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"lepPt"),Electron_pt_corr[topTagMuProbeEle.probeLepIdx],w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"lepEta"),Electron_eta[topTagMuProbeEle.probeLepIdx],w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"lepPtOjetPt"),Electron_pt_corr[topTagMuProbeEle.probeLepIdx]/J->pt_,w);
      normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetTagScore"),J->topTagBDT_,w);
    }
  }
}


void MyAnalysis::topTagEffAnalysis_end(){
  for (int i=0;i<catTopTagSF.size();++i){
    for (int k=0;k<channelsTopTagSF.size();++k){
      for (int n=0;n<regionsTopTagSF.size();++n){
        for (int l=0;l<varsTopTagSF.size();++l){	      
        HistsTopTagSF[i][k][n][l]  ->Write("",TObject::kOverwrite);
        delete HistsTopTagSF[i][k][n][l];	
        }
      }
    }
  }
  HistsTopTagSF.clear();
  HistsTopTagSF.shrink_to_fit();
}

void MyAnalysis::normalFillD4HistsTopTagSF(normalD4HistsContainer H4, int v1, int v2, int v3, int v4, float value, float weight){
      H4[v1][v2][v3][v4]->Fill(value, weight);
}

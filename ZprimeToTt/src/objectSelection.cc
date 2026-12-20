#include "MyAnalysis.h"
#include "Utils.h"

void MyAnalysis::objectSelection(){
  std::string yearPrompt=year;
  if (year == "2016preVFP"){
    bTagCutWpL=0.0508;
    bTagCutWpM=0.2598;
  }
  else if (year == "2016postVFP"){
    bTagCutWpL=0.0480;
    bTagCutWpM=0.2489;
  }
  else if (year == "2017"){
    bTagCutWpL=0.0532;
    bTagCutWpM=0.3040;
  }
  else if (year == "2018"){
    bTagCutWpL=0.0490;
    bTagCutWpM=0.2783;
  }
  else if (year == "2024"){	
    yearPrompt = year + "Prompt";	  
    bTagCutWpM=0.1272;
  }  
  else cout<<"Error: year name is not consistant"<<endl;
  for (int n=0;n<sys.size();++n){
    nominalWeights[n] =1;
    sysUpWeights[n] =1;
    sysDownWeights[n] =1;
  }
  float eReco=1;
  float eID1=1;
  float eID2=1;
  float eID3=1;
  float eRecoUp=1;
  float eID1Up=1;
  float eID2Up=1;
  float eID3Up=1;
  float eRecoDown=1;
  float eID1Down=1;
  float eID2Down=1;
  float eID3Down=1;
  float muReco=1;
  float muID1=1;
  float muID2=1;
  float muID3=1;
  float muRecoUp=1;
  float muID1Up=1;
  float muID2Up=1;
  float muID3Up=1;
  float muRecoDown=1;
  float muID1Down=1;
  float muID2Down=1;
  float muID3Down=1;
  float BJetSF=1;
  float CJetSF=1;
  float LJetSF=1;
  float BJetSF_UpCorr=1;
  float CJetSF_UpCorr=1;
  float LJetSF_UpCorr=1;
  float BJetSF_UpUnCorr=1;
  float CJetSF_UpUnCorr=1;
  float LJetSF_UpUnCorr=1;
  float BJetSF_DownCorr=1;
  float CJetSF_DownCorr=1;
  float LJetSF_DownCorr=1;
  float BJetSF_DownUnCorr=1;
  float CJetSF_DownUnCorr=1;
  float LJetSF_DownUnCorr=1;
  float BJetEff=1;
  float CJetEff=1;
  float LJetEff=1;
  double P_bjet_mc=1;
  bool jetlepfail;
  double muPtSFRochester;
  int NtopPartons;
  vetoMap=false;
  TLorentzVector *topObj;
  selectedNonIsoLeptons = new std::vector<lepton_candidate*>();
  selectedIsoLeptons = new std::vector<lepton_candidate*>();
  selectedOldIsoLeptons = new std::vector<lepton_candidate*>();
  selectedLooseLeptons = new std::vector<lepton_candidate*>();
  Z_P = new std::vector<Z_candidate*>();
  Z_FP = new std::vector<Z_candidate*>();
//////////////////////////////////electrons////////////////////////////////////////////////////////////////////////////
  for (int l=0;l<nElectron;l++){
    if (Electron_pt[l]<20) continue;	 
    if(abs(Electron_eta[l]) > 2.5 || (abs(Electron_eta[l])> 1.4442 && (abs(Electron_eta[l])< 1.566))) continue;
//    if(Electron_mvaNoIso_WP90[l] && Electron_miniPFRelIso_all[l] < 0.2 && Electron_pt_corr[l]>30) selectedIsoLeptons->push_back(new lepton_candidate(Electron_pt_corr[l],Electron_eta[l],Electron_phi[l],Electron_charge[l],l,1, Electron_pdgId[l]));
//    jetlepfail = false;
//    for (int k=0;k<nJet;k++){
//      if(abs(Jet_eta[k]) < 2.4 && Jet_pt[k]>15){
//        if(deltaR(Electron_eta[l],Electron_phi[l],Jet_eta[k],Jet_phi[k]) < 0.4 ) jetlepfail=true;
//      }
//    }
//    if(Electron_mvaNoIso_WP90[l] && Electron_pt_corr[l]>50 && (Electron_jetPtRelv2[l] > 15 || !jetlepfail)) selectedOldIsoLeptons->push_back(new lepton_candidate(Electron_pt_corr[l],Electron_eta[l],Electron_phi[l],Electron_charge[l],l,1, Electron_pdgId[l]));
    bool pass2dIso = false;
    bool jetlepfail = false;

    TLorentzVector p4_lep;
    p4_lep.SetPtEtaPhiM(Electron_pt_corr[l], Electron_eta[l], Electron_phi[l], Electron_mass[l]);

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

    if (Electron_jetPtRelv2[l] > 15.0 || !jetlepfail) {
      pass2dIso = true;
    }
    if(Electron_mvaNoIso_WP90[l] && Electron_pt_corr[l]>30) {
      selectedNonIsoLeptons->push_back(new lepton_candidate(Electron_pt_corr[l],Electron_eta[l],Electron_phi[l],Electron_charge[l],l,1, Electron_pdgId[l],pass2dIso));
      if(Electron_pt_corr[l]<75){
        nominalWeights[getVecPos(sys,"eleReco")] = nominalWeights[getVecPos(sys,"eleReco")] * csetEleIdReco->evaluate({yearPrompt, "sf", "Reco20to75", Electron_eta[l],Electron_pt_corr[l]});
        sysUpWeights[getVecPos(sys,"eleReco")] = sysUpWeights[getVecPos(sys,"eleReco")] * csetEleIdReco->evaluate({yearPrompt, "sfup", "Reco20to75", Electron_eta[l],Electron_pt_corr[l]});	
        sysDownWeights[getVecPos(sys,"eleReco")] = sysDownWeights[getVecPos(sys,"eleReco")] * csetEleIdReco->evaluate({yearPrompt, "sfdown", "Reco20to75", Electron_eta[l],Electron_pt_corr[l]});	
      }
      else{
        nominalWeights[getVecPos(sys,"eleReco")] = nominalWeights[getVecPos(sys,"eleReco")] * csetEleIdReco->evaluate({yearPrompt, "sf", "RecoAbove75", Electron_eta[l],Electron_pt_corr[l]});
        sysUpWeights[getVecPos(sys,"eleReco")] = sysUpWeights[getVecPos(sys,"eleReco")] * csetEleIdReco->evaluate({yearPrompt, "sfup", "RecoAbove75", Electron_eta[l],Electron_pt_corr[l]});
        sysDownWeights[getVecPos(sys,"eleReco")] = sysDownWeights[getVecPos(sys,"eleReco")] * csetEleIdReco->evaluate({yearPrompt, "sfdown", "RecoAbove75", Electron_eta[l],Electron_pt_corr[l]});
      }
      nominalWeights[getVecPos(sys,"eleId")] = nominalWeights[getVecPos(sys,"eleId")] * csetEleIdReco->evaluate({yearPrompt, "sf", "wp90noiso", Electron_eta[l],Electron_pt_corr[l]});
      sysUpWeights[getVecPos(sys,"eleId")] = sysUpWeights[getVecPos(sys,"eleId")] * csetEleIdReco->evaluate({yearPrompt, "sfup", "wp90noiso", Electron_eta[l],Electron_pt_corr[l]});
      sysDownWeights[getVecPos(sys,"eleId")] = sysDownWeights[getVecPos(sys,"eleId")] * csetEleIdReco->evaluate({yearPrompt, "sfdown", "wp90noiso", Electron_eta[l],Electron_pt_corr[l]});
    }
  }  

//////////////////////////////////Muon////////////////////////////////////////////////////////////////////////////  
  // Muon selection
  for (int l=0;l<nMuon;l++){
//    if(Muon_pt[l] > 50 && Muon_highPtId[l]>0 && abs(Muon_eta[l])<2.4 && Muon_tkIsoId[l]>=1) selectedIsoLeptons->push_back(new lepton_candidate(Muon_pt[l],Muon_eta[l],Muon_phi[l],Muon_charge[l],l,10, Muon_pdgId[l]));
    bool pass2dIso = false;
    bool jetlepfail = false;
    
    TLorentzVector p4_lep;
    p4_lep.SetPtEtaPhiM(Muon_pt[l], Muon_eta[l], Muon_phi[l], Muon_mass[l]);
    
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
    
    if (Muon_jetPtRelv2[l] > 15.0 || !jetlepfail) {
      pass2dIso = true;
    }

//    if(Muon_pt[l] > 50 && Muon_highPtId[l]>0 && abs(Muon_eta[l])<2.4 && (Muon_jetPtRelv2[l] > 15 || !jetlepfail)) selectedOldIsoLeptons->push_back(new lepton_candidate(Muon_pt[l],Muon_eta[l],Muon_phi[l],Muon_charge[l],l,10, Muon_pdgId[l]));

    // scale factors are only provided for pts>50 GeV
    if(Muon_pt[l] > 50 && Muon_highPtId[l]>0 && abs(Muon_eta[l])<2.4 && abs(Muon_dxy[l])<0.05 && abs(Muon_dz[l])<0.1) {
      selectedNonIsoLeptons->push_back(new lepton_candidate(Muon_pt[l],Muon_eta[l],Muon_phi[l],Muon_charge[l],l,10, Muon_pdgId[l],pass2dIso));
      nominalWeights[getVecPos(sys,"muReco")] = nominalWeights[getVecPos(sys,"muReco")] * csetMuReco->evaluate({abs(Muon_eta[l]),  Muon_pt[l] * cosh(Muon_eta[l]), "nominal"});
      sysUpWeights[getVecPos(sys,"muReco")] = sysUpWeights[getVecPos(sys,"muReco")] * csetMuReco->evaluate({abs(Muon_eta[l]),  Muon_pt[l] * cosh(Muon_eta[l]), "systup"}); 
      sysDownWeights[getVecPos(sys,"muReco")] = sysDownWeights[getVecPos(sys,"muReco")] * csetMuReco->evaluate({abs(Muon_eta[l]), Muon_pt[l] * cosh(Muon_eta[l]), "systdown"});
      nominalWeights[getVecPos(sys,"muId")] = nominalWeights[getVecPos(sys,"muId")] * csetMuId->evaluate({abs(Muon_eta[l]),  Muon_pt[l], "nominal"});// * scale_factor1D(Sf_muDxydz_H,Muon_eta[l],"central");
      sysUpWeights[getVecPos(sys,"muId")] = sysUpWeights[getVecPos(sys,"muId")] * csetMuId->evaluate({abs(Muon_eta[l]),  Muon_pt[l], "systup"});// * scale_factor1D(Sf_muDxydz_H,Muon_eta[l],"central");
      sysDownWeights[getVecPos(sys,"muId")] = sysDownWeights[getVecPos(sys,"muId")] * csetMuId->evaluate({abs(Muon_eta[l]),  Muon_pt[l], "systdown"});// * scale_factor1D(Sf_muDxydz_H,Muon_eta[l],"central");      
    }
    if(Muon_pt[l] > 30 && Muon_pt[l] < 50 && abs(Muon_eta[l])<2.4 && Muon_tightId[l]){
      selectedNonIsoLeptons->push_back(new lepton_candidate(Muon_pt[l],Muon_eta[l],Muon_phi[l],Muon_charge[l],l,10, Muon_pdgId[l],pass2dIso));
      nominalWeights[getVecPos(sys,"muId")] = nominalWeights[getVecPos(sys,"muId")] * csetMuIdExtra->evaluate({Muon_eta[l],  Muon_pt[l], "nominal"});
      sysUpWeights[getVecPos(sys,"muId")] = sysUpWeights[getVecPos(sys,"muId")] * csetMuIdExtra->evaluate({Muon_eta[l],  Muon_pt[l], "systup"});
      sysDownWeights[getVecPos(sys,"muId")] = sysDownWeights[getVecPos(sys,"muId")] * csetMuIdExtra->evaluate({Muon_eta[l],  Muon_pt[l], "systdown"});
    }  
  }
    sort(selectedIsoLeptons->begin(), selectedIsoLeptons->end(), ComparePtLep);
    sort(selectedOldIsoLeptons->begin(), selectedOldIsoLeptons->end(), ComparePtLep);
    sort(selectedNonIsoLeptons->begin(), selectedNonIsoLeptons->end(), ComparePtLep);
//    selectedNonIsoLeptons->insert(selectedNonIsoLeptons->end(), selectedIsoLeptons->begin(), selectedIsoLeptons->end());
//    selectedNonIsoLeptons->insert(selectedNonIsoLeptons->end(), selectedOldIsoLeptons->begin(), selectedOldIsoLeptons->end());
//    sort(selectedNonIsoLeptons->begin(), selectedNonIsoLeptons->end(), ComparePtLep);
//
//////////////////////////////////Ak8 jet////////////////////////////////////////////////////////////////////////////
    topObjects = new std::vector<TLorentzVector*>();
    float rawMass;
    float regressedMass;
    if (data == "mc"){
      for (int l=0;l<nGenPart;l++){
        if(isnan(GenPart_pt[l]) || isinf(GenPart_pt[l]) || GenPart_pt[l]==0) continue;
	if(abs(GenPart_pdgId[l]) != 11 &&   abs(GenPart_pdgId[l]) != 13 &&   abs(GenPart_pdgId[l]) != 15 &&   abs(GenPart_pdgId[l]) != 5  &&   abs(GenPart_pdgId[l]) != 1  &&   abs(GenPart_pdgId[l]) != 2  &&   abs(GenPart_pdgId[l]) != 3  &&   abs(GenPart_pdgId[l]) != 4) continue;
        if(GenPart_genPartIdxMother[l]<0) continue;
        if((abs(GenPart_pdgId[l])<5 || abs(GenPart_pdgId[l]) == 11 ||   abs(GenPart_pdgId[l]) == 13 ||   abs(GenPart_pdgId[l]) == 15) && abs(GenPart_pdgId[GenPart_genPartIdxMother[l]])==24){
          topObj = new TLorentzVector ();
          topObj->SetPtEtaPhiM(GenPart_pt[l], GenPart_eta[l], GenPart_phi[l], GenPart_mass[l]) ;
          topObjects->push_back(topObj);
        }
        if(abs(GenPart_pdgId[l])==5 && abs(GenPart_pdgId[GenPart_genPartIdxMother[l]])==6){
          topObj = new TLorentzVector ();
          topObj->SetPtEtaPhiM(GenPart_pt[l], GenPart_eta[l], GenPart_phi[l], GenPart_mass[l]) ;
          topObjects->push_back(topObj);
        }
      }
    }  

    int nsrc = srcnames.size();
    selectedJets08 = new std::vector<jet_candidate*>();
    JER08sysUp = new std::vector<jet_candidate*>();
    JER08sysDown = new std::vector<jet_candidate*>();
    JESTotal08sysUp = new std::vector<jet_candidate*>();
    JESTotal08sysDown = new std::vector<jet_candidate*>();
    JEC08sysUp = new std::vector<std::vector<jet_candidate*>>(nsrc);
    JEC08sysDown = new std::vector<std::vector<jet_candidate*>>(nsrc);
    selectedJets08All = new std::vector<jet_candidate*>();
    for (int l = 0; l < nFatJet; ++l) {
      // Jet eta and ID
      if (std::abs(FatJet_eta[l]) > 2.4 || !passAK4PuppiJetID(FatJet_neHEF[l], FatJet_neEmEF[l], FatJet_nConstituents[l],FatJet_chHEF[l], FatJet_chMultiplicity[l], FatJet_muEF[l],FatJet_chEmEF[l])) continue;
      if (FatJet_pt_corr[l] > 200. && FatJet_mass[l] > 20.)   selectedJets08All->push_back(new jet_candidate(
          FatJet_pt_corr[l], FatJet_eta[l], FatJet_phi[l], FatJet_mass[l],
          0, year, 0, l, NtopPartons, 2, 0, FatJet_mass[l],
          (FatJet_globalParT3_TopbWev[l] + FatJet_globalParT3_TopbWmv[l]) /
          (FatJet_globalParT3_TopbWev[l] + FatJet_globalParT3_TopbWmv[l] +
           FatJet_globalParT3_QCD[l]),
          0));      
      //only keep jets that have lepton inside      
      jetlepfail=false;	    
      for (int i=0;i<selectedNonIsoLeptons->size();i++){
        if(deltaR((*selectedNonIsoLeptons)[i]->eta_,(*selectedNonIsoLeptons)[i]->phi_,FatJet_eta[l],FatJet_phi[l]) < 0.8 ) jetlepfail=true;
      }
      if(!jetlepfail) continue;	    

      NtopPartons = 0;
      for (const auto& obj : *topObjects)
        if (deltaR(obj->Eta(), obj->Phi(), FatJet_eta[l], FatJet_phi[l]) < 0.8) ++NtopPartons;
    
      rawMass      = FatJet_mass[l] * (1.f - FatJet_rawFactor[l]);
      regressedMass = FatJet_globalParT3_massCorrGeneric[l] * rawMass;
    
      double parTTop = (FatJet_globalParT3_TopbWev[l] + FatJet_globalParT3_TopbWmv[l]) / (FatJet_globalParT3_TopbWev[l] + FatJet_globalParT3_TopbWmv[l] +  FatJet_globalParT3_QCD[l]);
      if ( FatJet_pt_corr[l] > 200. && regressedMass > 20.)
        selectedJets08->push_back(new jet_candidate(FatJet_pt_corr[l], FatJet_eta[l], FatJet_phi[l], regressedMass, 0, year, 0, l, NtopPartons, 2, 0, regressedMass,parTTop,0));

      if (data == "mc") {
        for (int n=0;n<nsrc;++n){
          if (FatJet_pt_jesUp[n][l]>200. && regressedMass > 20.){
            (*JEC08sysUp)[n].push_back(new jet_candidate(FatJet_pt_jesUp[n][l], FatJet_eta[l], FatJet_phi[l], regressedMass, 0, year, 0, l, NtopPartons, 2, 0, regressedMass, parTTop, 0));
          }
          if (FatJet_pt_jesDown[n][l]>200. && regressedMass > 20.){
            (*JEC08sysDown)[n].push_back(new jet_candidate(FatJet_pt_jesDown[n][l], FatJet_eta[l], FatJet_phi[l], regressedMass, 0, year, 0, l, NtopPartons, 2, 0, regressedMass, parTTop, 0));
          }
        }
	if (FatJet_pt_jesTotalUp[l]>200. && regressedMass > 20.){
          JESTotal08sysUp->push_back(new jet_candidate(FatJet_pt_jesTotalUp[l], FatJet_eta[l], FatJet_phi[l], regressedMass, 0, year, 0, l, NtopPartons, 2, 0, regressedMass, parTTop, 0));
        }
        if (FatJet_pt_jesTotalDown[l]>200. && regressedMass > 20.){
          JESTotal08sysDown->push_back(new jet_candidate(FatJet_pt_jesTotalDown[l], FatJet_eta[l], FatJet_phi[l], regressedMass, 0, year, 0, l, NtopPartons, 2, 0, regressedMass, parTTop, 0));
        }
        if (FatJet_pt_jerUp[l]>200. && regressedMass > 20.){
          JER08sysUp->push_back(new jet_candidate(FatJet_pt_jerUp[l], FatJet_eta[l], FatJet_phi[l], regressedMass, 0, year, 0, l, NtopPartons, 2, 0, regressedMass, parTTop, 0));
        }
        if (FatJet_pt_jerDown[l]>200. && regressedMass > 20.){
          JER08sysDown->push_back(new jet_candidate(FatJet_pt_jerDown[l], FatJet_eta[l], FatJet_phi[l], regressedMass, 0, year, 0, l, NtopPartons, 2, 0, regressedMass, parTTop, 0));
        }
      }      
    }

    sort(selectedJets08->begin(), selectedJets08->end(), ComparePtJet);
    sort(JESTotal08sysUp->begin(), JESTotal08sysUp->end(), ComparePtJet);
    sort(JESTotal08sysDown->begin(), JESTotal08sysDown->end(), ComparePtJet);
    sort(JER08sysUp->begin(), JER08sysUp->end(), ComparePtJet);
    sort(JER08sysDown->begin(), JER08sysDown->end(), ComparePtJet);
    for (int n=0;n<nsrc;++n){
      sort((*JEC08sysUp)[n].begin(), (*JEC08sysUp)[n].end(), ComparePtJet);
      sort((*JEC08sysDown)[n].begin(), (*JEC08sysDown)[n].end(), ComparePtJet);
    }

// Helper lambda to assign b-tag/lepton info and optionally evaluate the ONNX top-tagger
  auto assignLepAndBDT = [&](std::vector<jet_candidate*>& jets, bool evalBDT) {
    for (size_t l = 0; l < jets.size(); ++l) {
      auto* jet = jets[l];

      // 1. Assign top b-quark match
      if (jethasTopB(jet->eta_, jet->phi_)) {
        jet->bIndex_ = jet->indice_;
        jet->selectedBIndex_ = l;
      }

      // 2. Assign lepton flavor and index
      for (size_t i = 0; i < selectedNonIsoLeptons->size(); ++i) {
        if (deltaR(jet->eta_, jet->phi_, (*selectedNonIsoLeptons)[i]->eta_, (*selectedNonIsoLeptons)[i]->phi_) < 0.8) {
          jet->lepFlavor_ = (*selectedNonIsoLeptons)[i]->lep_;
          jet->lepIndex_ = (*selectedNonIsoLeptons)[i]->indice_;
          jet->selectedLepIndex_ = i;
          break;
        }
      }

      if (!evalBDT) continue;

      // 3. Calculate ONNX top-tagger score P(ltopPb) per jet (default is zero)
      jet->topTagBDT_ = 0.0;
      if (jet->lepIndex_ < 0) continue;

      globalParT3_QCD_ = FatJet_globalParT3_QCD[jet->indice_];
      int sjIdx1 = FatJet_subJetIdx1[jet->indice_];
      int sjIdx2 = FatJet_subJetIdx2[jet->indice_];
      float sjBtag1 = (sjIdx1 >= 0) ? SubJet_btagUParTAK4B[sjIdx1] : -1.f;
      float sjBtag2 = (sjIdx2 >= 0) ? SubJet_btagUParTAK4B[sjIdx2] : -1.f;
      jetSubJet_btagUParTAK4B_ = std::max(sjBtag1, sjBtag2);

      if (jet->lepFlavor_ == 1) {
        lepPtOjetPt_ = Electron_pt[jet->lepIndex_] / jet->pt_;
        lepIso_ = Electron_miniPFRelIso_all[jet->lepIndex_];
        globalParT3_TopbWlv_ = FatJet_globalParT3_TopbWev[jet->indice_];
        jet->topTagBDT_ = onnxTopTagEle_->evaluate(
            lepPtOjetPt_,
            globalParT3_TopbWlv_,
            globalParT3_QCD_,
            lepIso_,
            jetSubJet_btagUParTAK4B_);
      } else if (jet->lepFlavor_ == 10) {
        lepPtOjetPt_ = Muon_pt[jet->lepIndex_] / jet->pt_;
        lepIso_ = Muon_miniPFRelIso_all[jet->lepIndex_];
        globalParT3_TopbWlv_ = FatJet_globalParT3_TopbWmv[jet->indice_];
        jet->topTagBDT_ = onnxTopTagMu_->evaluate(
            lepPtOjetPt_,
            globalParT3_TopbWlv_,
            globalParT3_QCD_,
            lepIso_,
            jetSubJet_btagUParTAK4B_);
      }
    }
  };

  // Run on nominal and All collections
  assignLepAndBDT(*selectedJets08, true);
  assignLepAndBDT(*selectedJets08All, false);

  // Run on all AK8 systematic collections (MC only)
  if (data == "mc") {
    assignLepAndBDT(*JER08sysUp, true);
    assignLepAndBDT(*JER08sysDown, true);
    assignLepAndBDT(*JESTotal08sysUp, true);
    assignLepAndBDT(*JESTotal08sysDown, true);
    for (int n = 0; n < nsrc; ++n) {
      assignLepAndBDT((*JEC08sysUp)[n], true);
      assignLepAndBDT((*JEC08sysDown)[n], true);
    }
  }
  // Top tag SF
  float tTagEle_eff;
  float topTeleWeightMC=1;
  float topTeleWeightMC1=1;
  float topTeleWeightMC2=1;
  float topTeleWeightMC3=1;
  float topTeleWeightData1Up=1;
  float topTeleWeightData1Down=1;
  float topTeleWeightData2Up=1;
  float topTeleWeightData2Down=1;
  float topTeleWeightData3Up=1;
  float topTeleWeightData3Down=1;

  float tTagMu_eff;
  float topTmuWeightMC1=1;
  float topTmuWeightMC2=1;
  float topTmuWeightMC3=1;
  float topTmuWeightData1Up=1;
  float topTmuWeightData1Down=1;
  float topTmuWeightData2Up=1;
  float topTmuWeightData2Down=1;
  float topTmuWeightData3Up=1;
  float topTmuWeightData3Down=1;

  for (size_t l = 0; l < selectedJets08->size(); ++l) {
    auto *jet = (*selectedJets08)[l];	  
    int genIdx = FatJet_genJetAK8Idx[jet->indice_];
    bool isBFlavour = genIdx >= 0 && abs(GenJetAK8_partonFlavour[genIdx]) == 5;
    bool lepTypeT = false;
    if(jet->lepFlavor_==1) lepTypeT = isFromTop(Electron_genPartIdx[jet->lepIndex_]);     
    if(jet->lepFlavor_==10) lepTypeT = isFromTop(Muon_genPartIdx[jet->lepIndex_]);
    if(lepTypeT  && isBFlavour){
      if(jet->lepFlavor_ == 1){	              
        tTagEle_eff = scale_factor1D(eff_eletopTag, jet->pt_, "central");	    
        if(jet->istop(jet->topTagBDT_, year)){
          if(jet->pt_>=200 && jet->pt_<300) {
            topTeleWeightData1Up *= (1.15*tTagEle_eff);
            topTeleWeightData1Down *= (0.85*tTagEle_eff);	
	    topTeleWeightMC1 *= tTagEle_eff;
	  }  
          if(jet->pt_>=300 && jet->pt_<500){
            topTeleWeightData2Up *= (1.15*tTagEle_eff);
            topTeleWeightData2Down *= (0.85*tTagEle_eff);		   
	    topTeleWeightMC2 *= tTagEle_eff;
	  }  
          if(jet->pt_>=500) {
            topTeleWeightData3Up *= (1.15*tTagEle_eff);
            topTeleWeightData3Down *= (0.85*tTagEle_eff);		   
	    topTeleWeightMC3 *= tTagEle_eff;
	  }  
        }
        else{
          if(jet->pt_>=200 && jet->pt_<300){
            topTeleWeightData1Up *= (1-(1.15*tTagEle_eff));
            topTeleWeightData1Down *= (1-(0.85*tTagEle_eff));
            topTeleWeightMC1 *= (1-tTagEle_eff);
	  }  
          if(jet->pt_>=300 && jet->pt_<500){
            topTeleWeightData2Up *= (1-(1.15*tTagEle_eff));
            topTeleWeightData2Down *= (1-(0.85*tTagEle_eff));
	    topTeleWeightMC2 *= (1-tTagEle_eff);
	  }  
          if(jet->pt_>=500){
            topTeleWeightData3Up *= (1-(1.15*tTagEle_eff));
            topTeleWeightData3Down *= (1-(0.85*tTagEle_eff));		 
	    topTeleWeightMC3 *= (1-tTagEle_eff);
	  }  
        }	
      }  	 
      if (jet->lepFlavor_ == 10){ 
        tTagMu_eff = scale_factor1D(eff_mutopTag, jet->pt_, "central");
	if(jet->istop(jet->topTagBDT_, year)){
          if(jet->pt_>=200 && jet->pt_<300) {
            topTmuWeightData1Up *= (1.15*tTagMu_eff);
            topTmuWeightData1Down *= (0.85*tTagMu_eff);
            topTmuWeightMC1 *= tTagMu_eff;
          }
          if(jet->pt_>=300 && jet->pt_<500){
            topTmuWeightData2Up *= (1.15*tTagMu_eff);
            topTmuWeightData2Down *= (0.85*tTagMu_eff);
            topTmuWeightMC2 *= tTagMu_eff;
          }
          if(jet->pt_>=500) {
            topTmuWeightData3Up *= (1.15*tTagMu_eff);
            topTmuWeightData3Down *= (0.85*tTagMu_eff);
            topTmuWeightMC3 *= tTagMu_eff;
          }
        }
        else{
          if(jet->pt_>=200 && jet->pt_<300){
            topTmuWeightData1Up *= (1-(1.15*tTagMu_eff));
            topTmuWeightData1Down *= (1-(0.85*tTagMu_eff));
            topTmuWeightMC1 *= (1-tTagMu_eff);
          }
          if(jet->pt_>=300 && jet->pt_<500){
            topTmuWeightData2Up *= (1-(1.15*tTagMu_eff));
            topTmuWeightData2Down *= (1-(0.85*tTagMu_eff));
            topTmuWeightMC2 *= (1-tTagMu_eff);
          }
          if(jet->pt_>=500){
            topTmuWeightData3Up *= (1-(1.15*tTagMu_eff));
            topTmuWeightData3Down *= (1-(0.85*tTagMu_eff));
            topTmuWeightMC3 *= (1-tTagMu_eff);
	  }  
        }
      }
    } 
  }  
  nominalWeights[getVecPos(sys,"topTagSfEleBin1")] = 1;
  sysUpWeights[getVecPos(sys,"topTagSfEleBin1")] = topTeleWeightData1Up/topTeleWeightMC1;
  sysDownWeights[getVecPos(sys,"topTagSfEleBin1")] = topTeleWeightData1Down/topTeleWeightMC1;
  nominalWeights[getVecPos(sys,"topTagSfEleBin2")] = 1;
  sysUpWeights[getVecPos(sys,"topTagSfEleBin2")] = topTeleWeightData2Up/topTeleWeightMC2;
  sysDownWeights[getVecPos(sys,"topTagSfEleBin2")] = topTeleWeightData2Down/topTeleWeightMC2;
  nominalWeights[getVecPos(sys,"topTagSfEleBin3")] = 1;
  sysUpWeights[getVecPos(sys,"topTagSfEleBin3")] = topTeleWeightData3Up/topTeleWeightMC3;
  sysDownWeights[getVecPos(sys,"topTagSfEleBin3")] = topTeleWeightData3Down/topTeleWeightMC3;

  nominalWeights[getVecPos(sys,"topTagSfMuBin1")] = 1;
  sysUpWeights[getVecPos(sys,"topTagSfMuBin1")] = topTmuWeightData1Up/topTmuWeightMC1;
  sysDownWeights[getVecPos(sys,"topTagSfMuBin1")] = topTmuWeightData1Down/topTmuWeightMC1;
  nominalWeights[getVecPos(sys,"topTagSfMuBin2")] = 1;
  sysUpWeights[getVecPos(sys,"topTagSfMuBin2")] = topTmuWeightData2Up/topTmuWeightMC2;
  sysDownWeights[getVecPos(sys,"topTagSfMuBin2")] = topTmuWeightData2Down/topTmuWeightMC2;
  nominalWeights[getVecPos(sys,"topTagSfMuBin3")] = 1;
  sysUpWeights[getVecPos(sys,"topTagSfMuBin3")] = topTmuWeightData3Up/topTmuWeightMC3;
  sysDownWeights[getVecPos(sys,"topTagSfMuBin3")] = topTmuWeightData3Down/topTmuWeightMC3;  


//////////////////////////////////Ak4 jets////////////////////////////////////////////////////////////////////////////
//jets
    selectedJets = new std::vector<jet_candidate*>();
    JERsysUp = new std::vector<jet_candidate*>();
    JERsysDown = new std::vector<jet_candidate*>();   
    JESTotalsysUp = new std::vector<jet_candidate*>();
    JESTotalsysDown = new std::vector<jet_candidate*>(); 
    JECsysUp = new std::vector<std::vector<jet_candidate*>>(nsrc);
    JECsysDown = new std::vector<std::vector<jet_candidate*>>(nsrc);
    auto passesAk8Overlap = [&](float jetEta, float jetPhi, const std::vector<jet_candidate*>& ak8Jets) -> bool {
          for (size_t i = 0; i < ak8Jets.size(); ++i) {
            if (ak8Jets[i]->lepFlavor_ > 0 && ak8Jets[i]->istop(ak8Jets[i]->topTagBDT_, year)) {
              if (deltaR(ak8Jets[i]->eta_, ak8Jets[i]->phi_, jetEta, jetPhi) < 0.8) {
                return false;
              }
            }
          }
          return true;
        };
    
    auto fillAk4IfValid = [&](int l, float pt, const std::vector<jet_candidate*>& ak8Jets, std::vector<jet_candidate*>& outAk4Jets) {
      if (pt <= 30.0f) return;
      if (!passesAk8Overlap(Jet_eta[l], Jet_phi[l], ak8Jets)) return;
      outAk4Jets.push_back(new jet_candidate(
          pt, Jet_eta[l], Jet_phi[l], Jet_mass[l],
          Jet_btagUParTAK4B[l], year, Jet_partonFlavour[l], l,
          0, 0, 0, 0, 0, 0));
    };
      
    for (int l = 0; l < nJet; l++) {
      if (std::abs(Jet_eta[l]) >= 2.4) continue;
      if (!passAK4PuppiJetID(Jet_neHEF[l], Jet_neEmEF[l], Jet_nConstituents[l],
                             Jet_chHEF[l], Jet_chMultiplicity[l], Jet_muEF[l], Jet_chEmEF[l])) continue;
      if (jetVetoMaps_H->GetBinContent(
              jetVetoMaps_H->GetXaxis()->FindBin(Jet_eta[l]),
              jetVetoMaps_H->GetYaxis()->FindBin(Jet_phi[l])) > 0) continue;
    
      fillAk4IfValid(l, Jet_pt_corr[l], *selectedJets08, *selectedJets);
    
      if (data == "mc") {
        for (int n = 0; n < nsrc; ++n) {
          fillAk4IfValid(l, Jet_pt_jesUp[n][l],   (*JEC08sysUp)[n],   (*JECsysUp)[n]);
          fillAk4IfValid(l, Jet_pt_jesDown[n][l], (*JEC08sysDown)[n], (*JECsysDown)[n]);
        }
        fillAk4IfValid(l, Jet_pt_jerUp[l],        *JER08sysUp,        *JERsysUp);
        fillAk4IfValid(l, Jet_pt_jerDown[l],      *JER08sysDown,      *JERsysDown);
        fillAk4IfValid(l, Jet_pt_jesTotalUp[l],   *JESTotal08sysUp,   *JESTotalsysUp);
        fillAk4IfValid(l, Jet_pt_jesTotalDown[l], *JESTotal08sysDown, *JESTotalsysDown);
      }
    }
      
    sort(selectedJets->begin(), selectedJets->end(), ComparePtJet);
    sort(JERsysUp->begin(), JERsysUp->end(), ComparePtJet);
    sort(JERsysDown->begin(), JERsysDown->end(), ComparePtJet);
    sort(JESTotalsysUp->begin(), JESTotalsysUp->end(), ComparePtJet);
    sort(JESTotalsysDown->begin(), JESTotalsysDown->end(), ComparePtJet);
    for (int n = 0; n < nsrc; ++n) {
      sort((*JECsysUp)[n].begin(), (*JECsysUp)[n].end(), ComparePtJet);
      sort((*JECsysDown)[n].begin(), (*JECsysDown)[n].end(), ComparePtJet);
    }


//// Btag SF
    for (int l=0;l<selectedJets->size();l++){
      if(data == "data") continue;
      if((*selectedJets)[l]->pt_<30) continue;
      BJetSF=csetBcJetSF->evaluate({"central", "L", 5, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      CJetSF=csetBcJetSF->evaluate({"central", "L", 4, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      LJetSF=csetLightJetSF->evaluate({"central", "L", 0, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      BJetEff=scale_factor(btagEff_b_H, (*selectedJets)[l]->pt_, abs((*selectedJets)[l]->eta_),"central", true, false);
      CJetEff=scale_factor(btagEff_c_H, (*selectedJets)[l]->pt_, abs((*selectedJets)[l]->eta_),"central", true, false);
      LJetEff=scale_factor(btagEff_udsg_H, (*selectedJets)[l]->pt_, abs((*selectedJets)[l]->eta_),"central", true, false);

      BJetSF_UpCorr=csetBcJetSF->evaluate({"up_correlated", "L", 5, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      CJetSF_UpCorr=csetBcJetSF->evaluate({"up_correlated", "L", 4, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      LJetSF_UpCorr=csetLightJetSF->evaluate({"up_correlated", "L", 0, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      BJetSF_UpUnCorr=csetBcJetSF->evaluate({"up_uncorrelated", "L", 5, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      CJetSF_UpUnCorr=csetBcJetSF->evaluate({"up_uncorrelated", "L", 4, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      LJetSF_UpUnCorr=csetLightJetSF->evaluate({"up_uncorrelated", "L", 0, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      BJetSF_DownCorr=csetBcJetSF->evaluate({"down_correlated", "L", 5, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      CJetSF_DownCorr=csetBcJetSF->evaluate({"down_correlated", "L", 4, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      LJetSF_DownCorr=csetLightJetSF->evaluate({"down_correlated", "L", 0, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      BJetSF_DownUnCorr=csetBcJetSF->evaluate({"down_uncorrelated", "L", 5, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      CJetSF_DownUnCorr=csetBcJetSF->evaluate({"down_uncorrelated", "L", 4, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      LJetSF_DownUnCorr=csetLightJetSF->evaluate({"down_uncorrelated", "L", 0, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
//b-quark
      if( abs((*selectedJets)[l]->flavor_) == 5){
        if( (*selectedJets)[l]->btagL_ ) {
          P_bjet_mc = P_bjet_mc * BJetEff;
          nominalWeights[getVecPos(sys,"bcTagSfCorr")] = nominalWeights[getVecPos(sys,"bcTagSfCorr")] * BJetEff * BJetSF;
          sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfCorr")] * BJetEff * BJetSF_UpCorr;
          sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfCorr")] * BJetEff * BJetSF_DownCorr;
          nominalWeights[getVecPos(sys,"LTagSfCorr")] = nominalWeights[getVecPos(sys,"LTagSfCorr")] * BJetEff * BJetSF;
          sysUpWeights[getVecPos(sys,"LTagSfCorr")] = sysUpWeights[getVecPos(sys,"LTagSfCorr")] * BJetEff * BJetSF;
          sysDownWeights[getVecPos(sys,"LTagSfCorr")] = sysDownWeights[getVecPos(sys,"LTagSfCorr")] * BJetEff * BJetSF;

          nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] * BJetEff * BJetSF;
          sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] * BJetEff * BJetSF_UpUnCorr;
          sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] * BJetEff * BJetSF_DownUnCorr;
          nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = nominalWeights[getVecPos(sys,"LTagSfUnCorr")] * BJetEff * BJetSF;
          sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] * BJetEff * BJetSF;
          sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] * BJetEff * BJetSF;
        }
        if( !(*selectedJets)[l]->btagL_ ) {
          P_bjet_mc = P_bjet_mc * (1 - BJetEff);
          nominalWeights[getVecPos(sys,"bcTagSfCorr")] = nominalWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (BJetEff * BJetSF));
          sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (BJetEff * BJetSF_UpCorr));
          sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (BJetEff * BJetSF_DownCorr));
          nominalWeights[getVecPos(sys,"LTagSfCorr")] = nominalWeights[getVecPos(sys,"LTagSfCorr")]* (1- (BJetEff * BJetSF));
          sysUpWeights[getVecPos(sys,"LTagSfCorr")] = sysUpWeights[getVecPos(sys,"LTagSfCorr")]* (1- (BJetEff * BJetSF));
          sysDownWeights[getVecPos(sys,"LTagSfCorr")] = sysDownWeights[getVecPos(sys,"LTagSfCorr")]* (1- (BJetEff * BJetSF));

          nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = nominalWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (BJetEff * BJetSF));
          sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (BJetEff * BJetSF_UpUnCorr));
          sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (BJetEff * BJetSF_DownUnCorr));
          nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = nominalWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (BJetEff * BJetSF));
          sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (BJetEff * BJetSF));
          sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (BJetEff * BJetSF));
        }
      }
//c-quark
      if( abs((*selectedJets)[l]->flavor_) == 4){
        if( (*selectedJets)[l]->btagL_) {
          P_bjet_mc = P_bjet_mc * CJetEff;
          nominalWeights[getVecPos(sys,"bcTagSfCorr")] = nominalWeights[getVecPos(sys,"bcTagSfCorr")] * CJetEff * CJetSF;
          sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfCorr")] * CJetEff * CJetSF_UpCorr;
          sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfCorr")] * CJetEff * CJetSF_DownCorr;
          nominalWeights[getVecPos(sys,"LTagSfCorr")] = nominalWeights[getVecPos(sys,"LTagSfCorr")] * CJetEff * CJetSF;
          sysUpWeights[getVecPos(sys,"LTagSfCorr")] = sysUpWeights[getVecPos(sys,"LTagSfCorr")] * CJetEff * CJetSF;
          sysDownWeights[getVecPos(sys,"LTagSfCorr")] = sysDownWeights[getVecPos(sys,"LTagSfCorr")] * CJetEff * CJetSF;

          nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] * CJetEff * CJetSF;
          sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] * CJetEff * CJetSF_UpUnCorr;
          sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] * CJetEff * CJetSF_DownUnCorr;
          nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = nominalWeights[getVecPos(sys,"LTagSfUnCorr")] * CJetEff * CJetSF;
          sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] * CJetEff * CJetSF;
          sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] * CJetEff * CJetSF;
        }
        if( !(*selectedJets)[l]->btagL_ ) {
          P_bjet_mc = P_bjet_mc * (1 - CJetEff);
          nominalWeights[getVecPos(sys,"bcTagSfCorr")] = nominalWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (CJetEff * CJetSF));
          sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (CJetEff * CJetSF_UpCorr));
          sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (CJetEff * CJetSF_DownCorr));
          nominalWeights[getVecPos(sys,"LTagSfCorr")] = nominalWeights[getVecPos(sys,"LTagSfCorr")]* (1- (CJetEff * CJetSF));
          sysUpWeights[getVecPos(sys,"LTagSfCorr")] = sysUpWeights[getVecPos(sys,"LTagSfCorr")]* (1- (CJetEff * CJetSF));
          sysDownWeights[getVecPos(sys,"LTagSfCorr")] = sysDownWeights[getVecPos(sys,"LTagSfCorr")]* (1- (CJetEff * CJetSF));

          nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = nominalWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (CJetEff * CJetSF));
          sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (CJetEff * CJetSF_UpUnCorr));
          sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (CJetEff * CJetSF_DownUnCorr));
          nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = nominalWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (CJetEff * CJetSF));
          sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (CJetEff * CJetSF));
          sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (CJetEff * CJetSF));
        }
      }

//light-quark
      if( abs((*selectedJets)[l]->flavor_) != 4 && abs((*selectedJets)[l]->flavor_) != 5){
        if( (*selectedJets)[l]->btagL_) {
          P_bjet_mc = P_bjet_mc * LJetEff;
          nominalWeights[getVecPos(sys,"bcTagSfCorr")] = nominalWeights[getVecPos(sys,"bcTagSfCorr")]* LJetEff * LJetSF;
          sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfCorr")]* LJetEff * LJetSF;
          sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfCorr")]* LJetEff * LJetSF;
          nominalWeights[getVecPos(sys,"LTagSfCorr")] = nominalWeights[getVecPos(sys,"LTagSfCorr")] * LJetEff * LJetSF;
          sysUpWeights[getVecPos(sys,"LTagSfCorr")] = sysUpWeights[getVecPos(sys,"LTagSfCorr")] * LJetEff * LJetSF_UpCorr;
          sysDownWeights[getVecPos(sys,"LTagSfCorr")] = sysDownWeights[getVecPos(sys,"LTagSfCorr")] * LJetEff * LJetSF_DownCorr;

          nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = nominalWeights[getVecPos(sys,"bcTagSfUnCorr")]* LJetEff * LJetSF;
          sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")]* LJetEff * LJetSF;
          sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")]* LJetEff * LJetSF;
          nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = nominalWeights[getVecPos(sys,"LTagSfUnCorr")] * LJetEff * LJetSF;
          sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] * LJetEff * LJetSF_UpUnCorr;
          sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] * LJetEff * LJetSF_DownUnCorr;
        }
        if( !(*selectedJets)[l]->btagL_ ) {
          P_bjet_mc = P_bjet_mc * (1 - LJetEff);
          nominalWeights[getVecPos(sys,"bcTagSfCorr")] = nominalWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (LJetEff * LJetSF));
          sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (LJetEff * LJetSF));
          sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (LJetEff * LJetSF));
          nominalWeights[getVecPos(sys,"LTagSfCorr")] = nominalWeights[getVecPos(sys,"LTagSfCorr")]* (1- (LJetEff * LJetSF));
          sysUpWeights[getVecPos(sys,"LTagSfCorr")] = sysUpWeights[getVecPos(sys,"LTagSfCorr")]* (1- (LJetEff * LJetSF_UpCorr));
          sysDownWeights[getVecPos(sys,"LTagSfCorr")] = sysDownWeights[getVecPos(sys,"LTagSfCorr")]* (1- (LJetEff * LJetSF_DownCorr));

          nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = nominalWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (LJetEff * LJetSF));
          sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (LJetEff * LJetSF));
          sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (LJetEff * LJetSF));
          nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = nominalWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (LJetEff * LJetSF));
          sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (LJetEff * LJetSF_UpUnCorr));
          sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (LJetEff * LJetSF_DownUnCorr));
        }
      }
    }
    if (P_bjet_mc>0 && isfinite(nominalWeights[getVecPos(sys,"bcTagSfCorr")])&& isfinite(nominalWeights[getVecPos(sys,"LTagSfCorr")])){    
      nominalWeights[getVecPos(sys,"bcTagSfCorr")] = nominalWeights[getVecPos(sys,"bcTagSfCorr")]/P_bjet_mc;
      sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfCorr")]/P_bjet_mc;
      sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfCorr")]/P_bjet_mc;
      nominalWeights[getVecPos(sys,"LTagSfCorr")] = nominalWeights[getVecPos(sys,"LTagSfCorr")]/P_bjet_mc;
      sysUpWeights[getVecPos(sys,"LTagSfCorr")] = sysUpWeights[getVecPos(sys,"LTagSfCorr")]/P_bjet_mc;
      sysDownWeights[getVecPos(sys,"LTagSfCorr")] = sysDownWeights[getVecPos(sys,"LTagSfCorr")]/P_bjet_mc;
  
      nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = nominalWeights[getVecPos(sys,"bcTagSfUnCorr")]/P_bjet_mc;
      sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")]/P_bjet_mc;
      sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")]/P_bjet_mc;
      nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = nominalWeights[getVecPos(sys,"LTagSfUnCorr")]/P_bjet_mc;
      sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"LTagSfUnCorr")]/P_bjet_mc;
      sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"LTagSfUnCorr")]/P_bjet_mc;
    }
    else{
      cout<<"Warning: b-tagging eff or SF or infinit or b-jet prob in data is zero "<<endl;
      nominalWeights[getVecPos(sys,"bcTagSfCorr")] = 1;
      sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = 1;
      sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = 1;
      nominalWeights[getVecPos(sys,"LTagSfCorr")] = 1;
      sysUpWeights[getVecPos(sys,"LTagSfCorr")] = 1;
      sysDownWeights[getVecPos(sys,"LTagSfCorr")] = 1;

      nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = 1;
      sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = 1;
      sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = 1;
      nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = 1;
      sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = 1;
      sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = 1;
    }      

//      // Jet vetomap
  for (size_t l = 0; l < selectedJets08->size(); ++l) {
    auto* jet = (*selectedJets08)[l];	  
    if (jetVetoMaps_H->GetBinContent(jetVetoMaps_H->GetXaxis()->FindBin(jet->eta_),jetVetoMaps_H->GetYaxis()->FindBin(jet->phi_)) > 0) {
        vetoMap = true;
    }
  }
  for (size_t l = 0; l < selectedJets->size(); ++l) {
    auto* jet = (*selectedJets)[l];
    if (jetVetoMaps_H->GetBinContent(jetVetoMaps_H->GetXaxis()->FindBin(jet->eta_),jetVetoMaps_H->GetYaxis()->FindBin(jet->phi_)) > 0) {
        vetoMap = true;
    }
  }
////PU reweighting
  if(data == "mc" && year == "2024"){
    nominalWeights[getVecPos(sys,"pu")] = csetPu->evaluate({Pileup_nTrueInt, "nominal"});
    sysUpWeights[getVecPos(sys,"pu")] = csetPu->evaluate({Pileup_nTrueInt, "up"});
    sysDownWeights[getVecPos(sys,"pu")] = csetPu->evaluate({Pileup_nTrueInt, "down"});
  }	     
    
}

void MyAnalysis::objectSelectionEnd() {
  // Helper lambda to clean up std::vector<T*>*
  auto cleanPtrVec = [](auto*& vec) {
    if (!vec) return;
    for (auto* ptr : *vec) {
      delete ptr;
    }
    vec->clear();
    vec->shrink_to_fit();
    delete vec;
    vec = nullptr;
  };

  // Helper lambda to clean up std::vector<std::vector<T*>>*
  auto cleanNestedPtrVec = [](auto*& vec2D) {
    if (!vec2D) return;
    for (auto& innerVec : *vec2D) {
      for (auto* ptr : innerVec) {
        delete ptr;
      }
      innerVec.clear();
      innerVec.shrink_to_fit();
    }
    vec2D->clear();
    vec2D->shrink_to_fit();
    delete vec2D;
    vec2D = nullptr;
  };

  // Helper lambda to clean up std::vector<float>* (value-type vectors)
  auto cleanValVec = [](auto*& vec) {
    if (!vec) return;
    vec->clear();
    vec->shrink_to_fit();
    delete vec;
    vec = nullptr;
  };

  // Leptons
  cleanPtrVec(selectedIsoLeptons);
  cleanPtrVec(selectedOldIsoLeptons);
  cleanPtrVec(selectedNonIsoLeptons);
  cleanPtrVec(selectedLooseLeptons);

  // Z candidates
  cleanPtrVec(Z_P);
  cleanPtrVec(Z_FP);

  // Truth top objects
  cleanPtrVec(topObjects);

  // AK4 and AK8 jets
  cleanPtrVec(selectedJets);
  cleanPtrVec(selectedJets08);
  cleanPtrVec(selectedJets08All);

  // JEC systematic jet collections
  cleanNestedPtrVec(JECsysUp);
  cleanNestedPtrVec(JECsysDown);
  cleanNestedPtrVec(JEC08sysUp);
  cleanNestedPtrVec(JEC08sysDown);
  cleanPtrVec(JERsysUp);
  cleanPtrVec(JERsysDown);
  cleanPtrVec(JER08sysUp);
  cleanPtrVec(JER08sysDown); 
  cleanPtrVec(JESTotalsysUp);
  cleanPtrVec(JESTotalsysDown);
  cleanPtrVec(JESTotal08sysUp);
  cleanPtrVec(JESTotal08sysDown);  

  // MET JEC systematic vectors
  cleanValVec(MetJECsysUp);
  cleanValVec(MetJECsysDown);
  cleanValVec(MetPhiJECsysUp);
  cleanValVec(MetPhiJECsysDown);
}

//void MyAnalysis::objectSelectionEnd(){
//   for (int l=0;l<selectedIsoLeptons->size();l++){
//   delete (*selectedIsoLeptons)[l];
//   }
//   selectedIsoLeptons->clear();
//   selectedIsoLeptons->shrink_to_fit();
//   delete selectedIsoLeptons;
//   for (int l=0;l<selectedOldIsoLeptons->size();l++){
//   delete (*selectedOldIsoLeptons)[l];
//   }
//   selectedOldIsoLeptons->clear();
//   selectedOldIsoLeptons->shrink_to_fit();
//   delete selectedOldIsoLeptons;
//
//   for (int l=0;l<selectedJets->size();l++){
//     delete (*selectedJets)[l];
//   }
//   selectedJets->clear();
//   selectedJets->shrink_to_fit();
//   delete selectedJets;
//
//   for (int l=0;l<selectedJets08->size();l++){
//     delete (*selectedJets08)[l];
//   }
//   selectedJets08->clear();
//   selectedJets08->shrink_to_fit();
//   delete selectedJets08;
//
//   for (int l=0;l<selectedJets08All->size();l++){
//     delete (*selectedJets08All)[l];
//   }
//   selectedJets08All->clear();
//   selectedJets08All->shrink_to_fit();
//   delete selectedJets08All;
//
//   for (int l=0;l<topObjects->size();l++){
//     delete (*topObjects)[l];
//   }
//   topObjects->clear();
//   topObjects->shrink_to_fit();
//   delete topObjects;	
//
//   for (int l=0;l<selectedLooseLeptons->size();l++){
//     delete (*selectedLooseLeptons)[l];
//   }
//   selectedLooseLeptons->clear();
//   selectedLooseLeptons->shrink_to_fit();
//   delete selectedLooseLeptons;
//
//   for (int l=0;l<Z_P->size();l++){
//   delete (*Z_P)[l];
//   }
//   Z_P->clear();
//   Z_P->shrink_to_fit();
//   delete Z_P;
//
//   for (int l=0;l<Z_FP->size();l++){
//   delete (*Z_FP)[l];
//   }
//   Z_FP->clear();
//   Z_FP->shrink_to_fit();
//   delete Z_FP;

//   cleanVec (selectedJetsJerUp);
//   cleanVec (selectedJetsJerDown);

//   for (int l=0;l<JECsysUp->size();l++){
//     for (int n=0;n<(*JECsysUp)[l].size();n++){
//       delete (*JECsysUp)[l][n];
//     }
//   }
//   for (int l=0;l<JECsysDown->size();l++){
//     for (int n=0;n<(*JECsysDown)[l].size();n++){
//       delete (*JECsysDown)[l][n];
//     }
//   }
//   JECsysUp->clear();
//   JECsysUp->shrink_to_fit();
//   delete JECsysUp;
//   JECsysDown->clear();
//   JECsysDown->shrink_to_fit();
//   delete JECsysDown;
//
//}
///////////////////////////////////////////////////////////////////////////////////////////////////////////////


//float MyAnalysis::conept_TTH(int l, int pdgid){
//    if (abs(pdgid)==13){
//      if(Muon_mediumId[l]>0 && Muon_mvaTTHUL[l] > 0.85) return Muon_pt[l];
//      else return 0.90 * Muon_pt[l] * (1 + Muon_jetRelIso[l]);
//    }
//    else if (abs(pdgid)==11){
//      if(Electron_mvaTTHUL[l] > 0.9) return Electron_pt[l];
//      else return 0.90 * Electron_pt[l] * (1 + Electron_jetRelIso[l]);
//    }
//    else return 1000;
//}
//
//float MyAnalysis::jetBTagDeepFlav(int l){
//  if(l<0) return -99;
//  else return Jet_btagDeepFlavB[l];
//}
//
//bool MyAnalysis::ttH_idEmu_cuts_E3(int l){
//    if (Electron_hoe[l]>=(0.10-0.00*(abs(Electron_eta[l]+Electron_deltaEtaSC[l])>1.479))) return false;
//    if (Electron_eInvMinusPInv[l]<=-0.04) return false;
//    if (Electron_sieie[l]>=(0.011+0.019*(abs(Electron_eta[l]+Electron_deltaEtaSC[l])>1.479))) return false;
//    return true;
//}
//
//float MyAnalysis::smoothBFlav(float jetpt, float ptmin, float ptmax){
//    double x = min(max(0.0, double (jetpt - ptmin))/(ptmax-ptmin), 1.0);
//    return x*bTagCutWpL + (1-x)*bTagCutWpM;
//}
//
//bool MyAnalysis::looseMuon(int l){
//  return (abs(Muon_eta[l]) < 2.4 && Muon_miniPFRelIso_all[l] < miniRelIso && Muon_sip3d[l] < sip3d && abs(Muon_dxy[l]) < dxy && abs(Muon_dz[l]) < dz && Muon_looseId[l]);
//}
//
//
//bool MyAnalysis::looseElectron(int l){
//  return (abs(Electron_eta[l]) < 2.5 && Electron_miniPFRelIso_all[l] < miniRelIso && Electron_sip3d[l] < sip3d && abs(Electron_dxy[l]) < dxy && abs(Electron_dz[l]) < dz && Electron_lostHits[l]<=1 && Electron_mvaFall17V2noIso_WPL[l]);
//}
//
//bool MyAnalysis::fakeMuon(int l){
//  return(jetBTagDeepFlav(Muon_jetIdx[l])<bTagCutWpM && (Muon_mvaTTHUL[l]>0.85 || (jetBTagDeepFlav(Muon_jetIdx[l]) < smoothBFlav(0.9*Muon_pt[l]*(1+Muon_jetRelIso[l]), 20, 45) && Muon_jetRelIso[l] < 0.50)));
//}
//
//bool MyAnalysis::fakeElectron(int l){
//  return (jetBTagDeepFlav(Electron_jetIdx[l])<bTagCutWpM && ttH_idEmu_cuts_E3(l) && Electron_convVeto[l] && Electron_lostHits[l] == 0 && (Electron_mvaTTHUL[l]>0.90 || (Electron_mvaFall17V2noIso_WP90[l] && jetBTagDeepFlav(Electron_jetIdx[l]) < smoothBFlav(0.9*Electron_pt[l]*(1+Electron_jetRelIso[l]), 20, 45) && Electron_jetRelIso[l] < 1.0))); 
//}
//
//bool MyAnalysis::tightMuon(int l){
//  return (Muon_mvaTTHUL[l]>0.85 && fakeMuon(l) && Muon_mediumId[l]>0);
//}
//
//bool MyAnalysis::tightElectron(int l){
//  return (Electron_mvaTTHUL[l]>0.90 && fakeElectron(l));
//}
//
//bool MyAnalysis::tightCharge(int l, int pdgid){
//  if(abs(pdgid) == 11){
//    if (Electron_tightCharge[l]>=2) return true;
//  }
//  if(abs(pdgid) == 13){
//    if (Muon_tightCharge[l]>=1) return true;
//  }
//  return false;
//}
//
//bool MyAnalysis::isMatched(int l, int pdgid, TString MC, bool ifChargedMatched){
//  if (MC=="data") return true;
//  if(abs(pdgid) == 11){
//    if(!ifChargedMatched){
//      if(Electron_genPartFlav[l]==1 || Electron_genPartFlav[l]==15 || Electron_genPartFlav[l]==22) return true;
//    }
//    if(ifChargedMatched){
//      if((Electron_genPartFlav[l]==1 || Electron_genPartFlav[l]==15 || Electron_genPartFlav[l]==22) && (GenPart_pdgId[Electron_genPartIdx[l]]*Electron_pdgId[l]>0)) return true; 
//    }
//  }
//  if(abs(pdgid) == 13){
//    if(Muon_genPartFlav[l]==1 || Muon_genPartFlav[l]==15 || Muon_genPartFlav[l]==22) return true;
//  }
//  return false;
//}



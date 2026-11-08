#include "MyAnalysis.h"
#include "Utils.h"
#include "JecConfigReader.cpp"
#include "JecApplication.cpp"
#include "JvmApplication.cpp"
#include "JvmConfigReader.cpp"

void MyAnalysis::objectSelection(TString data,string year){
  std::vector<std::pair<std::string, std::string>> dataYearsEras = {
   {"2016Pre",  "Era2016PreAll"},
   {"2016Post", "Era2016PostAll"},
   {"2017", "Era2017All"},
   {"2018", "Era2018All"},
   {"2022Pre",  "Era2022PreAll"}, {"2022Post", "Era2022PostAll"},
   {"2023Pre",  "Era2023PreAll"}, {"2023Post", "Era2023PostAll"},
   {"2024", "Era2024All"},
   {"2025", "Era2025All"},
   {"2026", "Era2026All"}
  };
  std::string dataEra;
  for (const auto& [dataYear, era] : dataYearsEras) {
    if (dataYear == year) {
	dataEra=era;    
        break;
    }
  }  
  // Global JEC config
  JecConfigReader::JecConfig& cfg = JecConfigReader::JecConfig::defaultInstance();
  // JEC applier
  const bool print = false;
  auto apAK4 = JecApplication::Applier::McAK4(cfg, year, print);
  auto apAK8 = JecApplication::Applier::McAK8(cfg, year, print);
  auto apDataAK4 = JecApplication::Applier::DataAK4(cfg, year,dataEra, print,run);
  auto apDataAK8 = JecApplication::Applier::DataAK8(cfg, year,dataEra, print,run);    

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
// electron
  for (int l=0;l<nElectron;l++){
    if(abs(Electron_eta[l]) > 2.5 || (abs(Electron_eta[l])> 1.4442 && (abs(Electron_eta[l])< 1.566))) continue;
    if(Electron_mvaNoIso_WP90[l] && Electron_pt[l]>50) selectedNonIsoLeptons->push_back(new lepton_candidate(Electron_pt[l],Electron_eta[l],Electron_phi[l],Electron_charge[l],l,1, Electron_pdgId[l]));
//    if(Electron_mvaNoIso_WP90[l] && Electron_pfRelIso03_all[l]<0.0388+0.535/Electron_pt[l] && Electron_pt[l]>30) selectedIsoLeptons->push_back(new lepton_candidate(Electron_pt[l],Electron_eta[l],Electron_phi[l],Electron_charge[l],l,1, Electron_pdgId[l]));
    if(Electron_mvaNoIso_WP90[l] && Electron_miniPFRelIso_all[l] < 0.2 && Electron_pt[l]>50) selectedIsoLeptons->push_back(new lepton_candidate(Electron_pt[l],Electron_eta[l],Electron_phi[l],Electron_charge[l],l,1, Electron_pdgId[l]));
    jetlepfail = false;
    for (int k=0;k<nJet;k++){
      if(abs(Jet_eta[k]) < 2.4 && Jet_pt[k]>15){
        if(deltaR(Electron_eta[l],Electron_phi[l],Jet_eta[k],Jet_phi[k]) < 0.4 ) jetlepfail=true;
      }
    }
    if(Electron_mvaNoIso_WP90[l] && Electron_pt[l]>50 && (Electron_jetPtRelv2[l] > 15 || !jetlepfail)) selectedOldIsoLeptons->push_back(new lepton_candidate(Electron_pt[l],Electron_eta[l],Electron_phi[l],Electron_charge[l],l,1, Electron_pdgId[l]));
//    if(looseElectron(l) && tightElectron(l) && Electron_pt[l] >20){
//      selectedIsoLeptons->push_back(new lepton_candidate(Electron_pt[l],Electron_eta[l],Electron_phi[l],Electron_charge[l],l,1, Electron_pdgId[l]));
//      if (data == "mc"  && Electron_pt[l]>10){
        if(Electron_mvaNoIso_WP90[l] && Electron_pt[l]>50 && Electron_pt[l]<75) {
          nominalWeights[getVecPos(sys,"eleRecoId")] = nominalWeights[getVecPos(sys,"eleRecoId")] * csetEleIdReco->evaluate({yearPrompt, "sf", "Reco20to75", Electron_eta[l],Electron_pt[l]}) * csetEleIdReco->evaluate({yearPrompt, "sf", "wp90noiso", Electron_eta[l],Electron_pt[l]});        }
	if(Electron_mvaNoIso_WP90[l] && Electron_pt[l]>75) {
          nominalWeights[getVecPos(sys,"eleRecoId")] = nominalWeights[getVecPos(sys,"eleRecoId")] * csetEleIdReco->evaluate({yearPrompt, "sf", "RecoAbove75", Electron_eta[l],Electron_pt[l]}) * csetEleIdReco->evaluate({yearPrompt, "sf", "wp90noiso", Electron_eta[l],Electron_pt[l]});
        }
	  //          eReco = eReco * csetEleIdReco->evaluate({year, "sf", "RecoAbove20", Electron_eta[l],Electron_pt[l]});
//          eRecoUp = eRecoUp* csetEleIdReco->evaluate({year, "sfup", "RecoAbove20", Electron_eta[l],Electron_pt[l]});
//          eRecoDown = eRecoDown * csetEleIdReco->evaluate({year, "sfdown", "RecoAbove20", Electron_eta[l],Electron_pt[l]});        
//        }
//        if(Electron_pt[l]<20) {
//          nominalWeights[getVecPos(sys,"eleRecoIdIso")] = nominalWeights[getVecPos(sys,"eleRecoIdIso")] * csetEleIdReco->evaluate({year, "sf", "RecoBelow20", Electron_eta[l],Electron_pt[l]});
//          eReco = eReco * csetEleIdReco->evaluate({year, "sf", "RecoBelow20", Electron_eta[l],Electron_pt[l]});
//          eRecoUp = eRecoUp* csetEleIdReco->evaluate({year, "sfup", "RecoBelow20", Electron_eta[l],Electron_pt[l]});
//          eRecoDown = eRecoDown * csetEleIdReco->evaluate({year, "sfdown", "RecoBelow20", Electron_eta[l],Electron_pt[l]});
//        }
//        nominalWeights[getVecPos(sys,"eleRecoIdIso")] = nominalWeights[getVecPos(sys,"eleRecoIdIso")] * scale_factor(sf_eleLoose_H, abs(Electron_eta[l]),Electron_pt[l],"central",false, true);
//        nominalWeights[getVecPos(sys,"eleRecoIdIso")] = nominalWeights[getVecPos(sys,"eleRecoIdIso")] * scale_factor(sf_eleIsoIp_H, abs(Electron_eta[l]),Electron_pt[l],"central",false, true);
//        nominalWeights[getVecPos(sys,"eleRecoIdIso")] = nominalWeights[getVecPos(sys,"eleRecoIdIso")] * scale_factor(sf_eleLooseMVATight_H, abs(Electron_eta[l]),Electron_pt[l],"central",false, true);
//
//        eID1=eID1* scale_factor(sf_eleLoose_H, abs(Electron_eta[l]),Electron_pt[l],"central",false, true);
//        eID2=eID2* scale_factor(sf_eleIsoIp_H, abs(Electron_eta[l]),Electron_pt[l],"central",false, true);
//        eID3=eID3* scale_factor(sf_eleLooseMVATight_H, abs(Electron_eta[l]),Electron_pt[l],"central",false, true);
//        eID1Up=eID1Up*scale_factor(sf_eleLoose_H, abs(Electron_eta[l]),Electron_pt[l],"up",false, true);
//        eID2Up=eID2Up*scale_factor(sf_eleIsoIp_H, abs(Electron_eta[l]),Electron_pt[l],"up",false, true);
//        eID3Up=eID3Up* scale_factor(sf_eleLooseMVATight_H, abs(Electron_eta[l]),Electron_pt[l],"up",false, true);
//        eID1Down=eID1Down*scale_factor(sf_eleLoose_H, abs(Electron_eta[l]),Electron_pt[l],"down",false, true);
//        eID2Down=eID2Down*scale_factor(sf_eleIsoIp_H, abs(Electron_eta[l]),Electron_pt[l],"down",false, true);
//        eID3Down=eID3Down* scale_factor(sf_eleLooseMVATight_H, abs(Electron_eta[l]),Electron_pt[l],"down",false, true);
//
//      }
    }
//    if(looseElectron(l) && fakeElectron(l) && !tightElectron(l) && conept_TTH(l,11)>10) selectedOldIsoLeptons->push_back(new lepton_candidate(Electron_pt[l],Electron_eta[l],Electron_phi[l],Electron_charge[l],l,1, Electron_pdgId[l]));
//  }
//
//  sysUpWeights[getVecPos(sys,"eleRecoIdIso")] = nominalWeights[getVecPos(sys,"eleRecoIdIso")] * (1 + sqrt(pow(eReco-eRecoUp,2)+pow(eID1-eID1Up,2)+pow(eID2-eID2Up,2)+pow(eID3-eID3Up,2)));
//  sysDownWeights[getVecPos(sys,"eleRecoIdIso")] = nominalWeights[getVecPos(sys,"eleRecoIdIso")] * (1 - sqrt(pow(eReco-eRecoDown,2)+pow(eID1-eID1Down,2)+pow(eID2-eID2Down,2)+pow(eID3-eID3Down,2)));
// Muon selection
  for (int l=0;l<nMuon;l++){
    if(abs(Muon_dxy[l])>0.005 || abs(Muon_dz[l])>0.01) continue;  
    if(Muon_pt[l] > 50 && Muon_highPtId[l]>0 && abs(Muon_eta[l])<2.4) selectedNonIsoLeptons->push_back(new lepton_candidate(Muon_pt[l],Muon_eta[l],Muon_phi[l],Muon_charge[l],l,10, Muon_pdgId[l]));
    if(Muon_pt[l] > 50 && Muon_highPtId[l]>0 && abs(Muon_eta[l])<2.4 && Muon_tkIsoId[l]>=1) selectedIsoLeptons->push_back(new lepton_candidate(Muon_pt[l],Muon_eta[l],Muon_phi[l],Muon_charge[l],l,10, Muon_pdgId[l]));
    jetlepfail = false;
    for (int k=0;k<nJet;k++){
      if(abs(Jet_eta[k]) < 2.4 && Jet_pt[k]>15){
        if(deltaR(Muon_eta[l],Muon_phi[l],Jet_eta[k],Jet_phi[k]) < 0.4 ) jetlepfail=true;
      }
    }
    if(Muon_pt[l] > 50 && Muon_highPtId[l]>0 && abs(Muon_eta[l])<2.4 && (Muon_jetPtRelv2[l] > 15 || !jetlepfail)) selectedOldIsoLeptons->push_back(new lepton_candidate(Muon_pt[l],Muon_eta[l],Muon_phi[l],Muon_charge[l],l,10, Muon_pdgId[l]));

    // scale factors are only provided for pts>50 GeV
    if(Muon_pt[l] > 50 && Muon_highPtId[l]>0 && abs(Muon_eta[l])<2.4){
      nominalWeights[getVecPos(sys,"muRecoId")] = nominalWeights[getVecPos(sys,"muRecoId")] * csetMuReco->evaluate({abs(Muon_eta[l]),  Muon_pt[l], "nominal"}) * csetMuId->evaluate({abs(Muon_eta[l]),  Muon_pt[l], "nominal"}) * scale_factor1D(Sf_muDxydz_H,Muon_eta[l],"central");
    }
//    muPtSFRochester=1;
//    if(data == "data" && Muon_pt[l]>20 && abs(Muon_eta[l])<2.4) muPtSFRochester = rc.kScaleDT(Muon_charge[l], Muon_pt[l],Muon_eta[l],Muon_phi[l], 0, 0);
//    if (data == "mc" && Muon_pt[l]>20 && abs(Muon_eta[l])<2.4){
//      if (Muon_genPartIdx[l]>=0 && Muon_genPartIdx[l]<=nGenPart) muPtSFRochester = rc.kSpreadMC(Muon_charge[l], Muon_pt[l],Muon_eta[l],Muon_phi[l], GenPart_pt[Muon_genPartIdx[l]],0, 0);
//      if (Muon_genPartIdx[l]<0) muPtSFRochester = rc.kSmearMC(Muon_charge[l], Muon_pt[l],Muon_eta[l],Muon_phi[l], Muon_nTrackerLayers[l] , gRandom->Rndm(),0, 0);
//    }
//    if(looseMuon(l) && tightMuon(l) && muPtSFRochester * Muon_pt[l] >10){
//      selectedIsoLeptons->push_back(new lepton_candidate(muPtSFRochester*Muon_pt[l],Muon_eta[l],Muon_phi[l],Muon_charge[l],l,10, Muon_pdgId[l]));
//      if (data == "mc" && muPtSFRochester *Muon_pt[l] > 15){
//      nominalWeights[getVecPos(sys,"muRecoIdIso")] = nominalWeights[getVecPos(sys,"muRecoIdIso")] * csetMuReco->evaluate({year + "_UL", abs(Muon_eta[l]),  muPtSFRochester *Muon_pt[l], "sf"});
//      nominalWeights[getVecPos(sys,"muRecoIdIso")] = nominalWeights[getVecPos(sys,"muRecoIdIso")] * csetMuLoose->evaluate({year + "_UL", abs(Muon_eta[l]),  muPtSFRochester *Muon_pt[l], "sf"});
//      nominalWeights[getVecPos(sys,"muRecoIdIso")] = nominalWeights[getVecPos(sys,"muRecoIdIso")] * scale_factor(sf_muonIsoIp_H, abs(Muon_eta[l]),muPtSFRochester *Muon_pt[l],"central",false, true);
//      nominalWeights[getVecPos(sys,"muRecoIdIso")] = nominalWeights[getVecPos(sys,"muRecoIdIso")] * scale_factor(sf_muonLooseMVATight_H, abs(Muon_eta[l]),muPtSFRochester *Muon_pt[l],"central",false, true);
//
//      muReco=muReco* csetMuReco->evaluate({year + "_UL", abs(Muon_eta[l]),  muPtSFRochester *Muon_pt[l], "sf"});
//      muID1=muID1* csetMuLoose->evaluate({year + "_UL", abs(Muon_eta[l]),  muPtSFRochester *Muon_pt[l], "sf"});
//      muID2=muID2* scale_factor(sf_muonIsoIp_H, abs(Muon_eta[l]),muPtSFRochester *Muon_pt[l],"central",false, true);
//      muID3=muID3*scale_factor(sf_muonLooseMVATight_H, abs(Muon_eta[l]),muPtSFRochester *Muon_pt[l],"central",false, true);
//
//      muRecoUp=muRecoUp* csetMuReco->evaluate({year + "_UL", abs(Muon_eta[l]),  muPtSFRochester *Muon_pt[l], "systup"});
//      muID1Up=muID1Up * csetMuLoose->evaluate({year + "_UL", abs(Muon_eta[l]),  muPtSFRochester *Muon_pt[l], "systup"});
//      muID2Up=muID2Up* scale_factor(sf_muonIsoIp_H, abs(Muon_eta[l]),muPtSFRochester *Muon_pt[l],"up",false, true);
//      muID3Up=muID3Up* scale_factor(sf_muonLooseMVATight_H, abs(Muon_eta[l]),muPtSFRochester *Muon_pt[l],"up",false, true);
//
//      muRecoDown=muRecoDown * csetMuReco->evaluate({year + "_UL", abs(Muon_eta[l]),  muPtSFRochester *Muon_pt[l], "systdown"});
//      muID1Down=muID1Down* csetMuLoose->evaluate({year + "_UL", abs(Muon_eta[l]),  muPtSFRochester *Muon_pt[l], "systdown"});
//      muID2Down=muID2Down* scale_factor(sf_muonIsoIp_H, abs(Muon_eta[l]),muPtSFRochester *Muon_pt[l],"down",false, true);
//      muID3Down=muID3Down* scale_factor(sf_muonLooseMVATight_H, abs(Muon_eta[l]),muPtSFRochester *Muon_pt[l],"down",false, true);	
//      
//      }
//    }
//    if(looseMuon(l) && fakeMuon(l) && !tightMuon(l) && conept_TTH(l,13)>10) selectedOldIsoLeptons->push_back(new lepton_candidate(Muon_pt[l],Muon_eta[l],Muon_phi[l],Muon_charge[l],l,10,Muon_pdgId[l]));
  }
//
//  sysUpWeights[getVecPos(sys,"muRecoIdIso")] = nominalWeights[getVecPos(sys,"muRecoIdIso")] * (1 + sqrt(pow(muReco-muRecoUp,2)+pow(muID1-muID1Up,2)+pow(muID2-muID2Up,2)+pow(muID3-muID3Up,2)));
//  sysDownWeights[getVecPos(sys,"muRecoIdIso")] = nominalWeights[getVecPos(sys,"muRecoIdIso")] * (1- sqrt(pow(muReco-muRecoDown,2)+pow(muID1-muID1Down,2)+pow(muID2-muID2Down,2)+pow(muID3-muID3Down,2)));
//
    sort(selectedIsoLeptons->begin(), selectedIsoLeptons->end(), ComparePtLep);
    sort(selectedOldIsoLeptons->begin(), selectedOldIsoLeptons->end(), ComparePtLep);
    sort(selectedNonIsoLeptons->begin(), selectedNonIsoLeptons->end(), ComparePtLep);
//    selectedNonIsoLeptons->insert(selectedNonIsoLeptons->end(), selectedIsoLeptons->begin(), selectedIsoLeptons->end());
//    selectedNonIsoLeptons->insert(selectedNonIsoLeptons->end(), selectedOldIsoLeptons->begin(), selectedOldIsoLeptons->end());
//    sort(selectedNonIsoLeptons->begin(), selectedNonIsoLeptons->end(), ComparePtLep);
//
//    for (UInt_t i=0;i<selectedIsoLeptons->size();i++){
//      for (UInt_t j=i+1;j<selectedIsoLeptons->size();j++){
//        if(((*selectedIsoLeptons)[i]->lep_ + (*selectedIsoLeptons)[j]->lep_ == 2 || (*selectedIsoLeptons)[i]->lep_ + (*selectedIsoLeptons)[j]->lep_ == 20) &&
//           (*selectedIsoLeptons)[i]->charge_ + (*selectedIsoLeptons)[j]->charge_ ==0 ){
//             Z_P->push_back(new Z_candidate(i,j, ((*selectedIsoLeptons)[i]->p4_ + (*selectedIsoLeptons)[j]->p4_).Pt(), ((*selectedIsoLeptons)[i]->p4_ + (*selectedIsoLeptons)[j]->p4_).Eta(),((*selectedIsoLeptons)[i]->p4_ + (*selectedIsoLeptons)[j]->p4_).Phi(),((*selectedIsoLeptons)[i]->p4_ + (*selectedIsoLeptons)[j]->p4_).M() ));
//        }
//      }
//    }
//
//    for (UInt_t i=0;i<selectedNonIsoLeptons->size();i++){
//      for (UInt_t j=i+1;j<selectedNonIsoLeptons->size();j++){
//        if(((*selectedNonIsoLeptons)[i]->lep_ + (*selectedNonIsoLeptons)[j]->lep_ == 2 || (*selectedNonIsoLeptons)[i]->lep_ + (*selectedNonIsoLeptons)[j]->lep_ == 20) &&
//           (*selectedNonIsoLeptons)[i]->charge_ + (*selectedNonIsoLeptons)[j]->charge_ ==0 ){
//             Z_FP->push_back(new Z_candidate(i,j, ((*selectedNonIsoLeptons)[i]->p4_ + (*selectedNonIsoLeptons)[j]->p4_).Pt(), ((*selectedNonIsoLeptons)[i]->p4_ + (*selectedNonIsoLeptons)[j]->p4_).Eta(),((*selectedNonIsoLeptons)[i]->p4_ + (*selectedNonIsoLeptons)[j]->p4_).Phi(),((*selectedNonIsoLeptons)[i]->p4_ + (*selectedNonIsoLeptons)[j]->p4_).M() ));
//        }
//      }
//    }
//****************************************************************************************************************************************************************
//****************************************************************************************************************************************************************
//fatjet
    double jesFactorNom;
    double jet_pt_jes;
    float cJER;
    float cJERUp;
    float cJERDown;
    float jesVar;
    float jer_sf;
    float jer_sfUp;
    float jer_sfDown;
    float sigma;
    float jet_resolution;
    float rn;
    std::random_device rd{};
    std::mt19937 gen{rd()};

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

    selectedJets08 = new std::vector<jet_candidate*>();
    selectedJets08All = new std::vector<jet_candidate*>();
    for (int l = 0; l < nFatJet; ++l) {
      // Jet eta and ID
      if (std::abs(FatJet_eta[l]) > 2.4 || !passAK4PuppiJetID(FatJet_neHEF[l], FatJet_neEmEF[l], FatJet_nConstituents[l],FatJet_chHEF[l], FatJet_chMultiplicity[l], FatJet_muEF[l],FatJet_chEmEF[l])) continue;
      // Jet vetomap
      if (jetVetoMaps_H->GetBinContent(jetVetoMaps_H->GetXaxis()->FindBin(FatJet_eta[l]),jetVetoMaps_H->GetYaxis()->FindBin(FatJet_phi[l])) > 0) {
        vetoMap = true;
        continue;
      }
      if (FatJet_pt[l] > 200. && FatJet_mass[l] > 20.)   selectedJets08All->push_back(new jet_candidate(
          FatJet_pt[l], FatJet_eta[l], FatJet_phi[l], FatJet_mass[l],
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
    //apply the latest JES
      JecApplication::JesInputs jesIn{
          FatJet_pt[l],//jet_pt_nano,
          FatJet_eta[l],//jet_eta,
          FatJet_phi[l],//jet_phi,
          FatJet_area[l],//jet_area,
          Rho_fixedGridRhoFastjetAll,//rho,
          FatJet_rawFactor[l] //jet_rawFactor
      };
      if(data == "mc"){
        jesFactorNom = apAK8.jesFactorNominal(jesIn);
        jet_pt_jes   = FatJet_pt[l] * jesFactorNom;
      }
      else{      
        jesFactorNom = apDataAK8.jesFactorNominal(jesIn);
        jet_pt_jes   = FatJet_pt[l] * jesFactorNom ;
      }	
      //cout <<FatJet_pt[l]<<"   Jet pt after Data JES nom = " << jet_pt_jes << "\n\n";

      cJER = cJERUp = cJERDown = 1.;
      NtopPartons = 0;
      for (const auto& obj : *topObjects)
        if (deltaR(obj->Eta(), obj->Phi(), FatJet_eta[l], FatJet_phi[l]) < 0.8) ++NtopPartons;
    
      rawMass      = FatJet_mass[l] * (1.f - FatJet_rawFactor[l]);
      regressedMass = FatJet_globalParT3_massCorrGeneric[l] * rawMass;
    
      if (data == "mc") {
        jer_sf     = csetFatJetResSF->evaluate({FatJet_eta[l],  jet_pt_jes});
        jer_sfUp   = csetFatJetResSFUnc->evaluate({FatJet_eta[l],  jet_pt_jes});
        jer_sfDown = csetFatJetResSFUnc->evaluate({FatJet_eta[l],  jet_pt_jes});
        jet_resolution = csetFatJetRes->evaluate({FatJet_eta[l],  jet_pt_jes, Rho_fixedGridRhoFastjetAll}); 
    
        const int gj = FatJet_genJetAK8Idx[l];
        const bool matched =
          gj >= 0 &&
          deltaR(FatJet_eta[l], FatJet_phi[l], GenJetAK8_eta[gj], GenJetAK8_phi[gj]) < 0.4 &&
          std::abs(jet_pt_jes - GenJetAK8_pt[gj]) < 3 * jet_resolution * jet_pt_jes;
        if (matched) {
          const double dPt = (jet_pt_jes - GenJetAK8_pt[gj]) / jet_pt_jes;
          cJER     = 1. + (jer_sf     - 1.) * dPt;
          cJERUp   = 1. + (jer_sfUp   - 1.) * dPt;
          cJERDown = 1. + (jer_sfDown - 1.) * dPt;
        } else {
          std::normal_distribution<> d(0., jet_resolution);
          rn = d(gen);
          cJER     = 1. + rn * std::sqrt(std::max(jer_sf     * jer_sf     - 1., 0.));
          cJERUp   = 1. + rn * std::sqrt(std::max(jer_sfUp   * jer_sfUp   - 1., 0.));
          cJERDown = 1. + rn * std::sqrt(std::max(jer_sfDown * jer_sfDown - 1., 0.));
        }
      }
    
      if (cJER * jet_pt_jes > 200. && regressedMass > 20.)
        selectedJets08->push_back(new jet_candidate(
          cJER * jet_pt_jes, FatJet_eta[l], FatJet_phi[l], regressedMass,
          0, year, 0, l, NtopPartons, 2, 0, regressedMass,
          (FatJet_globalParT3_TopbWev[l] + FatJet_globalParT3_TopbWmv[l]) /
          (FatJet_globalParT3_TopbWev[l] + FatJet_globalParT3_TopbWmv[l] +
           FatJet_globalParT3_QCD[l]),
          0));
    }



//    for (int l=0;l<nFatJet;l++){
//      cJER=1;cJERUp=1;cJERDown=1;	    
//      if(abs(FatJet_eta[l]) > 2.4) continue;
//      if(!passAK4PuppiJetID(FatJet_neHEF[l],FatJet_neEmEF[l],FatJet_nConstituents[l],FatJet_chHEF[l],FatJet_chMultiplicity[l],FatJet_muEF[l],FatJet_chEmEF[l])) continue;     
//      if (jetVetoMaps_H->GetBinContent(jetVetoMaps_H->GetXaxis()->FindBin(FatJet_eta[l]),jetVetoMaps_H->GetYaxis()->FindBin(FatJet_phi[l]))>0){
//	vetoMap=true;      
//        continue;
//      }	
//      NtopPartons=0;
//      for (int i=0;i<topObjects->size();i++){
//        if(deltaR((*topObjects)[i]->Eta(),(*topObjects)[i]->Phi(),FatJet_eta[l],FatJet_phi[l]) < 0.8 ) NtopPartons++;
//      }	   
//      rawMass = FatJet_mass[l] * (1.0f - FatJet_rawFactor[l]);    
//      // Calculate ParT-3 regressed mass
//      regressedMass = FatJet_globalParT3_massCorrGeneric[l] * rawMass;
//      if(data == "mc"){
//        jer_sf=uncRes.getScaleFactor({{JME::Binning::JetEta, FatJet_eta[l]}}, Variation::NOMINAL);
//        jer_sfUp=uncRes.getScaleFactor({{JME::Binning::JetEta, FatJet_eta[l]}}, Variation::UP);
//        jer_sfDown=uncRes.getScaleFactor({{JME::Binning::JetEta, FatJet_eta[l]}}, Variation::DOWN);
//        jet_resolution = resolution.getResolution({{JME::Binning::JetPt, FatJet_pt[l]}, {JME::Binning::JetEta, FatJet_eta[l]}, {JME::Binning::Rho, Rho_fixedGridRhoFastjetAll}});
//        if(FatJet_genJetAK8Idx[l]>=0 && deltaR(FatJet_eta[l],FatJet_phi[l],GenJetAK8_eta[FatJet_genJetAK8Idx[l]],GenJetAK8_phi[FatJet_genJetAK8Idx[l]]) < 0.4 && abs(FatJet_pt[l]-GenJetAK8_pt[FatJet_genJetAK8Idx[l]])<3*jet_resolution*FatJet_pt[l]){
//          cJER=1+(jer_sf-1)*((FatJet_pt[l]-GenJetAK8_pt[FatJet_genJetAK8Idx[l]])/FatJet_pt[l]);
//          cJERUp=1+(jer_sfUp-1)*((FatJet_pt[l]-GenJetAK8_pt[FatJet_genJetAK8Idx[l]])/FatJet_pt[l]);
//          cJERDown=1+(jer_sfDown-1)*((FatJet_pt[l]-GenJetAK8_pt[FatJet_genJetAK8Idx[l]])/FatJet_pt[l]);
//        }
//        else{
//          std::normal_distribution<> d(0, jet_resolution);
//          rn = d(gen);
//          cJER = 1. + rn * std::sqrt(max(jer_sf * jer_sf - 1.,0.));
//          cJERUp = 1. + rn * std::sqrt(max(jer_sfUp * jer_sfUp - 1.,0.));
//          cJERDown = 1. +  rn * std::sqrt(max(jer_sfDown * jer_sfDown - 1.,0.));
//        }
//      }	
//      if(cJER*FatJet_pt[l]>200 && regressedMass > 20) selectedJets08->push_back(new jet_candidate(cJER*FatJet_pt[l],FatJet_eta[l],FatJet_phi[l],regressedMass,0, year,0,l,NtopPartons,2,0, regressedMass, (FatJet_globalParT3_TopbWev[l]+FatJet_globalParT3_TopbWmv[l])/(FatJet_globalParT3_TopbWev[l]+FatJet_globalParT3_TopbWmv[l]+FatJet_globalParT3_QCD[l]), 0));	    
//    }
//*******************************************************************************
//jets
    selectedJets = new std::vector<jet_candidate*>();
    JECsysUp = new std::vector<std::vector<jet_candidate*>>(nsrc + 1);
    JECsysDown = new std::vector<std::vector<jet_candidate*>>(nsrc + 1);
    MetJECsysUp = new std::vector<float>(nsrc + 1, 0.0f);
    MetJECsysDown = new std::vector<float>(nsrc + 1, 0.0f);
    MetPhiJECsysUp = new std::vector<float>(nsrc + 1, 0.0f);
    MetPhiJECsysDown = new std::vector<float>(nsrc + 1, 0.0f);
    std::vector<float> dpxUp(nsrc + 1, 0.0f);
    std::vector<float> dpyUp(nsrc + 1, 0.0f);
    std::vector<float> dpxDown(nsrc + 1, 0.0f);
    std::vector<float> dpyDown(nsrc + 1, 0.0f);
    for (int l=0;l<nJet;l++){
      if(abs(Jet_eta[l]) >= 2.4) continue;
      if(!passAK4PuppiJetID(Jet_neHEF[l],Jet_neEmEF[l],Jet_nConstituents[l],Jet_chHEF[l],Jet_chMultiplicity[l],Jet_muEF[l],Jet_chEmEF[l])) continue;      
      if (jetVetoMaps_H->GetBinContent(jetVetoMaps_H->GetXaxis()->FindBin(Jet_eta[l]),jetVetoMaps_H->GetYaxis()->FindBin(Jet_phi[l]))>0) continue;
//      cJER=1;cJERUp=1;cJERDown=1; 
      jetlepfail = false;
      for (int i=0;i<selectedNonIsoLeptons->size();i++){
        if(deltaR((*selectedNonIsoLeptons)[i]->eta_,(*selectedNonIsoLeptons)[i]->phi_,Jet_eta[l],Jet_phi[l]) < 0.8 ) jetlepfail=true;
      }
      if(jetlepfail) continue;
      jetlepfail = false;
      for (int i=0;i<selectedJets08->size();i++){
        if(deltaR((*selectedJets08)[i]->eta_,(*selectedJets08)[i]->phi_,Jet_eta[l],Jet_phi[l]) < 0.8 ) jetlepfail=true;
      }
      if(jetlepfail) continue;
      JecApplication::JesInputs jesIn{
          Jet_pt[l],//jet_pt_nano,
          Jet_eta[l],//jet_eta,
          Jet_phi[l],//jet_phi,
          Jet_area[l],//jet_area,
          Rho_fixedGridRhoFastjetAll,//rho,
          Jet_rawFactor[l] //jet_rawFactor
      };
      if(data == "mc"){
        jesFactorNom = apAK4.jesFactorNominal(jesIn);
        jet_pt_jes   = Jet_pt[l] * jesFactorNom;
      }
      else{
        jesFactorNom = apDataAK4.jesFactorNominal(jesIn);
        jet_pt_jes   = Jet_pt[l] * jesFactorNom ;
      }      
//      if(data == "mc"){
//        jer_sf=uncRes.getScaleFactor({{JME::Binning::JetEta, Jet_eta[l]}}, Variation::NOMINAL); 
//        jer_sfUp=uncRes.getScaleFactor({{JME::Binning::JetEta, Jet_eta[l]}}, Variation::UP);
//        jer_sfDown=uncRes.getScaleFactor({{JME::Binning::JetEta, Jet_eta[l]}}, Variation::DOWN);
//        jet_resolution = resolution.getResolution({{JME::Binning::JetPt, Jet_pt[l]}, {JME::Binning::JetEta, Jet_eta[l]}, {JME::Binning::Rho, fixedGridRhoFastjetAll}});
//        if(Jet_genJetIdx[l]>=0){
//          cJER=1+(jer_sf-1)*((Jet_pt[l]-GenJet_pt[Jet_genJetIdx[l]])/Jet_pt[l]);
//          cJERUp=1+(jer_sfUp-1)*((Jet_pt[l]-GenJet_pt[Jet_genJetIdx[l]])/Jet_pt[l]);
//          cJERDown=1+(jer_sfDown-1)*((Jet_pt[l]-GenJet_pt[Jet_genJetIdx[l]])/Jet_pt[l]);
//        }
//        else{
//          std::normal_distribution<> d(0, jet_resolution);
//	  rn = d(gen);
//          cJER = 1. + rn * std::sqrt(max(jer_sf * jer_sf - 1.,0.));
//          cJERUp = 1. + rn * std::sqrt(max(jer_sfUp * jer_sfUp - 1.,0.));
//          cJERDown = 1. +  rn * std::sqrt(max(jer_sfDown * jer_sfDown - 1.,0.));
//        }
      if(jet_pt_jes>30) selectedJets->push_back(new jet_candidate(jet_pt_jes,Jet_eta[l],Jet_phi[l],Jet_mass[l],Jet_btagUParTAK4B[l], year,Jet_partonFlavour[l],l,0,0,0, 0, 0, 0));        
//        if(cJER*Jet_pt[l]>30 && !(Jet_puId[l]<1 && cJER*Jet_pt[l]<50))  selectedJets->push_back(new jet_candidate(cJER*Jet_pt[l],Jet_eta[l],Jet_phi[l],Jet_mass[l],Jet_btagDeepFlavB[l], year,Jet_partonFlavour[l]));
//        if (cJERUp*Jet_pt[l]>30  && !(Jet_puId[l]<1 && cJERUp*Jet_pt[l]<50)) {
//          (*JECsysUp)[nsrc].push_back(new jet_candidate(cJERUp*Jet_pt[l],Jet_eta[l],Jet_phi[l],Jet_mass[l],Jet_btagDeepFlavB[l], year,Jet_partonFlavour[l]));
//          dpxUp[nsrc] += cJERUp*Jet_pt[l]*std::cos(Jet_phi[l]) - cJER*Jet_pt[l]*std::cos(Jet_phi[l]);
//          dpyUp[nsrc] += cJERUp*Jet_pt[l]*std::sin(Jet_phi[l]) - cJER*Jet_pt[l]*std::sin(Jet_phi[l]); 
//        }
//        if (cJERDown*Jet_pt[l]>30  && !(Jet_puId[l]<1 && cJERDown*Jet_pt[l]<50)) {
//          (*JECsysDown)[nsrc].push_back(new jet_candidate(cJERDown*Jet_pt[l],Jet_eta[l],Jet_phi[l],Jet_mass[l],Jet_btagDeepFlavB[l], year,Jet_partonFlavour[l]));
//          dpxDown[nsrc] += cJERDown*Jet_pt[l]*std::cos(Jet_phi[l]) - cJER*Jet_pt[l]*std::cos(Jet_phi[l]);
//          dpyDown[nsrc] += cJERDown*Jet_pt[l]*std::sin(Jet_phi[l]) - cJER*Jet_pt[l]*std::sin(Jet_phi[l]);
//        }
//
//        if(cJER*Jet_pt[l]>30 && Jet_puId[l]>=1 && cJER*Jet_pt[l] <50){
//          nominalWeights[getVecPos(sys,"JetPuID")] = nominalWeights[getVecPos(sys,"JetPuID")] * csetJetPuID->evaluate({Jet_eta[l],cJER*Jet_pt[l],"nom","L"});
////it is strange that up and down values are the same
//          sysUpWeights[getVecPos(sys,"JetPuID")] = sysUpWeights[getVecPos(sys,"JetPuID")] * (csetJetPuID->evaluate({Jet_eta[l],cJER*Jet_pt[l],"nom","L"}) +abs(1-csetJetPuID->evaluate({Jet_eta[l],cJER*Jet_pt[l],"up","L"})));
//          sysDownWeights[getVecPos(sys,"JetPuID")] = sysDownWeights[getVecPos(sys,"JetPuID")] * (csetJetPuID->evaluate({Jet_eta[l],cJER*Jet_pt[l],"nom","L"}) -abs(1-csetJetPuID->evaluate({Jet_eta[l],cJER*Jet_pt[l],"down","L"})));
//        }
//        for (int n=0;n<nsrc;++n){
//          vsrc[n]->setJetPt(Jet_pt[l]);
//          vsrc[n]->setJetEta(Jet_eta[l]);
//          jesVar = vsrc[n]->getUncertainty(true);
//          if ((1+jesVar)*cJER*Jet_pt[l]>30 && !(Jet_puId[l]<1 && (1+jesVar)*cJER*Jet_pt[l]<50)){
//            (*JECsysUp)[n].push_back(new jet_candidate((1+jesVar)*cJER*Jet_pt[l],Jet_eta[l],Jet_phi[l],Jet_mass[l],Jet_btagDeepFlavB[l], year,Jet_partonFlavour[l]));
//            dpxUp[n] += (1+jesVar)*cJER*Jet_pt[l]*std::cos(Jet_phi[l]) - cJER*Jet_pt[l]*std::cos(Jet_phi[l]);
//            dpyUp[n] += (1+jesVar)*cJER*Jet_pt[l]*std::sin(Jet_phi[l]) - cJER*Jet_pt[l]*std::sin(Jet_phi[l]);
//          }
//          if ((1-jesVar)*cJER*Jet_pt[l]>30 && !(Jet_puId[l]<1 && (1-jesVar)*cJER*Jet_pt[l]<50)){
//            (*JECsysDown)[n].push_back(new jet_candidate((1-jesVar)*cJER*Jet_pt[l],Jet_eta[l],Jet_phi[l],Jet_mass[l],Jet_btagDeepFlavB[l], year,Jet_partonFlavour[l]));
//            dpxDown[n] += (1-jesVar)*cJER*Jet_pt[l]*std::cos(Jet_phi[l]) - cJER*Jet_pt[l]*std::cos(Jet_phi[l]);
//            dpyDown[n] +=  (1-jesVar)*cJER*Jet_pt[l]*std::sin(Jet_phi[l]) - cJER*Jet_pt[l]*std::sin(Jet_phi[l]);
//          }
//        }
//      }
//      if(data == "data" && Jet_pt[l] >30){
//        if(Jet_puId[l]<1 && Jet_pt[l]<50) continue;
//        selectedJets->push_back(new jet_candidate(Jet_pt[l],Jet_eta[l],Jet_phi[l],Jet_mass[l],Jet_btagDeepFlavB[l],year,0));
//      }
    }
//    
//    for (int n=0;n<nsrc+1;++n){
//     (*MetJECsysUp)[n] = sqrt( pow(MET_pt * cos(MET_phi) - dpxUp[n], 2) + pow(MET_pt * sin(MET_phi) - dpyUp[n], 2) );
//     (*MetJECsysDown)[n] = sqrt( pow(MET_pt * cos(MET_phi) - dpxDown[n], 2) + pow(MET_pt * sin(MET_phi) - dpyDown[n], 2) );
//
//     (*MetPhiJECsysUp)[n] = std::atan2(MET_pt * sin(MET_phi) - dpyUp[n], MET_pt * cos(MET_phi) - dpxUp[n]);
//     (*MetPhiJECsysDown)[n] = std::atan2(MET_pt * sin(MET_phi) - dpyDown[n], MET_pt * cos(MET_phi) - dpxDown[n]);
//    }
//
//    sort(selectedJets->begin(), selectedJets->end(), ComparePtJet);
//    for (int n=0;n<nsrc+1;++n){
//      sort((*JECsysUp)[n].begin(), (*JECsysUp)[n].end(), ComparePtJet);
//      sort((*JECsysDown)[n].begin(), (*JECsysDown)[n].end(), ComparePtJet);
//    }
//
//// Btag SF
    for (int l=0;l<selectedJets->size();l++){
      if(data == "data") continue;
      if((*selectedJets)[l]->pt_<30) continue;
      BJetSF=csetBcJetSF->evaluate({"central", "M", 5, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      CJetSF=csetBcJetSF->evaluate({"central", "M", 4, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      LJetSF=csetLightJetSF->evaluate({"central", "M", 0, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
      BJetEff=scale_factor(btagEff_b_H, (*selectedJets)[l]->pt_, abs((*selectedJets)[l]->eta_),"central", true, false);
      CJetEff=scale_factor(btagEff_c_H, (*selectedJets)[l]->pt_, abs((*selectedJets)[l]->eta_),"central", true, false);
      LJetEff=scale_factor(btagEff_udsg_H, (*selectedJets)[l]->pt_, abs((*selectedJets)[l]->eta_),"central", true, false);

//      BJetSF_UpCorr=csetBcJetSF->evaluate({"up_correlated", "M", 5, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
//      CJetSF_UpCorr=csetBcJetSF->evaluate({"up_correlated", "M", 4, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
//      LJetSF_UpCorr=csetLightJetSF->evaluate({"up_correlated", "M", 0, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
//      BJetSF_UpUnCorr=csetBcJetSF->evaluate({"up_uncorrelated", "M", 5, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
//      CJetSF_UpUnCorr=csetBcJetSF->evaluate({"up_uncorrelated", "M", 4, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
//      LJetSF_UpUnCorr=csetLightJetSF->evaluate({"up_uncorrelated", "M", 0, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
//      BJetSF_DownCorr=csetBcJetSF->evaluate({"down_correlated", "M", 5, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
//      CJetSF_DownCorr=csetBcJetSF->evaluate({"down_correlated", "M", 4, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
//      LJetSF_DownCorr=csetLightJetSF->evaluate({"down_correlated", "M", 0, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
//      BJetSF_DownUnCorr=csetBcJetSF->evaluate({"down_uncorrelated", "M", 5, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
//      CJetSF_DownUnCorr=csetBcJetSF->evaluate({"down_uncorrelated", "M", 4, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
//      LJetSF_DownUnCorr=csetLightJetSF->evaluate({"down_uncorrelated", "M", 0, abs((*selectedJets)[l]->eta_),(*selectedJets)[l]->pt_});
//b-quark
      if( abs((*selectedJets)[l]->flavor_) == 5){
        if( (*selectedJets)[l]->btag_ ) {
          P_bjet_mc = P_bjet_mc * BJetEff;
          nominalWeights[getVecPos(sys,"bcTagSfCorr")] = nominalWeights[getVecPos(sys,"bcTagSfCorr")] * BJetEff * BJetSF;
//          sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfCorr")] * BJetEff * BJetSF_UpCorr;
//          sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfCorr")] * BJetEff * BJetSF_DownCorr;
          nominalWeights[getVecPos(sys,"LTagSfCorr")] = nominalWeights[getVecPos(sys,"LTagSfCorr")] * BJetEff * BJetSF;
//          sysUpWeights[getVecPos(sys,"LTagSfCorr")] = sysUpWeights[getVecPos(sys,"LTagSfCorr")] * BJetEff * BJetSF;
//          sysDownWeights[getVecPos(sys,"LTagSfCorr")] = sysDownWeights[getVecPos(sys,"LTagSfCorr")] * BJetEff * BJetSF;
//
          nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] * BJetEff * BJetSF;
//          sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] * BJetEff * BJetSF_UpUnCorr;
//          sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] * BJetEff * BJetSF_DownUnCorr;
          nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = nominalWeights[getVecPos(sys,"LTagSfUnCorr")] * BJetEff * BJetSF;
//          sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] * BJetEff * BJetSF;
//          sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] * BJetEff * BJetSF;
        }
        if( !(*selectedJets)[l]->btag_ ) {
          P_bjet_mc = P_bjet_mc * (1 - BJetEff);
          nominalWeights[getVecPos(sys,"bcTagSfCorr")] = nominalWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (BJetEff * BJetSF));
//          sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (BJetEff * BJetSF_UpCorr));
//          sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (BJetEff * BJetSF_DownCorr));
          nominalWeights[getVecPos(sys,"LTagSfCorr")] = nominalWeights[getVecPos(sys,"LTagSfCorr")]* (1- (BJetEff * BJetSF));
//          sysUpWeights[getVecPos(sys,"LTagSfCorr")] = sysUpWeights[getVecPos(sys,"LTagSfCorr")]* (1- (BJetEff * BJetSF));
//          sysDownWeights[getVecPos(sys,"LTagSfCorr")] = sysDownWeights[getVecPos(sys,"LTagSfCorr")]* (1- (BJetEff * BJetSF));
//
          nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = nominalWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (BJetEff * BJetSF));
//          sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (BJetEff * BJetSF_UpUnCorr));
//          sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (BJetEff * BJetSF_DownUnCorr));
          nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = nominalWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (BJetEff * BJetSF));
//          sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (BJetEff * BJetSF));
//          sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (BJetEff * BJetSF));
        }
      }
//c-quark
      if( abs((*selectedJets)[l]->flavor_) == 4){
        if( (*selectedJets)[l]->btag_) {
          P_bjet_mc = P_bjet_mc * CJetEff;
          nominalWeights[getVecPos(sys,"bcTagSfCorr")] = nominalWeights[getVecPos(sys,"bcTagSfCorr")] * CJetEff * CJetSF;
//          sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfCorr")] * CJetEff * CJetSF_UpCorr;
//          sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfCorr")] * CJetEff * CJetSF_DownCorr;
          nominalWeights[getVecPos(sys,"LTagSfCorr")] = nominalWeights[getVecPos(sys,"LTagSfCorr")] * CJetEff * CJetSF;
//          sysUpWeights[getVecPos(sys,"LTagSfCorr")] = sysUpWeights[getVecPos(sys,"LTagSfCorr")] * CJetEff * CJetSF;
//          sysDownWeights[getVecPos(sys,"LTagSfCorr")] = sysDownWeights[getVecPos(sys,"LTagSfCorr")] * CJetEff * CJetSF;
//
          nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] * CJetEff * CJetSF;
//          sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] * CJetEff * CJetSF_UpUnCorr;
//          sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] * CJetEff * CJetSF_DownUnCorr;
          nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = nominalWeights[getVecPos(sys,"LTagSfUnCorr")] * CJetEff * CJetSF;
//          sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] * CJetEff * CJetSF;
//          sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] * CJetEff * CJetSF;
        }
        if( !(*selectedJets)[l]->btag_ ) {
          P_bjet_mc = P_bjet_mc * (1 - CJetEff);
          nominalWeights[getVecPos(sys,"bcTagSfCorr")] = nominalWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (CJetEff * CJetSF));
//          sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (CJetEff * CJetSF_UpCorr));
//          sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (CJetEff * CJetSF_DownCorr));
          nominalWeights[getVecPos(sys,"LTagSfCorr")] = nominalWeights[getVecPos(sys,"LTagSfCorr")]* (1- (CJetEff * CJetSF));
//          sysUpWeights[getVecPos(sys,"LTagSfCorr")] = sysUpWeights[getVecPos(sys,"LTagSfCorr")]* (1- (CJetEff * CJetSF));
//          sysDownWeights[getVecPos(sys,"LTagSfCorr")] = sysDownWeights[getVecPos(sys,"LTagSfCorr")]* (1- (CJetEff * CJetSF));
//
          nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = nominalWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (CJetEff * CJetSF));
//          sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (CJetEff * CJetSF_UpUnCorr));
//          sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (CJetEff * CJetSF_DownUnCorr));
          nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = nominalWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (CJetEff * CJetSF));
//          sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (CJetEff * CJetSF));
//          sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (CJetEff * CJetSF));
        }
      }

//light-quark
      if( abs((*selectedJets)[l]->flavor_) != 4 && abs((*selectedJets)[l]->flavor_) != 5){
        if( (*selectedJets)[l]->btag_) {
          P_bjet_mc = P_bjet_mc * LJetEff;
          nominalWeights[getVecPos(sys,"bcTagSfCorr")] = nominalWeights[getVecPos(sys,"bcTagSfCorr")]* LJetEff * LJetSF;
//          sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfCorr")]* LJetEff * LJetSF;
//          sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfCorr")]* LJetEff * LJetSF;
          nominalWeights[getVecPos(sys,"LTagSfCorr")] = nominalWeights[getVecPos(sys,"LTagSfCorr")] * LJetEff * LJetSF;
//          sysUpWeights[getVecPos(sys,"LTagSfCorr")] = sysUpWeights[getVecPos(sys,"LTagSfCorr")] * LJetEff * LJetSF_UpCorr;
//          sysDownWeights[getVecPos(sys,"LTagSfCorr")] = sysDownWeights[getVecPos(sys,"LTagSfCorr")] * LJetEff * LJetSF_DownCorr;
//
          nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = nominalWeights[getVecPos(sys,"bcTagSfUnCorr")]* LJetEff * LJetSF;
//          sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")]* LJetEff * LJetSF;
//          sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")]* LJetEff * LJetSF;
          nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = nominalWeights[getVecPos(sys,"LTagSfUnCorr")] * LJetEff * LJetSF;
//          sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] * LJetEff * LJetSF_UpUnCorr;
//          sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] * LJetEff * LJetSF_DownUnCorr;
        }
        if( !(*selectedJets)[l]->btag_ ) {
          P_bjet_mc = P_bjet_mc * (1 - LJetEff);
          nominalWeights[getVecPos(sys,"bcTagSfCorr")] = nominalWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (LJetEff * LJetSF));
//          sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (LJetEff * LJetSF));
//          sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfCorr")]* (1- (LJetEff * LJetSF));
          nominalWeights[getVecPos(sys,"LTagSfCorr")] = nominalWeights[getVecPos(sys,"LTagSfCorr")]* (1- (LJetEff * LJetSF));
//          sysUpWeights[getVecPos(sys,"LTagSfCorr")] = sysUpWeights[getVecPos(sys,"LTagSfCorr")]* (1- (LJetEff * LJetSF_UpCorr));
//          sysDownWeights[getVecPos(sys,"LTagSfCorr")] = sysDownWeights[getVecPos(sys,"LTagSfCorr")]* (1- (LJetEff * LJetSF_DownCorr));
//
          nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = nominalWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (LJetEff * LJetSF));
//          sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (LJetEff * LJetSF));
//          sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")]* (1- (LJetEff * LJetSF));
          nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = nominalWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (LJetEff * LJetSF));
//          sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (LJetEff * LJetSF_UpUnCorr));
//          sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"LTagSfUnCorr")]* (1- (LJetEff * LJetSF_DownUnCorr));
        }
      }
    }
//    if (P_bjet_mc>0 && isfinite(nominalWeights[getVecPos(sys,"bcTagSfCorr")]) && isfinite(nominalWeights[getVecPos(sys,"LTagSfCorr")]) && isfinite(sysUpWeights[getVecPos(sys,"LTagSfCorr")]) && isfinite(sysDownWeights[getVecPos(sys,"LTagSfCorr")])){
    if (P_bjet_mc>0 && isfinite(nominalWeights[getVecPos(sys,"bcTagSfCorr")])&& isfinite(nominalWeights[getVecPos(sys,"LTagSfCorr")])){    
      nominalWeights[getVecPos(sys,"bcTagSfCorr")] = nominalWeights[getVecPos(sys,"bcTagSfCorr")]/P_bjet_mc;
//      sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfCorr")]/P_bjet_mc;
//      sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfCorr")]/P_bjet_mc;
      nominalWeights[getVecPos(sys,"LTagSfCorr")] = nominalWeights[getVecPos(sys,"LTagSfCorr")]/P_bjet_mc;
//      sysUpWeights[getVecPos(sys,"LTagSfCorr")] = sysUpWeights[getVecPos(sys,"LTagSfCorr")]/P_bjet_mc;
//      sysDownWeights[getVecPos(sys,"LTagSfCorr")] = sysDownWeights[getVecPos(sys,"LTagSfCorr")]/P_bjet_mc;
//  
      nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = nominalWeights[getVecPos(sys,"bcTagSfUnCorr")]/P_bjet_mc;
//      sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")]/P_bjet_mc;
//      sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")]/P_bjet_mc;
      nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = nominalWeights[getVecPos(sys,"LTagSfUnCorr")]/P_bjet_mc;
//      sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = sysUpWeights[getVecPos(sys,"LTagSfUnCorr")]/P_bjet_mc;
//      sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = sysDownWeights[getVecPos(sys,"LTagSfUnCorr")]/P_bjet_mc;
    }
    else{
      cout<<"Warning: b-tagging eff or SF or infinit or b-jet prob in data is zero "<<endl;
      nominalWeights[getVecPos(sys,"bcTagSfCorr")] = 1;
//      sysUpWeights[getVecPos(sys,"bcTagSfCorr")] = 1;
//      sysDownWeights[getVecPos(sys,"bcTagSfCorr")] = 1;
      nominalWeights[getVecPos(sys,"LTagSfCorr")] = 1;
//      sysUpWeights[getVecPos(sys,"LTagSfCorr")] = 1;
//      sysDownWeights[getVecPos(sys,"LTagSfCorr")] = 1;
//
      nominalWeights[getVecPos(sys,"bcTagSfUnCorr")] = 1;
//      sysUpWeights[getVecPos(sys,"bcTagSfUnCorr")] = 1;
//      sysDownWeights[getVecPos(sys,"bcTagSfUnCorr")] = 1;
      nominalWeights[getVecPos(sys,"LTagSfUnCorr")] = 1;
//      sysUpWeights[getVecPos(sys,"LTagSfUnCorr")] = 1;
//      sysDownWeights[getVecPos(sys,"LTagSfUnCorr")] = 1;
    }      

//
////PU reweighting
    if(data == "mc"){
      nominalWeights[getVecPos(sys,"pu")] = csetPu->evaluate({Pileup_nTrueInt, "nominal"});
    }	      
//    if (data == "mc" && year == "2016preVFP") {
//      nominalWeights[getVecPos(sys,"pu")] = wPU.PU_2016preVFP(int(Pileup_nTrueInt),"nominal");
//      sysUpWeights[getVecPos(sys,"pu")] = wPU.PU_2016preVFP(int(Pileup_nTrueInt),"up");
//      sysDownWeights[getVecPos(sys,"pu")] = wPU.PU_2016preVFP(int(Pileup_nTrueInt),"down");
//    }
//    if (data == "mc" && year == "2016postVFP") {
//      nominalWeights[getVecPos(sys,"pu")] = wPU.PU_2016postVFP(int(Pileup_nTrueInt),"nominal");
//      sysUpWeights[getVecPos(sys,"pu")] = wPU.PU_2016postVFP(int(Pileup_nTrueInt),"up");
//      sysDownWeights[getVecPos(sys,"pu")] = wPU.PU_2016postVFP(int(Pileup_nTrueInt),"down");
//    }
//    if (data == "mc" && year == "2017") {
//      nominalWeights[getVecPos(sys,"pu")] = wPU.PU_2017(int(Pileup_nTrueInt),"nominal");
//      sysUpWeights[getVecPos(sys,"pu")] = wPU.PU_2017(int(Pileup_nTrueInt),"up");
//      sysDownWeights[getVecPos(sys,"pu")] = wPU.PU_2017(int(Pileup_nTrueInt),"down");
//    }
//    if (data == "mc" && year == "2018") {
//      nominalWeights[getVecPos(sys,"pu")] = wPU.PU_2018(int(Pileup_nTrueInt),"nominal");
//      sysUpWeights[getVecPos(sys,"pu")] = wPU.PU_2018(int(Pileup_nTrueInt),"up");
//      sysDownWeights[getVecPos(sys,"pu")] = wPU.PU_2018(int(Pileup_nTrueInt),"down");
//    }
//
//    if (data == "mc" && year != "2018") {
//      nominalWeights[getVecPos(sys,"prefiring")] = L1PreFiringWeight_Nom;
//      sysUpWeights[getVecPos(sys,"prefiring")] = L1PreFiringWeight_Up;
//      sysDownWeights[getVecPos(sys,"prefiring")] = L1PreFiringWeight_Dn;
//    }  

  for (size_t l = 0; l < selectedJets08->size(); ++l) {
    auto *jet = (*selectedJets08)[l];
    if(jethasTopB(jet->eta_,jet->phi_)){
      jet->bIndex_ = jet->indice_; 
      jet->selectedBIndex_ = l;
    }      
    for (size_t i = 0; i < selectedNonIsoLeptons->size(); ++i) {
      if(deltaR(jet->eta_, jet->phi_, (*selectedNonIsoLeptons)[i]->eta_, (*selectedNonIsoLeptons)[i]->phi_) < 0.8) {
        jet->lepFlavor_ = (*selectedNonIsoLeptons)[i]->lep_;
        jet->lepIndex_ = (*selectedNonIsoLeptons)[i]->indice_;
        jet->selectedLepIndex_ = i;
        break;
      }
    }
  }

  for (size_t l = 0; l < selectedJets08All->size(); ++l) {
    auto *jet = (*selectedJets08All)[l];
    if(jethasTopB(jet->eta_,jet->phi_)){
      jet->bIndex_ = jet->indice_;
      jet->selectedBIndex_ = l;
    }
    for (size_t i = 0; i < selectedNonIsoLeptons->size(); ++i) {
      if(deltaR(jet->eta_, jet->phi_, (*selectedNonIsoLeptons)[i]->eta_, (*selectedNonIsoLeptons)[i]->phi_) < 0.8) {
        jet->lepFlavor_ = (*selectedNonIsoLeptons)[i]->lep_;
        jet->lepIndex_ = (*selectedNonIsoLeptons)[i]->indice_;
        jet->selectedLepIndex_ = i;
        break;
      }
    }
  }

    // calculate the BDT output per jet and set it (default is zero)
  // please note that this part works only after training the final top BDT
  std::vector<Float_t> probs;
  for (size_t l = 0; l < selectedJets08->size(); ++l) {
    auto *jet = (*selectedJets08)[l];
    jet->topTagBDT_=0;
    if (jet->lepIndex_<0) continue;
    globalParT3_QCD_=FatJet_globalParT3_QCD[jet->indice_];
    jetSubJet_btagUParTAK4B_ = max(SubJet_btagUParTAK4B[FatJet_subJetIdx1[jet->indice_]],SubJet_btagUParTAK4B[FatJet_subJetIdx2[jet->indice_]]);
    if(jet->lepFlavor_==1){
      lepPtOjetPt_=Electron_pt[jet->lepIndex_]/jet->pt_;	    
      lepIso_= Electron_miniPFRelIso_all[jet->lepIndex_];
      globalParT3_TopbWlv_=FatJet_globalParT3_TopbWev[jet->indice_];
      MVA_lepPtOjetPt=lepPtOjetPt_;
      MVA_globalParT3_TopbWlv=globalParT3_TopbWlv_;
      MVA_globalParT3_QCD=globalParT3_QCD_;
      MVA_lepIso=lepIso_;
      MVA_jetSubJet_btagUParTAK4B=jetSubJet_btagUParTAK4B_;
      probs = readerMVAtopTagEle->EvaluateMulticlass("BDT::BDT");
      jet->topTagBDT_=probs[0];
    }
    if(jet->lepFlavor_==10){
      lepPtOjetPt_=Muon_pt[jet->lepIndex_]/jet->pt_;	    
      lepIso_= Muon_miniPFRelIso_all[jet->lepIndex_];
      globalParT3_TopbWlv_=FatJet_globalParT3_TopbWmv[jet->indice_];
      MVA_lepPtOjetPt=lepPtOjetPt_;
      MVA_globalParT3_TopbWlv=globalParT3_TopbWlv_;
      MVA_globalParT3_QCD=globalParT3_QCD_;
      MVA_lepIso=lepIso_;
      MVA_jetSubJet_btagUParTAK4B=jetSubJet_btagUParTAK4B_;
      probs = readerMVAtopTagMu->EvaluateMulticlass("BDT::BDT");
      jet->topTagBDT_=probs[0];
    }
  }
  for (size_t l = 0; l < selectedJets08->size(); ++l) {
    if(data == "data") continue;	 
    bool top=false; 
    auto *jet = (*selectedJets08)[l];
    if(jet->lepFlavor_ == 1) top = isFromTop(Electron_genPartIdx[jet->lepIndex_]);
    if(jet->lepFlavor_ == 10) top = isFromTop(Muon_genPartIdx[jet->lepIndex_]);
    if(jet->lepFlavor_ == 1 && jet->istop(jet->topTagBDT_,year) && top) nominalWeights[getVecPos(sys,"topTagSF")] = nominalWeights[getVecPos(sys,"topTagSF")]*scale_factor1D(Sf_topTagEff_ele_H,jet->pt_,"central");
    if(jet->lepFlavor_ == 10 && jet->istop(jet->topTagBDT_,year) && top) nominalWeights[getVecPos(sys,"topTagSF")] = nominalWeights[getVecPos(sys,"topTagSF")]*scale_factor1D(Sf_topTagEff_mu_H,jet->pt_,"central");
  }
}


void MyAnalysis::objectSelectionEnd(){
   for (int l=0;l<selectedIsoLeptons->size();l++){
   delete (*selectedIsoLeptons)[l];
   }
   selectedIsoLeptons->clear();
   selectedIsoLeptons->shrink_to_fit();
   delete selectedIsoLeptons;
   for (int l=0;l<selectedOldIsoLeptons->size();l++){
   delete (*selectedOldIsoLeptons)[l];
   }
   selectedOldIsoLeptons->clear();
   selectedOldIsoLeptons->shrink_to_fit();
   delete selectedOldIsoLeptons;

   for (int l=0;l<selectedJets->size();l++){
     delete (*selectedJets)[l];
   }
   selectedJets->clear();
   selectedJets->shrink_to_fit();
   delete selectedJets;

   for (int l=0;l<selectedJets08->size();l++){
     delete (*selectedJets08)[l];
   }
   selectedJets08->clear();
   selectedJets08->shrink_to_fit();
   delete selectedJets08;

   for (int l=0;l<selectedJets08All->size();l++){
     delete (*selectedJets08All)[l];
   }
   selectedJets08All->clear();
   selectedJets08All->shrink_to_fit();
   delete selectedJets08All;

   for (int l=0;l<topObjects->size();l++){
     delete (*topObjects)[l];
   }
   topObjects->clear();
   topObjects->shrink_to_fit();
   delete topObjects;	

   for (int l=0;l<selectedLooseLeptons->size();l++){
     delete (*selectedLooseLeptons)[l];
   }
   selectedLooseLeptons->clear();
   selectedLooseLeptons->shrink_to_fit();
   delete selectedLooseLeptons;

   for (int l=0;l<Z_P->size();l++){
   delete (*Z_P)[l];
   }
   Z_P->clear();
   Z_P->shrink_to_fit();
   delete Z_P;

   for (int l=0;l<Z_FP->size();l++){
   delete (*Z_FP)[l];
   }
   Z_FP->clear();
   Z_FP->shrink_to_fit();
   delete Z_FP;

//   cleanVec (selectedJetsJerUp);
//   cleanVec (selectedJetsJerDown);

   for (int l=0;l<JECsysUp->size();l++){
     for (int n=0;n<(*JECsysUp)[l].size();n++){
       delete (*JECsysUp)[l][n];
     }
   }
   for (int l=0;l<JECsysDown->size();l++){
     for (int n=0;n<(*JECsysDown)[l].size();n++){
       delete (*JECsysDown)[l][n];
     }
   }
   JECsysUp->clear();
   JECsysUp->shrink_to_fit();
   delete JECsysUp;
   JECsysDown->clear();
   JECsysDown->shrink_to_fit();
   delete JECsysDown;

}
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



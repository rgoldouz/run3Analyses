#include "MyAnalysis.h"
#include <iostream>
#include <string>
#include <cmath>
#include <vector>
#include <random>

void MyAnalysis::correction_init(){
  cout<<"Start initiating JES, JER, and lepton scale/smearing corrections"<<endl;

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
  for (const auto& [dataYear, era] : dataYearsEras) {
    if (dataYear == year) {
        dataEra=era;
        break;
    }
  }

  double jesFactorNom;
  double jet_pt_jes;
  cfg = &(JecConfigReader::JecConfig::defaultInstance());
  jesUncAK4 = cfg->getJesUncSetsMcAK4Ref(year);
  jesUncAK8 = cfg->getJesUncSetsMcAK8Ref(year);
  reducedMapAk4 = jesUncAK4.reduced;
  reducedMapAk8 = jesUncAK8.reduced;
  totalMapAk4 = jesUncAK4.total;
  totalMapAk8 = jesUncAK8.total;
  jesRefsAk4.reserve(srcnames.size()); // Optional but good for memory efficiency

  for (const auto& name : srcnames) {
    auto it = reducedMapAk4.find(name);
    if (it != reducedMapAk4.end()) {
      jesRefsAk4.push_back(it->second);
    } else {
      std::cerr << "Warning: correction for Ak4 " << name << " not found in map!" << std::endl;
    }
  }

  for (const auto& name : srcnames) {
    auto it = reducedMapAk8.find(name);
    if (it != reducedMapAk8.end()) {
      jesRefsAk8.push_back(it->second);
    } else {
      std::cerr << "Warning: correction for Ak8 " << name << " not found in map!" << std::endl;
    }
  }

  auto it = totalMapAk4.find("CMS_scale_j_Total");
  jesTotalRefsAk4 = it->second;
  it = totalMapAk8.find("CMS_scale_j_Total");
  jesTotalRefsAk8 = it->second;

//  for (const auto& [name, ref] : reducedMapAk8) {
//    std::cout << name << std::endl;
//  }
  
  lastRun = 0;
  apAK4 = std::make_unique<JecApplication::Applier>(JecApplication::Applier::McAK4(*cfg, year, print));
  apAK8 = std::make_unique<JecApplication::Applier>(JecApplication::Applier::McAK8(*cfg, year, print));

  cout<<"End initiating JES, JER, and lepton scale/smearing corrections"<<endl;
}

void MyAnalysis::correction_analysis(){

  //apply electron scale smearing correction
  Electron_pt_corr.clear();
  Electron_pt_corr.reserve(nElectron);
  for (int i = 0; i < nElectron; i++) {
    if (Electron_pt[i]<20) {
      Electron_pt_corr.push_back(0);
    }
    else{
      auto corr = correction_egmScaleAndSmearing(i);
      Electron_pt_corr.push_back(corr.pt_corrected);
    }
  }	

  //apply the latest jet energy correction
  if (data == "data" && run != lastRun) {
      apDataAK4 = std::make_unique<JecApplication::Applier>(
          JecApplication::Applier::DataAK4(*cfg, year, dataEra, print, run)
      );
      apDataAK8 = std::make_unique<JecApplication::Applier>(
          JecApplication::Applier::DataAK8(*cfg, year, dataEra, print, run)
      );
      lastRun = run;
  }


  double jesFactorNom;
  double jet_pt_jes;

  int nSys = srcnames.size(); // Number of systematic sources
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
  //Ak8 jets///////////////////////////////////////////////////////////////////////////// 
  JecApplication::MetInputs metIn{};
  metIn.metPt  = RawPuppiMET_pt;
  metIn.metPhi = RawPuppiMET_phi;

  std::vector<JecApplication::JetForMet> jetsForMet;
  std::vector<JecApplication::JerInputs> jerForMet;

  FatJet_pt_jesUp.assign(nSys, std::vector<double>());
  FatJet_pt_jesDown.assign(nSys, std::vector<double>());
  FatJet_pt_corr.clear();
  FatJet_pt_corr.reserve(nFatJet);
  FatJet_pt_jerUp.clear();
  FatJet_pt_jerUp.reserve(nFatJet);
  FatJet_pt_jerDown.clear();
  FatJet_pt_jerDown.reserve(nFatJet);  
  FatJet_pt_jesTotalUp.clear();
  FatJet_pt_jesTotalUp.reserve(nFatJet);
  FatJet_pt_jesTotalDown.clear();
  FatJet_pt_jesTotalDown.reserve(nFatJet);
  for (int sysIdx = 0; sysIdx < nSys; ++sysIdx) {
      FatJet_pt_jesUp[sysIdx].clear();
      FatJet_pt_jesDown[sysIdx].clear();	  
      FatJet_pt_jesUp[sysIdx].reserve(nFatJet);
      FatJet_pt_jesDown[sysIdx].reserve(nFatJet);
  }
  
  for (int l = 0; l < nFatJet; ++l) {
    JecApplication::JesInputs jesIn{
        FatJet_pt[l],
        FatJet_eta[l],
        FatJet_phi[l],
        FatJet_area[l],
        Rho_fixedGridRhoFastjetAll,
        FatJet_rawFactor[l] 
    };
  
    if(data == "mc"){
      //first apply the lates jet energy corrections
      double jesFactorNom = apAK8->jesFactorNominal(jesIn);
      double jet_pt_jes   = FatJet_pt[l] * jesFactorNom;
      //Then apply the JER to mc jets      
      JecApplication::JerInputs jerIn{};
      jerIn.event = event; // Use your tree's event number branch
      jerIn.rho   = Rho_fixedGridRhoFastjetAll;
      jerIn.maxDr = 0.4; // 0.2 for AK4, 0.4 for AK8
      
      const int gj = FatJet_genJetAK8Idx[l];
      if (gj >= 0) {
          jerIn.hasGen = true;
          jerIn.genPt  = GenJetAK8_pt[gj];
          jerIn.genEta = GenJetAK8_eta[gj];
          jerIn.genPhi = GenJetAK8_phi[gj];
      }
      
      JecApplication::JesInputs jAfterJes{
          jet_pt_jes, FatJet_eta[l], FatJet_phi[l], FatJet_area[l], Rho_fixedGridRhoFastjetAll, 0.0
      };
      
      // Retrieve nominal and varied JER factors
      JecApplication::SystematicOptions systJerNom{};  systJerNom.jerVar = "nom";
      JecApplication::SystematicOptions systJerUp{};   systJerUp.jerVar  = "up";
      JecApplication::SystematicOptions systJerDown{}; systJerDown.jerVar= "down";
      
      cJER     = apAK8->jerFactor(jAfterJes, jerIn, systJerNom);
      cJERUp   = apAK8->jerFactor(jAfterJes, jerIn, systJerUp);
      cJERDown = apAK8->jerFactor(jAfterJes, jerIn, systJerDown);

      double jet_pt_jer   = jet_pt_jes * cJER;
      FatJet_pt_corr.push_back(jet_pt_jer);
      FatJet_pt_jerUp.push_back(jet_pt_jes * cJERUp);
      FatJet_pt_jerDown.push_back(jet_pt_jes * cJERDown);

      //find the total jes
      double jesTotalUpFactor = JecApplication::Applier::jesComponentSyst(
          jesTotalRefsAk8,
          "Up",
          FatJet_eta[l],
          jet_pt_jes,
          print
      );
      double jet_pt_jes_systUp = jet_pt_jer * jesTotalUpFactor;
      FatJet_pt_jesTotalUp.push_back(jet_pt_jes_systUp);

      // --- DOWN Variation ---
      double jesTotalDownFactor = JecApplication::Applier::jesComponentSyst(
          jesTotalRefsAk8,
          "Down",
          FatJet_eta[l],
          jet_pt_jes,
          print
      );
      double jet_pt_jes_systDown = jet_pt_jer * jesTotalDownFactor;
      FatJet_pt_jesTotalDown.push_back(jet_pt_jes_systDown);


      // Loop over each systematic uncertainty source
      for (int sysIdx = 0; sysIdx < nSys; ++sysIdx) {
          // --- Up Variation ---
          double jesTotalUpFactor = JecApplication::Applier::jesComponentSyst(
              jesRefsAk8[sysIdx],
              "Up",             
              FatJet_eta[l],
              jet_pt_jes,       
              print
          );
          double jet_pt_jes_systUp = jet_pt_jer * jesTotalUpFactor;
          FatJet_pt_jesUp[sysIdx].push_back(jet_pt_jes_systUp);
  
          // --- DOWN Variation ---
          double jesTotalDownFactor = JecApplication::Applier::jesComponentSyst(
              jesRefsAk8[sysIdx],
              "Down",           
              FatJet_eta[l],
              jet_pt_jes,       
              print
          );
          double jet_pt_jes_systDown = jet_pt_jer * jesTotalDownFactor;
          FatJet_pt_jesDown[sysIdx].push_back(jet_pt_jes_systDown);
      }      
    }
    else {
      // Data processing
      double jesFactorNom = apDataAK8->jesFactorNominal(jesIn);
      double jet_pt_jes   = FatJet_pt[l] * jesFactorNom;
      FatJet_pt_corr.push_back(jet_pt_jes);
      for (int sysIdx = 0; sysIdx < nSys; ++sysIdx) {
          FatJet_pt_jesUp[sysIdx].push_back(jet_pt_jes);
          FatJet_pt_jesDown[sysIdx].push_back(jet_pt_jes);
      }
    }
  }  
  //Ak4 jets///////////////////////////////////////////////////////////////////////////// 
  Jet_pt_jesUp.assign(nSys, std::vector<double>());
  Jet_pt_jesDown.assign(nSys, std::vector<double>());
  Jet_pt_corr.clear();
  Jet_pt_corr.reserve(nJet);
  Jet_pt_jerUp.clear();
  Jet_pt_jerUp.reserve(nJet);
  Jet_pt_jerDown.clear();
  Jet_pt_jerDown.reserve(nJet); 
  Jet_pt_jesTotalUp.clear();
  Jet_pt_jesTotalUp.reserve(nJet);
  Jet_pt_jesTotalDown.clear();
  Jet_pt_jesTotalDown.reserve(nJet);  
  for (int sysIdx = 0; sysIdx < nSys; ++sysIdx) {
      Jet_pt_jesUp[sysIdx].clear();
      Jet_pt_jesDown[sysIdx].clear();	  
      Jet_pt_jesUp[sysIdx].reserve(nJet);
      Jet_pt_jesDown[sysIdx].reserve(nJet);
  }

  for (int l = 0; l < nJet; ++l) {
    JecApplication::JesInputs jesIn{
        Jet_pt[l],
        Jet_eta[l],
        Jet_phi[l],
        Jet_area[l],
        Rho_fixedGridRhoFastjetAll,
        Jet_rawFactor[l]
    };

    if(data == "mc"){
      //first apply the lates jet energy corrections	    
      double jesFactorNom = apAK4->jesFactorNominal(jesIn);
      double jet_pt_jes   = Jet_pt[l] * jesFactorNom;
      //Then apply the JER to mc jets
      JecApplication::JerInputs jerIn{};
      jerIn.event = event; // Use your tree's event number branch
      jerIn.rho   = Rho_fixedGridRhoFastjetAll;
      jerIn.maxDr = 0.2; // 0.2 for AK4, 0.4 for AK8
      
      const int gj = Jet_genJetIdx[l];
      if (gj >= 0) {
          jerIn.hasGen = true;
          jerIn.genPt  = GenJet_pt[gj];
          jerIn.genEta = GenJet_eta[gj];
          jerIn.genPhi = GenJet_phi[gj];
      }
      
      JecApplication::JesInputs jAfterJes{
          jet_pt_jes, Jet_eta[l], Jet_phi[l], Jet_area[l], Rho_fixedGridRhoFastjetAll, 0.0
      };
      
      // Retrieve nominal and varied JER factors
      JecApplication::SystematicOptions systJerNom{};  systJerNom.jerVar = "nom";
      JecApplication::SystematicOptions systJerUp{};   systJerUp.jerVar  = "up";
      JecApplication::SystematicOptions systJerDown{}; systJerDown.jerVar= "down";
      
      cJER     = apAK4->jerFactor(jAfterJes, jerIn, systJerNom);
      cJERUp   = apAK4->jerFactor(jAfterJes, jerIn, systJerUp);
      cJERDown = apAK4->jerFactor(jAfterJes, jerIn, systJerDown);

      double jet_pt_jer   = jet_pt_jes * cJER;
      Jet_pt_corr.push_back(jet_pt_jer);
      Jet_pt_jerUp.push_back(jet_pt_jes * cJERUp);
      Jet_pt_jerDown.push_back(jet_pt_jes * cJERDown);

      double jesTotalUpFactor = JecApplication::Applier::jesComponentSyst(
          jesTotalRefsAk4,
          "Up",
          Jet_eta[l],
          jet_pt_jes,       // Fixed: using jet_pt_jes (pt AFTER JES nominal)
          print
      );
      double jet_pt_jes_systUp = jet_pt_jer * jesTotalUpFactor;
      Jet_pt_jesTotalUp.push_back(jet_pt_jes_systUp);

      // --- DOWN Variation ---
      double jesTotalDownFactor = JecApplication::Applier::jesComponentSyst(
          jesTotalRefsAk4,
          "Down",
          Jet_eta[l],
          jet_pt_jes,
          print
      );
      double jet_pt_jes_systDown = jet_pt_jer * jesTotalDownFactor;
      Jet_pt_jesTotalDown.push_back(jet_pt_jes_systDown);
    	  
      // Loop over each systematic uncertainty source
      for (int sysIdx = 0; sysIdx < nSys; ++sysIdx) {
          // --- Up Variation ---
          double jesTotalUpFactor = JecApplication::Applier::jesComponentSyst(
              jesRefsAk4[sysIdx],
              "Up",
              Jet_eta[l],
              jet_pt_jes,       // Fixed: using jet_pt_jes (pt AFTER JES nominal)
              print
          );
          double jet_pt_jes_systUp = jet_pt_jer * jesTotalUpFactor;
          Jet_pt_jesUp[sysIdx].push_back(jet_pt_jes_systUp);

          // --- DOWN Variation ---
          double jesTotalDownFactor = JecApplication::Applier::jesComponentSyst(
              jesRefsAk4[sysIdx],
              "Down",
              Jet_eta[l],
              jet_pt_jes,       
              print
          );
          double jet_pt_jes_systDown = jet_pt_jer * jesTotalDownFactor;
          Jet_pt_jesDown[sysIdx].push_back(jet_pt_jes_systDown);
      }
      //find the MET correction because of Jet corrections
      jerForMet.push_back(jerIn);

    }
    else {
      // Data processing
      double jesFactorNom = apDataAK4->jesFactorNominal(jesIn);
      double jet_pt_jes   = Jet_pt[l] * jesFactorNom;
      Jet_pt_corr.push_back(jet_pt_jes);
      for (int sysIdx = 0; sysIdx < nSys; ++sysIdx) {
          Jet_pt_jesUp[sysIdx].push_back(jet_pt_jes);
          Jet_pt_jesDown[sysIdx].push_back(jet_pt_jes);
      }
    }
      //find the MET correction because of Jet corrections
    JecApplication::JetForMet jf{};
    jf.phi             = Jet_phi[l];
    jf.eta             = Jet_eta[l];
    jf.area            = Jet_area[l];
    jf.rawPt           = Jet_pt[l] * (1. - Jet_rawFactor[l]);
    jf.muonSubtrFactor = Jet_muEF[l]; // Update this if you have the muon energy fraction branch
    jf.chEmEf          = Jet_chEmEF[l]; // Make sure these branches exist in your analysis
    jf.neEmEf          = Jet_neEmEF[l];

    jetsForMet.push_back(jf);
  }

  MET_pt_jesUp.clear();
  MET_pt_jesDown.clear();
  MET_pt_jesUp.reserve(nSys);
  MET_pt_jesDown.reserve(nSys);;

  // --- Nominal MET ---
  JecApplication::SystematicOptions systForMetNom{};
  systForMetNom.jerVar = "nom";
  TLorentzVector p4MetCorrNom;
  if (data == "mc") {
      p4MetCorrNom = apAK4->correctedMet(metIn, jetsForMet, jerForMet, Rho_fixedGridRhoFastjetAll, systForMetNom);
  } else {
      p4MetCorrNom = apDataAK4->correctedMet(metIn, jetsForMet, jerForMet, Rho_fixedGridRhoFastjetAll, systForMetNom);
  }  
  MET_pt_corr=p4MetCorrNom.Pt();
  MET_phi_corr=p4MetCorrNom.Phi();  
  if(data == "mc"){  
    // --- JER MET Variations ---
    JecApplication::SystematicOptions systForMetJerUp{};
    systForMetJerUp.jerVar = "up";
    TLorentzVector p4MetCorrJerUp = apAK4->correctedMet(metIn, jetsForMet, jerForMet, Rho_fixedGridRhoFastjetAll, systForMetJerUp);
    MET_pt_jerUp=p4MetCorrJerUp.Pt();
    MET_phi_jerUp=p4MetCorrJerUp.Phi();    

    JecApplication::SystematicOptions systForMetJerDown{};
    systForMetJerDown.jerVar = "down";
    TLorentzVector p4MetCorrJerDown = apAK4->correctedMet(metIn, jetsForMet, jerForMet, Rho_fixedGridRhoFastjetAll, systForMetJerDown);
    MET_pt_jerDown=p4MetCorrJerDown.Pt();
    MET_phi_jerDown=p4MetCorrJerDown.Phi();    
   
    // Up
    JecApplication::SystematicOptions systForMetJesTotalUp{};
    systForMetJesTotalUp.jerVar     = "nom";
    systForMetJesTotalUp.jesSystRef = jesTotalRefsAk4;
    systForMetJesTotalUp.jesSystVar = "Up";
    TLorentzVector p4MetCorrJesTotalUp = apAK4->correctedMet(metIn, jetsForMet, jerForMet, Rho_fixedGridRhoFastjetAll, systForMetJesTotalUp);
    MET_pt_jesTotalUp = p4MetCorrJesTotalUp.Pt();
    MET_phi_jesTotalUp = p4MetCorrJesTotalUp.Phi();

    // Down
    JecApplication::SystematicOptions systForMetJesTotalDown{};
    systForMetJesTotalDown.jerVar     = "nom";
    systForMetJesTotalDown.jesSystRef = jesTotalRefsAk4;
    systForMetJesTotalDown.jesSystVar = "Down";
    TLorentzVector p4MetCorrJesTotalDown = apAK4->correctedMet(metIn, jetsForMet, jerForMet, Rho_fixedGridRhoFastjetAll, systForMetJesTotalDown);
    MET_pt_jesTotalDown = p4MetCorrJesTotalDown.Pt();
    MET_phi_jesTotalDown = p4MetCorrJesTotalDown.Phi();

    // --- JES MET Variations ---
    // (Store these in vectors of TLorentzVector if you need them downstream)
    for (int sysIdx = 0; sysIdx < nSys; ++sysIdx) {
        // Up
        JecApplication::SystematicOptions systForMetJesUp{};
        systForMetJesUp.jerVar     = "nom";
        systForMetJesUp.jesSystRef = jesRefsAk4[sysIdx];
        systForMetJesUp.jesSystVar = "Up";
        TLorentzVector p4MetCorrJesUp = apAK4->correctedMet(metIn, jetsForMet, jerForMet, Rho_fixedGridRhoFastjetAll, systForMetJesUp);
	MET_pt_jesUp.push_back(p4MetCorrJesUp.Pt());
	MET_phi_jesUp.push_back(p4MetCorrJesUp.Phi());
        
        // Down
        JecApplication::SystematicOptions systForMetJesDown{};
        systForMetJesDown.jerVar     = "nom";
        systForMetJesDown.jesSystRef = jesRefsAk4[sysIdx];
        systForMetJesDown.jesSystVar = "Down";
        TLorentzVector p4MetCorrJesDown = apAK4->correctedMet(metIn, jetsForMet, jerForMet, Rho_fixedGridRhoFastjetAll, systForMetJesDown);
	MET_pt_jesDown.push_back(p4MetCorrJesDown.Pt());
        MET_phi_jesDown.push_back(p4MetCorrJesDown.Phi());
    }
  }
}    

ElectronCorrections MyAnalysis::correction_egmScaleAndSmearing(int i) {

    ElectronCorrections corr;

    double ScEta = Electron_superclusterEta[i];
    double r9 = Electron_r9[i];
    double pt = Electron_pt[i];
    double seedGain = static_cast<double>(Electron_seedGain[i]);
    double energyErr = Electron_energyErr[i];
    double energy = pt * std::cosh(ScEta);

    std::normal_distribution<double> gaus(0.0, 1.0);
    double gaus_rand = gaus(rng);

    // ------------------------------------------------
    // DATA: Scale correction
    // ------------------------------------------------

    if (data == "data") {
        corr.scale = csetElectronScale->evaluate({
            std::string("scale"),
            static_cast<double>(run),
            ScEta,
            r9,
            pt,
            seedGain
        });

        corr.pt_corrected = pt * corr.scale;

        corr.smear = csetElectronSmear->evaluate({
            std::string("smear"),
            pt * corr.scale,
            r9,
            ScEta
        });

        corr.energyErr_corrected =
            std::sqrt(
                energyErr * energyErr +
                std::pow(energy * corr.smear, 2)
            ) * corr.scale;
    }

    // ------------------------------------------------
    // MC: Smearing and systematic variations
    // ------------------------------------------------

    else {
        // Nominal smearing
        corr.smear = csetElectronSmear->evaluate({
            std::string("smear"), pt, r9, ScEta
        });

        double smearing_nominal = 1.0 + corr.smear * gaus_rand;

        corr.pt_corrected = pt * smearing_nominal;

        corr.energyErr_corrected =
            std::sqrt(
                energyErr * energyErr +
                std::pow(energy * corr.smear, 2)
            ) * smearing_nominal;

        // Smearing variations
        corr.smear_up = csetElectronSmear->evaluate({
            std::string("smear_up"), pt, r9, ScEta
        });

        corr.smear_down = csetElectronSmear->evaluate({
            std::string("smear_down"), pt, r9, ScEta
        });

        corr.pt_smear_up =
            pt * (1.0 + corr.smear_up * gaus_rand);

        corr.pt_smear_down =
            pt * (1.0 + corr.smear_down * gaus_rand);

        // Scale variations
        corr.scale_up = csetElectronSmear->evaluate({
            std::string("scale_up"), pt, r9, ScEta
        });

        corr.scale_down = csetElectronSmear->evaluate({
            std::string("scale_down"), pt, r9, ScEta
        });

        corr.pt_scale_up =
            corr.scale_up * corr.pt_corrected;

        corr.pt_scale_down =
            corr.scale_down * corr.pt_corrected;
    }

    return corr;
}

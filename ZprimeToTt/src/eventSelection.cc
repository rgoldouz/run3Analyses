#include "MyAnalysis.h"
#include "JigsawRecTZFCNC.h"
#include "JigsawRecTHFCNC.h"

RecoTTOutput MyAnalysis::recoTT(
    const lepton_candidate* l1,
    const lepton_candidate* l2,
    const std::vector<jet_candidate*>& jets04,
    const std::vector<jet_candidate*>& jets08,
    float metPt,
    float metPhi,
    int ntjet
) {
    RecoTTOutput out;
    TLorentzVector jet1, jet2;

    // --- Topology 0: No top-tagged AK8 jets (2b0j, 1b0j, 1j0t, 2j0t) ---
    if (ntjet == 0) {
        for (const auto* j : jets04) {
            if (!j->btagL_) continue;
            if (!out.bjet1) out.bjet1 = j;
            else { out.bjet2 = j; break; }
        }
        // Fallback for 1b0j (or 0-bjet): fill missing jet slots with leading remaining AK4 jets
        for (const auto* j : jets04) {
            if (j == out.bjet1 || j == out.bjet2) continue;
            if (!out.bjet1) out.bjet1 = j;
            else if (!out.bjet2) { out.bjet2 = j; break; }
        }
        if (!out.bjet1) return out;

        out.pairedLep1 = l1->p4_;
        out.pairedLep2 = l2->p4_;

        if (out.bjet2) {
            // Pair leptons with b-jets minimizing max(m_lb)
            double maxM_11_22 = std::max((out.pairedLep1 + out.bjet1->p4_).M(),
                                         (out.pairedLep2 + out.bjet2->p4_).M());
            double maxM_12_21 = std::max((out.pairedLep1 + out.bjet2->p4_).M(),
                                         (out.pairedLep2 + out.bjet1->p4_).M());
            if (maxM_11_22 <= maxM_12_21) {
                out.visTop1 = out.pairedLep1 + out.bjet1->p4_;
                out.visTop2 = out.pairedLep2 + out.bjet2->p4_;
            } else {
                out.visTop1 = out.pairedLep1 + out.bjet2->p4_;
                out.visTop2 = out.pairedLep2 + out.bjet1->p4_;
            }
        } else {
            out.visTop1 = out.pairedLep1 + out.bjet1->p4_;
            out.visTop2 = out.pairedLep2;
        }

        out.solver = solveNeutrinosChi2(
            out.pairedLep1, out.pairedLep2, out.visTop1, out.visTop2,
            metPt * std::cos(metPhi), metPt * std::sin(metPhi)
        );
        out.recoTop1 = out.solver.ok ? (out.visTop1 + out.solver.nu1) : out.visTop1;
        out.recoTop2 = out.solver.ok ? (out.visTop2 + out.solver.nu2) : out.visTop2;
        out.mass = (out.recoTop1 + out.recoTop2).M();
    }
    // --- Topology 1: Semi-boosted (1 AK8 top + 1 iso lep + best AK4 jet; 1j1t, 2j1t) ---
    else if (ntjet == 1) {
        bool isl1lep1 = false;
        for (const auto* jet : jets08) {
            if (jet->lepFlavor_ > 0 && jet->istop(jet->topTagBDT_, year)) {
                out.ak8Jet1 = jet;
                jet1 = jet->p4_;
                const auto* matchedLep = (*selectedNonIsoLeptons)[jet->selectedLepIndex_];
                out.pairedLep1 = matchedLep->p4_;
                isl1lep1 = (l1->lep_ == matchedLep->lep_ && l1->indice_ == matchedLep->indice_);
                break;
            }
        }
        if (!out.ak8Jet1) return out;

        // Priority: btagM -> btagL -> leading AK4 jet outside dR > 0.8 of the AK8 top
        const jet_candidate* bestM = nullptr;
        const jet_candidate* bestL = nullptr;
        const jet_candidate* bestAny = nullptr;
        for (const auto* j : jets04) {
            if (deltaR(j->eta_, j->phi_, jet1.Eta(), jet1.Phi()) < 0.8) continue;
            if (!bestAny) bestAny = j;
            if (j->btagL_ && !bestL) bestL = j;
            if (j->btagM_ && !bestM) { bestM = j; break; }
        }
        out.bjet2 = bestM ? bestM : (bestL ? bestL : bestAny);

        out.pairedLep2 = isl1lep1 ? l2->p4_ : l1->p4_;
        jet2 = out.bjet2 ? (out.bjet2->p4_ + out.pairedLep2) : out.pairedLep2;

        out.visTop1 = jet1;
        out.visTop2 = jet2;
        out.solver = solveNeutrinosChi2(
            out.pairedLep1, out.pairedLep2, jet1, jet2,
            metPt * std::cos(metPhi), metPt * std::sin(metPhi)
        );
        out.recoTop1 = out.solver.ok ? (jet1 + out.solver.nu1) : out.visTop1;
        out.recoTop2 = out.solver.ok ? (jet2 + out.solver.nu2) : out.visTop2;
        out.mass = (out.recoTop1 + out.recoTop2).M();
    }
    // --- Topology 2: Fully boosted (2 AK8 tops; 2j2t) ---
    else if (ntjet >= 2) {
        for (const auto* jet : jets08) {
            if (jet->lepFlavor_ > 0 && jet->istop(jet->topTagBDT_, year)) {
                if (!out.ak8Jet1) {
                    out.ak8Jet1 = jet;
                    jet1 = jet->p4_;
                    out.pairedLep1 = (*selectedNonIsoLeptons)[jet->selectedLepIndex_]->p4_;
                } else {
                    out.ak8Jet2 = jet;
                    jet2 = jet->p4_;
                    out.pairedLep2 = (*selectedNonIsoLeptons)[jet->selectedLepIndex_]->p4_;
                    break;
                }
            }
        }
        if (!out.ak8Jet1 || !out.ak8Jet2) return out;

        out.visTop1 = jet1;
        out.visTop2 = jet2;
        out.solver = solveNeutrinosChi2(
            out.pairedLep1, out.pairedLep2, jet1, jet2,
            metPt * std::cos(metPhi), metPt * std::sin(metPhi)
        );
        out.recoTop1 = out.solver.ok ? (jet1 + out.solver.nu1) : out.visTop1;
        out.recoTop2 = out.solver.ok ? (jet2 + out.solver.nu2) : out.visTop2;
        out.mass = (out.recoTop1 + out.recoTop2).M();
    }

    return out;
}

void MyAnalysis::resetMassRegVars() {
    const float S = -999.0f;

    ttMassReg_inRegion = false;
    ttMassReg_regionId = -1;

    ttMassReg_nAk8    = -999;
    ttMassReg_nTopTag = -999;
    ttMassReg_nAk4    = -999;
    ttMassReg_nBTag   = -999;
    ttMassReg_nPV     = -999;

    ttMassReg_lep1Pt = S; ttMassReg_lep1Eta = S; ttMassReg_lep1Phi = S;
    ttMassReg_lep1Iso = false; ttMassReg_lep1InJet = false;
    ttMassReg_lep2Pt = S; ttMassReg_lep2Eta = S; ttMassReg_lep2Phi = S;
    ttMassReg_lep2Iso = false; ttMassReg_lep2InJet = false;
    ttMassReg_llM = S; ttMassReg_llPt = S; ttMassReg_llDr = S; ttMassReg_llDphi = S;

    ttMassReg_ak8Jet1Pt = S; ttMassReg_ak8Jet1Eta = S; ttMassReg_ak8Jet1Phi = S; ttMassReg_ak8Jet1Mass = S;
    ttMassReg_ak8Jet1IsTop = S; ttMassReg_ak8Jet1LepIdx = S; ttMassReg_ak8Jet1PtlFrac = S;
    ttMassReg_ak8Jet2Pt = S; ttMassReg_ak8Jet2Eta = S; ttMassReg_ak8Jet2Phi = S; ttMassReg_ak8Jet2Mass = S;
    ttMassReg_ak8Jet2IsTop = S; ttMassReg_ak8Jet2LepIdx = S; ttMassReg_ak8Jet2PtlFrac = S;
    ttMassReg_ak8_12_dPhi = S; ttMassReg_ak8_12_dEta = S;

    ttMassReg_ak4Jet1Pt = S; ttMassReg_ak4Jet1Eta = S; ttMassReg_ak4Jet1Phi = S; ttMassReg_ak4Jet1Mass = S;
    ttMassReg_ak4Jet1IsB = S; ttMassReg_ak4Jet1dRL1 = S; ttMassReg_ak4Jet1dRL2 = S; ttMassReg_ak4Jet1dRAk8_1 = S;

    ttMassReg_ak4Jet2Pt = S; ttMassReg_ak4Jet2Eta = S; ttMassReg_ak4Jet2Phi = S; ttMassReg_ak4Jet2Mass = S;
    ttMassReg_ak4Jet2IsB = S; ttMassReg_ak4Jet2dRL1 = S; ttMassReg_ak4Jet2dRL2 = S; ttMassReg_ak4Jet2dRAk8_1 = S;

    ttMassReg_ak4Jet3Pt = S; ttMassReg_ak4Jet3Eta = S; ttMassReg_ak4Jet3Phi = S; ttMassReg_ak4Jet3Mass = S;
    ttMassReg_ak4Jet3IsB = S; ttMassReg_ak4Jet3dRL1 = S; ttMassReg_ak4Jet3dRL2 = S; ttMassReg_ak4Jet3dRAk8_1 = S;

    ttMassReg_ak4Jet4Pt = S; ttMassReg_ak4Jet4Eta = S; ttMassReg_ak4Jet4Phi = S; ttMassReg_ak4Jet4Mass = S;
    ttMassReg_ak4Jet4IsB = S; ttMassReg_ak4Jet4dRL1 = S; ttMassReg_ak4Jet4dRL2 = S; ttMassReg_ak4Jet4dRAk8_1 = S;

    ttMassReg_metPt = S; ttMassReg_metPhi = S; ttMassReg_metSig = S;
    ttMassReg_metL1DPhi = S; ttMassReg_metL2DPhi = S;
    ttMassReg_metParL1 = S; ttMassReg_metParL2 = S;
    ttMassReg_mT_l1Met = S; ttMassReg_mT_l2Met = S;
    ttMassReg_HT = S; ttMassReg_ST = S; ttMassReg_visMetMtt = S;

    ttMassReg_recoMtt = S; ttMassReg_visMtt = S; ttMassReg_visPt = S;
    ttMassReg_ttPt = S; ttMassReg_ttRapidity = S; ttMassReg_ttDy = S;
    ttMassReg_ttDphi = S; ttMassReg_ttDeta = S;

    ttMassReg_topJet1Pt = S; ttMassReg_topJet1Eta = S; ttMassReg_topJet1Mass = S;
    ttMassReg_topJet1PtlFrac = S; ttMassReg_topJet1Drlj = S;
    ttMassReg_topJet2Pt = S; ttMassReg_topJet2Eta = S; ttMassReg_topJet2Mass = S;
    ttMassReg_topJet2PtlFrac = S; ttMassReg_topJet2Drlj = S;

    ttMassReg_recoTop1Pt = S; ttMassReg_recoTop1Eta = S; ttMassReg_recoTop1Mass = S;
    ttMassReg_recoTop2Pt = S; ttMassReg_recoTop2Eta = S; ttMassReg_recoTop2Mass = S;

    ttMassReg_nu1Pt = S; ttMassReg_nu2Pt = S;
    ttMassReg_chi2Total = S; ttMassReg_metResMag = S;

    ttMassReg_genMtt = S; ttMassReg_regMtt = S;
    ttMassReg_weight = 1.0f; ttMassReg_run = -999; ttMassReg_lumi = -999; ttMassReg_event = -999;
}

bool MyAnalysis::classifyEvent(
    const std::vector<lepton_candidate*>& leptons,
    const std::vector<jet_candidate*>& jets04,
    const std::vector<jet_candidate*>& jets08,
    float metPt,
    float metPhi,
    std::vector<int>& reg,
    std::vector<int>& allCh,
    std::vector<std::vector<float>>& wgt,
    bool& dyInZPass,
    EventVars& ev
) {
  resetVecInt(reg);
  resetVecInt(allCh);
  for(int j=0;j<regions.size();j++){
    wgt[0][j]=1;
  }
  float wgt_lep = weight_lep; 
  float wgt_lepB = weight_lep; 
  dyInZPass = false;
  ev = EventVars{};
  resetMassRegVars();

  // 1. Check dilepton baseline requirements
  if (leptons.size() != 2) return false;

  const lepton_candidate* lep0 = leptons[0];
  const lepton_candidate* lep1 = leptons[1];
  const TLorentzVector p4ll = lep0->p4_ + lep1->p4_;

  ev.lep1Pt  = lep0->pt_;  ev.lep1Eta = lep0->eta_; ev.lep1Phi = lep0->phi_;
  ev.lep2Pt  = lep1->pt_;  ev.lep2Eta = lep1->eta_; ev.lep2Phi = lep1->phi_;
  ev.llM     = p4ll.M();
  ev.llPt    = p4ll.Pt();
  ev.llDr    = deltaR(lep0->eta_, lep0->phi_, lep1->eta_, lep1->phi_);
  ev.llDphi  = std::abs(deltaPhi(lep0->phi_, lep1->phi_));
  ev.sumCharge  = lep0->charge_ + lep1->charge_;
  ev.sumFlavour = lep0->lep_    + lep1->lep_;

  if (ev.llDr < 0.8 || ev.llM < 20.0) {
    return false;
  }

  // 2. Determine dilepton channel & Z-window
  const bool ee = (ev.sumFlavour == 2);
  const bool em = (ev.sumFlavour == 11);
  const bool mm = (ev.sumFlavour == 20);

  const bool inZWindow = (76.0 < ev.llM && ev.llM < 106.0);
  dyInZPass = (ee && inZWindow) || (mm && inZWindow) || em;

  if (ee) {
    const char* ch = dyInZPass ? "2l_eeInZ" : "2l_eeOutZ";
    allCh[0] = getVecPos(channels, ch);
  } else if (mm) {
    const char* ch = dyInZPass ? "2l_mmInZ" : "2l_mmOutZ";
    allCh[0] = getVecPos(channels, ch);
  } else if (em) {
    allCh[0] = getVecPos(channels, "2l_em");
  }

  // 3. Count b-tagged AK4 jets
  int nbjet = 0;
  for (const auto* jet : jets04) {
    if (jet->btagL_) {
      ++nbjet;
    }
  }
  ev.njet   = static_cast<float>(jets04.size());
  ev.njet08 = static_cast<float>(jets08.size());
  ev.nbjet  = static_cast<float>(nbjet);

  // 4. Find highest top-tag score & count top-tagged AK8 jets
  int ntjet = 0;
  int tTagIndex = -1;
  float tagProb = -1.f;
  bool lep0IntJet = false;
  bool lep1IntJet = false;

  for (size_t i = 0; i < jets08.size(); ++i) {
    auto* jet = jets08[i];
    if (jet->lepFlavor_ <= 0) continue;

    if (jet->topTagBDT_ > tagProb) {
      tagProb = jet->topTagBDT_;
      tTagIndex = static_cast<int>(i);
    }
    if (jet->istop(jet->topTagBDT_, year)) {
      ++ntjet;
      if (deltaR(lep0->eta_, lep0->phi_, jet->eta_, jet->phi_) < 0.8) lep0IntJet = true;
      if (deltaR(lep1->eta_, lep1->phi_, jet->eta_, jet->phi_) < 0.8) lep1IntJet = true;
    }
  }
  ev.ntTagjet08 = static_cast<float>(ntjet);
  ev.tTagIndex  = tTagIndex;

  // 5. Check 2D lepton isolation
  const bool lep0Iso = lep0->iso2d_;
  const bool lep1Iso = lep1->iso2d_;
  const bool outLepIso1t = (lep0IntJet && !lep1IntJet && lep1Iso) ||
                           (lep1IntJet && !lep0IntJet && lep0Iso);

  // 6. Activate matching regions (7 mutually exclusive analysis regions + inclusive All/AllLepIso)
  auto setRegion = [&](const std::string& name) {
    int idx = getVecPos(regions, name);
    if (idx >= 0 && idx < static_cast<int>(reg.size())) {
      reg[idx] = idx;
    }
  };

  auto setWeight = [&](const std::string& name, const float w) {
    int idx = getVecPos(regions, name);
    if (idx >= 0 && idx < static_cast<int>(reg.size())) {
      wgt[0][idx] = w;
    }
  };

  float isoSF2l=1;
  float isoSF1l=1;
  // event categorization
  if (data == "mc"){
    nominalWeights[getVecPos(sys,"triggerSF")] = getTriggerSF(lep0, lep1);
    sysUpWeights[getVecPos(sys,"triggerSF")] = getTriggerSF(lep0, lep1);
    sysDownWeights[getVecPos(sys,"triggerSF")] = getTriggerSF(lep0, lep1);
    if(lep0IntJet && !lep1IntJet && lep1Iso){
      if(lep1->lep_ == 10) isoSF1l =  scale_factor(Sf_muIso, lep1->pt_, lep1->eta_, "central",false, true);
      else isoSF1l =  scale_factor(Sf_eleIso, lep1->pt_, lep1->eta_, "central",false, true);
    }
    if(lep1IntJet && !lep0IntJet && lep0Iso){
      if(lep0->lep_ == 10) isoSF1l =  scale_factor(Sf_muIso, lep0->pt_, lep0->eta_, "central",false, true);
      else isoSF1l =  scale_factor(Sf_eleIso, lep0->pt_, lep0->eta_, "central",false, true);
    }
    if(lep0Iso && lep1Iso){
    if(lep0->lep_ == 1 && lep1->lep_ == 1) isoSF2l=  scale_factor(Sf_eleIso, lep0->pt_, lep0->eta_, "central",false, true) * scale_factor(Sf_eleIso, lep1->pt_, lep1->eta_, "central",false, true);
    if(lep0->lep_ == 10 && lep1->lep_ == 10) isoSF2l=  scale_factor(Sf_muIso, lep0->pt_, lep0->eta_, "central",false, true) * scale_factor(Sf_muIso, lep1->pt_, lep1->eta_, "central",false, true);    
    if(lep0->lep_ == 1 && lep1->lep_ == 10) isoSF2l=  scale_factor(Sf_eleIso, lep0->pt_, lep0->eta_, "central",false, true) * scale_factor(Sf_muIso, lep1->pt_, lep1->eta_, "central",false, true);
    if(lep0->lep_ == 10 && lep1->lep_ == 1) isoSF2l=  scale_factor(Sf_muIso, lep0->pt_, lep0->eta_, "central",false, true) * scale_factor(Sf_eleIso, lep1->pt_, lep1->eta_, "central",false, true);
    }
    wgt_lep = wgt_lep * nominalWeights[getVecPos(sys,"triggerSF")];
    wgt_lepB = wgt_lepB * nominalWeights[getVecPos(sys,"triggerSF")] * nominalWeights[getVecPos(sys,"bcTagSfUnCorr")];
  }  
  int regionId = -1;
  setRegion("All");
  setWeight("All",wgt_lep);
  if (jets08.size() == 0 && lep0Iso && lep1Iso) {
    setRegion("AllLepIso");
    setWeight("AllLepIso",wgt_lep*isoSF2l);
    if (ntjet == 0) {
      if (nbjet == 1) { 
	setRegion("1b0j");	
	setWeight("1b0j",wgt_lepB*isoSF2l);
	regionId = 0; 
      }      
      else if (nbjet == 2){ 
	setRegion("2b0j"); 
	setWeight("2b0j",wgt_lepB*isoSF2l);
	regionId = 1; 
      }
    }
  }

  if (jets08.size() == 1) {
    if (ntjet == 0 && nbjet == 2 && lep0Iso && lep1Iso) { 
      setRegion("1j0t"); 
      setWeight("1j0t",wgt_lepB*isoSF2l);
      regionId = 2; 
    }
    else if (ntjet == 1 && nbjet < 2 && outLepIso1t) { 
      setRegion("1j1t");
     setWeight("1j1t",wgt_lepB*isoSF1l); 
      regionId = 3; 
    }
  }

  if (jets08.size() >= 2) {
    if (ntjet == 0 && nbjet == 2 && lep0Iso && lep1Iso) { 
      setRegion("2j0t"); 
      setWeight("2j0t",wgt_lepB*isoSF2l);
      regionId = 4; 
    }
    else if (ntjet == 1 && nbjet < 2 && outLepIso1t) { 
      setRegion("2j1t"); 
      setWeight("2j1t",wgt_lepB*isoSF1l);
      regionId = 5; 
    }
    else if (ntjet == 2) {
      setRegion("2j2t"); 
      setWeight("2j2t",wgt_lep);
      regionId = 6; 
    }
  }

  // 7. Populate remaining EventVars observables
  ev.Met      = metPt;
  ev.MetPhi   = metPhi;
  ev.nVtx     = PV_npvs;
  ev.nVtxGood = PV_npvsGood;
  ev.rho      = Rho_fixedGridRhoFastjetAll;

  if (!jets04.empty()) {
    ev.hasCleanJet1 = true;
    ev.jet1Pt  = jets04[0]->pt_;
    ev.jet1Eta = jets04[0]->eta_;
    ev.jet1Phi = jets04[0]->phi_;
  }

  if (tTagIndex >= 0) {
    const auto* tJet = jets08[tTagIndex];
    ev.tTagFlavor = tJet->lepFlavor_;
    ev.t1Prob     = tJet->topTagBDT_;
    ev.t1Mass     = tJet->mass_;
    ev.t1Pt       = tJet->pt_;
    ev.t1Eta      = tJet->eta_;
    if (ev.tTagFlavor == 1) {
      ev.t1PtlOptJ = Electron_pt[tJet->lepIndex_] / tJet->pt_;
      ev.t1Eff     = FatJet_chEmEF[tJet->indice_];
    } else if (ev.tTagFlavor == 10) {
      ev.t1PtlOptJ = Muon_pt[tJet->lepIndex_] / tJet->pt_;
      ev.t1Eff     = FatJet_muEF[tJet->indice_];
      ev.t1MuonDxy = std::abs(Muon_dxy[tJet->lepIndex_]);
      ev.t1MuonDz  = std::abs(Muon_dz[tJet->lepIndex_]);
    }
  }

  // 8. Kinematic ttbar reconstruction
  RecoTTOutput ttOut = recoTT(lep0, lep1, jets04, jets08, metPt, metPhi, ntjet);
  ev.ttM  = ttOut.mass;
  ev.ttDY = (ttOut.mass > 0) ? std::abs(ttOut.recoTop1.Rapidity() - ttOut.recoTop2.Rapidity()) : -999.f;

  // 9. Populate global m_ttbar regression features for all 7 analysis regions
  ttMassReg_regionId = regionId;
  ttMassReg_inRegion = (regionId >= 0);

  if (ttMassReg_inRegion && ttOut.mass > 0.0f) {
      // Multiplicities
      ttMassReg_nAk8    = static_cast<int>(jets08.size());
      ttMassReg_nTopTag = ntjet;
      ttMassReg_nAk4    = static_cast<int>(jets04.size());
      ttMassReg_nBTag   = nbjet;
      ttMassReg_nPV     = PV_npvs;

      // Dilepton system
      ttMassReg_lep1Pt    = lep0->pt_;
      ttMassReg_lep1Eta   = lep0->eta_;
      ttMassReg_lep1Phi   = lep0->phi_;
      ttMassReg_lep1Iso   = lep0Iso;
      ttMassReg_lep1InJet = lep0IntJet;

      ttMassReg_lep2Pt    = lep1->pt_;
      ttMassReg_lep2Eta   = lep1->eta_;
      ttMassReg_lep2Phi   = lep1->phi_;
      ttMassReg_lep2Iso   = lep1Iso;
      ttMassReg_lep2InJet = lep1IntJet;

      ttMassReg_llM       = ev.llM;
      ttMassReg_llPt      = ev.llPt;
      ttMassReg_llDr      = ev.llDr;
      ttMassReg_llDphi    = ev.llDphi;

      // Leading 2 AK8 jets (discrete isTop flag ONLY; padded with -999.0f when absent)
      auto fillAk8 = [&](size_t idx, float& pt, float& eta, float& phi, float& m,
                         float& isTop, float& lepIdx, float& ptlFrac) {
          if (idx >= jets08.size()) return;
          const auto* jet = jets08[idx];
          pt    = jet->pt_;
          eta   = jet->eta_;
          phi   = jet->phi_;
          m     = jet->mass_;
          bool tagged = (jet->lepFlavor_ > 0 && jet->istop(jet->topTagBDT_, year));
          isTop = tagged ? 1.0f : 0.0f;

          int matchedSlot = -1;
          float frac = 0.0f;
          if (jet->lepFlavor_ > 0 && jet->selectedLepIndex_ >= 0 &&
              jet->selectedLepIndex_ < static_cast<int>(selectedNonIsoLeptons->size())) {
              const auto* mLep = (*selectedNonIsoLeptons)[jet->selectedLepIndex_];
              if (mLep->lep_ == lep0->lep_ && mLep->indice_ == lep0->indice_) {
                  matchedSlot = 0;
                  frac = (jet->pt_ > 0.0f) ? (lep0->pt_ / jet->pt_) : 0.0f;
              } else if (mLep->lep_ == lep1->lep_ && mLep->indice_ == lep1->indice_) {
                  matchedSlot = 1;
                  frac = (jet->pt_ > 0.0f) ? (lep1->pt_ / jet->pt_) : 0.0f;
              }
          }
          lepIdx  = static_cast<float>(matchedSlot);
          ptlFrac = frac;
      };
      fillAk8(0, ttMassReg_ak8Jet1Pt, ttMassReg_ak8Jet1Eta, ttMassReg_ak8Jet1Phi, ttMassReg_ak8Jet1Mass,
              ttMassReg_ak8Jet1IsTop, ttMassReg_ak8Jet1LepIdx, ttMassReg_ak8Jet1PtlFrac);
      fillAk8(1, ttMassReg_ak8Jet2Pt, ttMassReg_ak8Jet2Eta, ttMassReg_ak8Jet2Phi, ttMassReg_ak8Jet2Mass,
              ttMassReg_ak8Jet2IsTop, ttMassReg_ak8Jet2LepIdx, ttMassReg_ak8Jet2PtlFrac);

      if (jets08.size() >= 2) {
          ttMassReg_ak8_12_dPhi = std::abs(deltaPhi(jets08[0]->phi_, jets08[1]->phi_));
          ttMassReg_ak8_12_dEta = std::abs(jets08[0]->eta_ - jets08[1]->eta_);
      }

      // Leading 4 AK4 jets (discrete isB flag ONLY; padded with -999.0f when absent)
      auto fillAk4 = [&](size_t idx, float& pt, float& eta, float& phi, float& m,
                         float& isB, float& dRL1, float& dRL2, float& dRAk8_1) {
          if (idx >= jets04.size()) return;
          const auto* j = jets04[idx];
          pt   = j->pt_;
          eta  = j->eta_;
          phi  = j->phi_;
          m    = j->p4_.M();
          isB  = j->btagL_ ? 1.0f : 0.0f;
          dRL1 = deltaR(j->eta_, j->phi_, lep0->eta_, lep0->phi_);
          dRL2 = deltaR(j->eta_, j->phi_, lep1->eta_, lep1->phi_);
          if (!jets08.empty()) {
              dRAk8_1 = deltaR(j->eta_, j->phi_, jets08[0]->eta_, jets08[0]->phi_);
          }
      };
      fillAk4(0, ttMassReg_ak4Jet1Pt, ttMassReg_ak4Jet1Eta, ttMassReg_ak4Jet1Phi, ttMassReg_ak4Jet1Mass,
              ttMassReg_ak4Jet1IsB, ttMassReg_ak4Jet1dRL1, ttMassReg_ak4Jet1dRL2, ttMassReg_ak4Jet1dRAk8_1);
      fillAk4(1, ttMassReg_ak4Jet2Pt, ttMassReg_ak4Jet2Eta, ttMassReg_ak4Jet2Phi, ttMassReg_ak4Jet2Mass,
              ttMassReg_ak4Jet2IsB, ttMassReg_ak4Jet2dRL1, ttMassReg_ak4Jet2dRL2, ttMassReg_ak4Jet2dRAk8_1);
      fillAk4(2, ttMassReg_ak4Jet3Pt, ttMassReg_ak4Jet3Eta, ttMassReg_ak4Jet3Phi, ttMassReg_ak4Jet3Mass,
              ttMassReg_ak4Jet3IsB, ttMassReg_ak4Jet3dRL1, ttMassReg_ak4Jet3dRL2, ttMassReg_ak4Jet3dRAk8_1);
      fillAk4(3, ttMassReg_ak4Jet4Pt, ttMassReg_ak4Jet4Eta, ttMassReg_ak4Jet4Phi, ttMassReg_ak4Jet4Mass,
              ttMassReg_ak4Jet4IsB, ttMassReg_ak4Jet4dRL1, ttMassReg_ak4Jet4dRL2, ttMassReg_ak4Jet4dRAk8_1);

      // MET & Global Hadronic/Transverse Scales
      TVector2 metVec(metPt * std::cos(metPhi), metPt * std::sin(metPhi));
      TVector2 uLep1(lep0->p4_.Px(), lep0->p4_.Py());
      TVector2 uLep2(lep1->p4_.Px(), lep1->p4_.Py());

      ttMassReg_metPt     = metPt;
      ttMassReg_metPhi    = metPhi;
      ttMassReg_metSig    = PuppiMET_significance;
      ttMassReg_metL1DPhi = std::abs(deltaPhi(metPhi, lep0->phi_));
      ttMassReg_metL2DPhi = std::abs(deltaPhi(metPhi, lep1->phi_));
      ttMassReg_metParL1  = (uLep1.Mod() > 0) ? (metVec * uLep1.Unit()) : -999.f;
      ttMassReg_metParL2  = (uLep2.Mod() > 0) ? (metVec * uLep2.Unit()) : -999.f;
      ttMassReg_mT_l1Met  = std::sqrt(2.0f * lep0->pt_ * metPt * (1.0f - std::cos(deltaPhi(lep0->phi_, metPhi))));
      ttMassReg_mT_l2Met  = std::sqrt(2.0f * lep1->pt_ * metPt * (1.0f - std::cos(deltaPhi(lep1->phi_, metPhi))));

      float ht = 0.0f;
      for (const auto* j : jets04) ht += j->pt_;
      for (const auto* j : jets08) ht += j->pt_;
      if (lep0IntJet) ht -= lep0->pt_;
      if (lep1IntJet) ht -= lep1->pt_;

      TLorentzVector p4Vis = ttOut.visTop1 + ttOut.visTop2;
      TLorentzVector p4Met;
      p4Met.SetPtEtaPhiM(metPt, 0.0, metPhi, 0.0);

      ttMassReg_HT        = ht;
      ttMassReg_ST        = ht + lep0->pt_ + lep1->pt_ + metPt;
      ev.ST = ttMassReg_ST;
      float ht08 = 0.0f;
      for (const auto* j : jets08) ht08 += j->pt_;
      ev.jetSumPt = ht08;
      ttMassReg_visMetMtt = (p4Vis + p4Met).M();

      // Kinematic Reconstruction & Solver Outputs
      TLorentzVector p4tt = ttOut.recoTop1 + ttOut.recoTop2;
      ttMassReg_recoMtt        = ttOut.mass;
      ttMassReg_visMtt         = p4Vis.M();
      ttMassReg_visPt          = p4Vis.Pt();
      ttMassReg_ttPt           = p4tt.Pt();
      ttMassReg_ttRapidity     = p4tt.Rapidity();
      ttMassReg_ttDy           = std::abs(ttOut.recoTop1.Rapidity() - ttOut.recoTop2.Rapidity());
      ttMassReg_ttDphi         = std::abs(deltaPhi(ttOut.visTop1.Phi(), ttOut.visTop2.Phi()));
      ttMassReg_ttDeta         = std::abs(ttOut.visTop1.Eta() - ttOut.visTop2.Eta());

      ttMassReg_topJet1Pt      = ttOut.visTop1.Pt();
      ttMassReg_topJet1Eta     = ttOut.visTop1.Eta();
      ttMassReg_topJet1Mass    = ttOut.visTop1.M();
      ttMassReg_topJet1PtlFrac = (ttOut.visTop1.Pt() > 0) ? (ttOut.pairedLep1.Pt() / ttOut.visTop1.Pt()) : -999.f;
      ttMassReg_topJet1Drlj    = deltaR(ttOut.pairedLep1.Eta(), ttOut.pairedLep1.Phi(), ttOut.visTop1.Eta(), ttOut.visTop1.Phi());

      ttMassReg_topJet2Pt      = ttOut.visTop2.Pt();
      ttMassReg_topJet2Eta     = ttOut.visTop2.Eta();
      ttMassReg_topJet2Mass    = ttOut.visTop2.M();
      ttMassReg_topJet2PtlFrac = (ttOut.visTop2.Pt() > 0) ? (ttOut.pairedLep2.Pt() / ttOut.visTop2.Pt()) : -999.f;
      ttMassReg_topJet2Drlj    = deltaR(ttOut.pairedLep2.Eta(), ttOut.pairedLep2.Phi(), ttOut.visTop2.Eta(), ttOut.visTop2.Phi());

      ttMassReg_recoTop1Pt     = ttOut.recoTop1.Pt();
      ttMassReg_recoTop1Eta    = ttOut.recoTop1.Eta();
      ttMassReg_recoTop1Mass   = ttOut.recoTop1.M();
      ttMassReg_recoTop2Pt     = ttOut.recoTop2.Pt();
      ttMassReg_recoTop2Eta    = ttOut.recoTop2.Eta();
      ttMassReg_recoTop2Mass   = ttOut.recoTop2.M();

      ttMassReg_nu1Pt          = ttOut.solver.nu1.Pt();
      ttMassReg_nu2Pt          = ttOut.solver.nu2.Pt();
      ttMassReg_chi2Total      = ttOut.solver.chi2;
      ttMassReg_metResMag      = std::hypot(ttOut.solver.metResX, ttOut.solver.metResY);

      // Evaluate Global ONNX Mass Regression
      ttMassReg_regMtt = evaluateRegMtt();
      ev.ttM_reg = ttMassReg_regMtt;

      // MC Truth Diagnostics
      if (data == "mc") {
          std::vector<TLorentzVector> genTops;
          for (unsigned int iGen = 0; iGen < nGenPart; ++iGen) {
              if (std::abs(GenPart_pdgId[iGen]) == 6 && (GenPart_statusFlags[iGen] & (1 << 13))) {
                  TLorentzVector t;
                  t.SetPtEtaPhiM(GenPart_pt[iGen], GenPart_eta[iGen], GenPart_phi[iGen], GenPart_mass[iGen]);
                  genTops.push_back(t);
              }
          }
          if (genTops.size() == 2) {
              ttMassReg_genMtt = (genTops[0] + genTops[1]).M();
          }
      }

      // Event Metadata
      ttMassReg_run   = run;
      ttMassReg_lumi  = luminosityBlock;
      ttMassReg_event = event;
  }

  return true;
}

float MyAnalysis::evaluateRegMtt() {
    if (!ttMassReg_inRegion || ttMassReg_recoMtt <= 50.0f) {
        return ttMassReg_recoMtt;
    }

    // 107 global features in exact models/ttMassReg_global_features.txt order
    std::vector<float> feats = {
        // 1. Multiplicities (5)
        static_cast<float>(ttMassReg_nAk8),
        static_cast<float>(ttMassReg_nTopTag),
        static_cast<float>(ttMassReg_nAk4),
        static_cast<float>(ttMassReg_nBTag),
        static_cast<float>(ttMassReg_nPV),

        // 2. Dilepton system (14)
        ttMassReg_lep1Pt, ttMassReg_lep1Eta, ttMassReg_lep1Phi,
        static_cast<float>(ttMassReg_lep1Iso), static_cast<float>(ttMassReg_lep1InJet),
        ttMassReg_lep2Pt, ttMassReg_lep2Eta, ttMassReg_lep2Phi,
        static_cast<float>(ttMassReg_lep2Iso), static_cast<float>(ttMassReg_lep2InJet),
        ttMassReg_llM, ttMassReg_llPt, ttMassReg_llDr, ttMassReg_llDphi,

        // 3. Leading 2 AK8 jets + di-AK8 geometry (16)
        ttMassReg_ak8Jet1Pt, ttMassReg_ak8Jet1Eta, ttMassReg_ak8Jet1Phi, ttMassReg_ak8Jet1Mass,
        ttMassReg_ak8Jet1IsTop, ttMassReg_ak8Jet1LepIdx, ttMassReg_ak8Jet1PtlFrac,
        ttMassReg_ak8Jet2Pt, ttMassReg_ak8Jet2Eta, ttMassReg_ak8Jet2Phi, ttMassReg_ak8Jet2Mass,
        ttMassReg_ak8Jet2IsTop, ttMassReg_ak8Jet2LepIdx, ttMassReg_ak8Jet2PtlFrac,
        ttMassReg_ak8_12_dPhi, ttMassReg_ak8_12_dEta,

        // 4. Leading 4 AK4 jets (32)
        ttMassReg_ak4Jet1Pt, ttMassReg_ak4Jet1Eta, ttMassReg_ak4Jet1Phi, ttMassReg_ak4Jet1Mass,
        ttMassReg_ak4Jet1IsB, ttMassReg_ak4Jet1dRL1, ttMassReg_ak4Jet1dRL2, ttMassReg_ak4Jet1dRAk8_1,
        ttMassReg_ak4Jet2Pt, ttMassReg_ak4Jet2Eta, ttMassReg_ak4Jet2Phi, ttMassReg_ak4Jet2Mass,
        ttMassReg_ak4Jet2IsB, ttMassReg_ak4Jet2dRL1, ttMassReg_ak4Jet2dRL2, ttMassReg_ak4Jet2dRAk8_1,
        ttMassReg_ak4Jet3Pt, ttMassReg_ak4Jet3Eta, ttMassReg_ak4Jet3Phi, ttMassReg_ak4Jet3Mass,
        ttMassReg_ak4Jet3IsB, ttMassReg_ak4Jet3dRL1, ttMassReg_ak4Jet3dRL2, ttMassReg_ak4Jet3dRAk8_1,
        ttMassReg_ak4Jet4Pt, ttMassReg_ak4Jet4Eta, ttMassReg_ak4Jet4Phi, ttMassReg_ak4Jet4Mass,
        ttMassReg_ak4Jet4IsB, ttMassReg_ak4Jet4dRL1, ttMassReg_ak4Jet4dRL2, ttMassReg_ak4Jet4dRAk8_1,

        // 5. MET & global scales (12)
        ttMassReg_metPt, ttMassReg_metPhi, ttMassReg_metSig,
        ttMassReg_metL1DPhi, ttMassReg_metL2DPhi,
        ttMassReg_metParL1, ttMassReg_metParL2,
        ttMassReg_mT_l1Met, ttMassReg_mT_l2Met,
        ttMassReg_HT, ttMassReg_ST, ttMassReg_visMetMtt,

        // 6. Kinematic reconstruction & solver outputs (28)
        ttMassReg_recoMtt, ttMassReg_visMtt, ttMassReg_visPt,
        ttMassReg_ttPt, ttMassReg_ttRapidity, ttMassReg_ttDy,
        ttMassReg_ttDphi, ttMassReg_ttDeta,
        ttMassReg_topJet1Pt, ttMassReg_topJet1Eta, ttMassReg_topJet1Mass,
        ttMassReg_topJet1PtlFrac, ttMassReg_topJet1Drlj,
        ttMassReg_topJet2Pt, ttMassReg_topJet2Eta, ttMassReg_topJet2Mass,
        ttMassReg_topJet2PtlFrac, ttMassReg_topJet2Drlj,
        ttMassReg_recoTop1Pt, ttMassReg_recoTop1Eta, ttMassReg_recoTop1Mass,
        ttMassReg_recoTop2Pt, ttMassReg_recoTop2Eta, ttMassReg_recoTop2Mass,
        ttMassReg_nu1Pt, ttMassReg_nu2Pt,
        ttMassReg_chi2Total, ttMassReg_metResMag
    };

    return massRegressor_.predictRegMtt(ttMassReg_recoMtt, feats);
}







void MyAnalysis::evaluateTopSys(){
//Ort::Env env(ORT_LOGGING_LEVEL_WARNING, "my_model");
//
//Ort::SessionOptions session_options;
//session_options.SetIntraOpNumThreads(1);
//
//Ort::Session session(
//    env,
//    "mymodel12_13TeV_MiNNLO_afterShower.onnx",
//    session_options
//);
//
//std::vector<float> input = {
//    pt, eta, phi, mass,
//    var5, var6, var7, var8, var9, var10
//};
//
//std::vector<int64_t> input_shape = {1, 10};
//
//Ort::MemoryInfo memory_info =
//    Ort::MemoryInfo::CreateCpu(
//        OrtArenaAllocator,
//        OrtMemTypeDefault);
//
//Ort::Value input_tensor =
//    Ort::Value::CreateTensor<float>(
//        memory_info,
//        input.data(),
//        input.size(),
//        input_shape.data(),
//        input_shape.size());
//
//Ort::AllocatorWithDefaultOptions allocator;
//
//auto input_name =
//    session.GetInputNameAllocated(0, allocator);
//
//auto output_name =
//    session.GetOutputNameAllocated(0, allocator);
//
//auto output_tensors = session.Run(
//    Ort::RunOptions{nullptr},
//    &input_name.get(),
//    &input_tensor,
//    1,
//    &output_name.get(),
//    1
//);
//
//float* output =
//    output_tensors[0].GetTensorMutableData<float>();
//
//std::cout << "NN output = " << output[0] << std::endl;

}	

void MyAnalysis::evaluateMVA(std::vector<jet_candidate*> *J, std::vector<lepton_candidate*> *L, std::vector<Z_candidate*> *Z, TString C, float metPt, float metPhi, float &MVAS_TU, float &MVAB_TU, float &MVAS_TC, float &MVAB_TC){
//  JigsawRecTZFCNC jigSawTZFCNC;
//  JigsawRecTHFCNC jigSawTHFCNC;
//  std::vector<Float_t> probs;
//  float rawBDT;
//  MVAS_TU=0;
//  MVAB_TU=1;
//  MVAS_TC=0;
//  MVAB_TC=1;
//  int bIndex=0;
//  float zValue=0;
//  int zIndex = 0;
//  int lZp=0;
//
//  int nB=0;
//  for (UInt_t l=0;l<J->size();l++){
//    if((*J)[l]->btagM_) nB++;
//  }
//
//  if(Z->size()>0){
//    zValue = (*Z)[0]->mass_;
//    zIndex = 0;
//    for (UInt_t i = 1; i < Z->size(); ++i) {
//      if (std::abs((*Z)[i]->mass_ - 91.1876) > std::abs(zValue - 91.1876)) {
//        zValue = (*Z)[i]->mass_;
//        zIndex = i;
//      }
//    }
//    if(abs((*Z)[zIndex]->mass_ - 91.1876) > 10) {
//      lZp=zIndex;
//    }
//    zValue = (*Z)[0]->mass_;
//    zIndex = 0;
//    for (UInt_t i = 1; i < Z->size(); ++i) {
//      if (std::abs((*Z)[i]->mass_ - 91.1876) < std::abs(zValue - 91.1876)) {
//        zValue = (*Z)[i]->mass_;
//        zIndex = i;
//      }
//    }
//    if(abs((*Z)[zIndex]->mass_- 91.1876)<10) {
//      lZp=zIndex;
//    }
//  }
//
//
//  TLorentzVector bt_tZFCNC, lt_tZFCNC, nut_tZFCNC, lpZ_tZFCNC, lmZ_tZFCNC ;
//  TLorentzVector hL_tHFCNC, hU_tHFCNC, hD_tHFCNC, tB_tHFCNC, tL_tHFCNC, met_tHFCNC;
//
//   bt_tZFCNC.SetPtEtaPhiM(0,0,0,0); nut_tZFCNC.SetPtEtaPhiM(0,0,0,0);
//   hU_tHFCNC.SetPtEtaPhiM(0,0,0,0); hD_tHFCNC.SetPtEtaPhiM(0,0,0,0); met_tHFCNC.SetPtEtaPhiM(0,0,0,0); tB_tHFCNC.SetPtEtaPhiM(0,0,0,0);
//   for (UInt_t l=0;l<J->size();l++){
//     if((*J)[l]->btagM_){
//       tB_tHFCNC=(*J)[l]->p4_;
//       bt_tZFCNC.SetPtEtaPhiM((*J)[l]->pt_,(*J)[l]->eta_,(*J)[l]->phi_,0);
//       bIndex=l;
//       break;
//     }
//   }
//   met_tHFCNC.SetPtEtaPhiM(metPt,0,metPhi,0);
//   nut_tZFCNC.SetPtEtaPhiM(metPt,0,metPhi,0);
//   float bestMass=10000;
//   for (UInt_t i=0;i<J->size();i++){
//     if(J->size()==2 && i!=bIndex) hU_tHFCNC=(*J)[i]->p4_;
//       for (UInt_t j=i+1;j<J->size();j++){
//         if(i==bIndex || j==bIndex) continue;
//         if(abs(((*J)[i]->p4_ + (*J)[j]->p4_).M()-80)<bestMass){
//          hU_tHFCNC=(*J)[i]->p4_; hD_tHFCNC=(*J)[j]->p4_;
//          bestMass=((*J)[i]->p4_ + (*J)[j]->p4_).M();
//        }
//      }
//   }
//
//  lt_tZFCNC.SetPtEtaPhiM(0,0,0,0); lpZ_tZFCNC.SetPtEtaPhiM(0,0,0,0); lmZ_tZFCNC.SetPtEtaPhiM(0,0,0,0);
//  hL_tHFCNC.SetPtEtaPhiM(0,0,0,0); tL_tHFCNC.SetPtEtaPhiM(0,0,0,0);
//  tL_tHFCNC=(*L)[0]->p4_;
//  hL_tHFCNC=(*L)[1]->p4_;
//  jigSawTHFCNC.Analyze(tL_tHFCNC, hL_tHFCNC, tB_tHFCNC, hU_tHFCNC, hD_tHFCNC, met_tHFCNC);
//  if(Z->size()>0 && L->size()>2){
//    lpZ_tZFCNC.SetPtEtaPhiM((*L)[(*Z)[lZp]->lep1_]->pt_,(*L)[(*Z)[lZp]->lep1_]->eta_,(*L)[(*Z)[lZp]->lep1_]->phi_,0);
//    lmZ_tZFCNC.SetPtEtaPhiM((*L)[(*Z)[lZp]->lep2_]->pt_,(*L)[(*Z)[lZp]->lep2_]->eta_,(*L)[(*Z)[lZp]->lep2_]->phi_,0);
//    for (UInt_t l=0;l<L->size();l++){
//      if(l!=(*Z)[lZp]->lep1_ && l!=(*Z)[lZp]->lep2_)  lt_tZFCNC.SetPtEtaPhiM((*L)[l]->pt_,(*L)[l]->eta_,(*L)[l]->phi_,0);
//    }
//  }
//  else{
//   if(L->size()>0) lpZ_tZFCNC.SetPtEtaPhiM((*L)[0]->pt_,(*L)[0]->eta_,(*L)[0]->phi_,0);
//   if(L->size()>1) lmZ_tZFCNC.SetPtEtaPhiM((*L)[1]->pt_,(*L)[1]->eta_,(*L)[1]->phi_,0);
//   if(L->size()>2) lt_tZFCNC.SetPtEtaPhiM((*L)[2]->pt_,(*L)[2]->eta_,(*L)[2]->phi_,0);
//  }
//  jigSawTZFCNC.Analyze(lt_tZFCNC, lpZ_tZFCNC, lmZ_tZFCNC, bt_tZFCNC,nut_tZFCNC);
//
//
//  MVA_nJets=J->size();
//  MVA_jet1Pt=0;
//  if(J->size()>0){
//    MVA_jet1Pt=(*J)[0]->pt_;
//   for (UInt_t l=0;l<J->size();l++){
//     if((*J)[l]->btagM_){
//       MVA_bJetPt=(*J)[l]->pt_;
//       MVA_bJetEta=(*J)[l]->eta_;
//       break;
//     }
//   }
//  }
//  MVA_tH_topMass=jigSawTHFCNC.T->GetMass();
//  MVA_tH_HMass=jigSawTHFCNC.H->GetMass();
//  MVA_tH_WtopMass=jigSawTHFCNC.WT->GetMass();
//  MVA_tH_W1HMass=jigSawTHFCNC.W1H->GetMass();
//  MVA_tH_W2HMass=jigSawTHFCNC.W2H->GetMass();
//  MVA_tH_HPt=jigSawTHFCNC.H->GetFourVector().Pt();
//  MVA_tH_HEta=jigSawTHFCNC.H->GetFourVector().Eta();
//  MVA_tH_topPt=jigSawTHFCNC.T->GetFourVector().Pt();
//  MVA_tH_topEta=jigSawTHFCNC.T->GetFourVector().Eta();
//  MVA_tH_drWtopB=deltaR(jigSawTHFCNC.WT->GetFourVector().Eta(),jigSawTHFCNC.WT->GetFourVector().Phi(),tB_tHFCNC.Eta(),tB_tHFCNC.Phi());
//  MVA_tH_drW1HW2H=deltaR(jigSawTHFCNC.W1H->GetFourVector().Eta(),jigSawTHFCNC.W1H->GetFourVector().Phi(),jigSawTHFCNC.W2H->GetFourVector().Eta(),jigSawTHFCNC.W2H->GetFourVector().Phi());
//
//  MVA_tZ_topMass=jigSawTZFCNC.T->GetMass();
//  MVA_tZ_ZMass=jigSawTZFCNC.Z->GetMass();
//  MVA_tZ_WtopMass=jigSawTZFCNC.W->GetMass();;
//  MVA_tZ_ZPt=jigSawTZFCNC.Z->GetFourVector().Pt();
//  MVA_tZ_ZEta=jigSawTZFCNC.Z->GetFourVector().Eta();
//  MVA_tZ_topPt=jigSawTZFCNC.T->GetFourVector().Pt();
//  MVA_tZ_topEta=jigSawTZFCNC.T->GetFourVector().Eta();
//
//  MVA_lep1Pt=(*L)[0]->pt_;
//  MVA_lep2Pt=(*L)[1]->pt_;
//  MVA_lep1Eta=(*L)[0]->eta_;
//  MVA_lep2Eta=(*L)[1]->eta_;
//  MVA_llM=((*L)[0]->p4_ + (*L)[1]->p4_).M();
//  MVA_llPt=((*L)[0]->p4_ + (*L)[1]->p4_).Pt();
//  MVA_llDr=deltaR((*L)[0]->eta_,(*L)[0]->phi_,(*L)[1]->eta_,(*L)[1]->phi_);
//  MVA_llDphi=abs(deltaPhi((*L)[0]->phi_,(*L)[1]->phi_));
//  if(L->size()>2){
//    MVA_lep3Pt= (*L)[2]->pt_;
//    MVA_lep3Eta= (*L)[2]->eta_;
//  }
//  if(C.Contains("2l")){
//    rawBDT =  readerMVA2lss_TU->EvaluateMVA("BDT::BDT");
//    MVAS_TU=(rawBDT + 1.0);  // Maps [-1, 1] to [0, 2]
//    MVAB_TU=1;
//    rawBDT =  readerMVA2lss_TC->EvaluateMVA("BDT::BDT");
//    MVAS_TC=(rawBDT + 1.0);
//    MVAB_TC=1;
//  }
//  if(C.Contains("3lonZ")){
//    probs = readerMVA3lonZ_TU->EvaluateMulticlass("BDT::BDT");
//    for (size_t j = 0; j < probs.size()-1; ++j)   MVAS_TU=MVAS_TU+probs[j];
//    MVAB_TU=probs[probs.size()-1];
//    probs = readerMVA3lonZ_TC->EvaluateMulticlass("BDT::BDT");
//    for (size_t j = 0; j < probs.size()-1; ++j)   MVAS_TC=MVAS_TC+probs[j];
//    MVAB_TC=probs[probs.size()-1];
//  }
//
//  if(C.Contains("3loffZhigh")){
//    probs = readerMVA3loffZ_TU->EvaluateMulticlass("BDT::BDT");
//    for (size_t j = 0; j < probs.size()-1; ++j)   MVAS_TU=MVAS_TU+probs[j];
//    MVAB_TU=probs[probs.size()-1];
//    probs = readerMVA3loffZ_TC->EvaluateMulticlass("BDT::BDT");
//    for (size_t j = 0; j < probs.size()-1; ++j)   MVAS_TC=MVAS_TC+probs[j];
//    MVAB_TC=probs[probs.size()-1];
//  }
}

bool MyAnalysis::jethasTopB(float eta, float phi){
  if (data != "mc") return false;	
  bool foundTop = false;	
  for (unsigned int iGen = 0; iGen < nGenPart; ++iGen) {
    int pdgId = GenPart_pdgId[iGen];
    if (abs(pdgId) != 5)
        continue;
    if(deltaR(GenPart_eta[iGen],GenPart_phi[iGen],eta,phi)>0.8)
	continue;    
    Int_t parentIdx = GenPart_genPartIdxMother[iGen];
    if (parentIdx < 0) continue; 
    int pdg = std::abs(GenPart_pdgId[parentIdx]);
    if (pdg == 6) {
      foundTop = true;
      break;
    }
  }
  return foundTop;
}

bool MyAnalysis::isFromTop(Int_t id){
  if (id < 0 || id >= nGenPart){
    return false;
  }
  else{
    Int_t parentIdx = GenPart_genPartIdxMother[id];
    bool foundTop = false;
    bool foundW = false;
    while (parentIdx != -1) {
      int pdg = std::abs(GenPart_pdgId[parentIdx]);
      if (pdg == 24)
          foundW = true;
      if (pdg == 6) {
          foundTop = true;
          break;
      }
      parentIdx = GenPart_genPartIdxMother[parentIdx];
    }
    return foundW && foundTop;
  }
}

bool MyAnalysis::isFromWZTau(Int_t id){
  if (id < 0 || id >= nGenPart){
    return false;
  }
  else{
    Int_t parentIdx = GenPart_genPartIdxMother[id];
    bool foundTop = false;
    bool foundW = false;
    bool foundZ = false;
    bool foundTau = false;
    while (parentIdx != -1) {
      int pdg = std::abs(GenPart_pdgId[parentIdx]);
      if (pdg == 15)
          foundTau = true;
      if (pdg == 23)
          foundZ = true;
      if (pdg == 24)
          foundW = true;
      if (pdg == 6) 
          foundTop = true;
      parentIdx = GenPart_genPartIdxMother[parentIdx];
    }
    return ((foundW || foundZ || foundTau) && !foundTop);
  }
}

bool MyAnalysis::overlapRemoval(double Et_cut, double Eta_cut, double dR_cut, bool verbose, bool reversePtCut){
    bool haveOverlap = false;
    vector<int> extraPIDIgnore={22};
    for(int mcInd=0; mcInd<nGenPart; ++mcInd){
        if(GenPart_pdgId[mcInd]==22){

            bool parentagePass=false;
            vector<double> minDR_Result = {-1.,0.};
            bool Overlaps = false;
            int maxPDGID = 0;
            bool ptCut;
            if(reversePtCut) ptCut=GenPart_pt[mcInd] < Et_cut;
            else ptCut= GenPart_pt[mcInd] >= Et_cut;
            if (ptCut &&
                fabs(GenPart_eta[mcInd]) <= Eta_cut){

                Int_t parentIdx = mcInd;
                int motherPDGID = 0;
                bool fromTopDecay = false;
                while (parentIdx != -1){
                    motherPDGID = std::abs(GenPart_pdgId[parentIdx]);
                    maxPDGID = std::max(maxPDGID,motherPDGID);
                    parentIdx = GenPart_genPartIdxMother[parentIdx];
                }

                bool parentagePass = maxPDGID < 37;
                if (parentagePass) {
                    minDR_Result= minGenDr(mcInd, extraPIDIgnore);
                    if(minDR_Result.at(0) > dR_cut) {
                        haveOverlap = true;
                        Overlaps = true;
                    }
                }
            }
            if (verbose){
                cout << " gen particle idx="<<mcInd << " pdgID="<<GenPart_pdgId[mcInd] << " status="<<GenPart_status[mcInd] << " pt="<<GenPart_pt[mcInd] << " eta=" << GenPart_eta[mcInd] << " parentage=" << (maxPDGID < 37) << " maxPDGID=" << maxPDGID << " minDR="<<minDR_Result.at(0) << " closestInd="<<minDR_Result.at(1) << " closestPDGID="<<GenPart_pdgId[(int)minDR_Result.at(1)]<<" OVERLAPS="<<Overlaps<<endl;
            }
        }
    }
    return haveOverlap;
}

std::vector<double> MyAnalysis::minGenDr(int myInd, std::vector<int> ignorePID){
    double myEta = GenPart_eta[myInd];
    double myPhi = GenPart_phi[myInd];
    int myPID = GenPart_pdgId[myInd];

    double mindr = 999.0;
    double dr;
    int bestInd = -1;
    for( int oind = 0; oind < nGenPart; oind++){
        if(oind == myInd) continue;
        if(GenPart_status[oind] != 1) continue; // check if it's final state
        if(GenPart_pt[oind] < 5)  continue;
        if(abs(GenPart_pt[oind] - GenPart_pt[myInd]) < 0.01 && (GenPart_pdgId[oind] == GenPart_pdgId[myInd]) && abs(GenPart_eta[oind] - GenPart_eta[myInd]) < 0.01)  continue; // skip if same particle
        int opid = abs(GenPart_pdgId[oind]);
        if(opid == 12 || opid == 14 || opid == 16) continue; // skip neutrinos
        if(std::find(ignorePID.begin(),ignorePID.end(),opid) != ignorePID.end()) continue; //skip any pid in ignorePID vector
        dr = dR(myEta, myPhi, GenPart_eta[oind], GenPart_phi[oind]);
        if( mindr > dr ) {
            //check if the second particle is a decay product of the first
            int genParentIdx = GenPart_genPartIdxMother[oind];
            bool isDecay = false;
            while (genParentIdx>=myInd){
                if (genParentIdx==myInd) isDecay = true;
                genParentIdx = GenPart_genPartIdxMother[genParentIdx];
            }
            if (isDecay) continue;

            mindr = dr;
            bestInd = oind;
        }
    }
    vector<double> v;
    v.push_back(mindr);
    v.push_back((double)bestInd);
    return v;
}

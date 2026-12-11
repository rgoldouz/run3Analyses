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

    // --- Category 0: Resolved (m_llbb) ---
    if (ntjet == 0) {
        for (const auto* j : jets04) {
            if (!j->btagM_) continue;
            if (!out.bjet1) out.bjet1 = j;
            else { out.bjet2 = j; break; }
        }
        if (!out.bjet1 || !out.bjet2) return out;

        out.pairedLep1 = l1->p4_;
        out.pairedLep2 = l2->p4_;

        if (deltaR(l1->eta_, l1->phi_, out.bjet1->eta_, out.bjet1->phi_) <
            deltaR(l1->eta_, l1->phi_, out.bjet2->eta_, out.bjet2->phi_)) {
            out.visTop1 = out.pairedLep1 + out.bjet1->p4_;
            out.visTop2 = out.pairedLep2 + out.bjet2->p4_;
        } else {
            out.visTop1 = out.pairedLep1 + out.bjet2->p4_;
            out.visTop2 = out.pairedLep2 + out.bjet1->p4_;
        }
        out.recoTop1 = out.visTop1;
        out.recoTop2 = out.visTop2;
        out.mass = (out.recoTop1 + out.recoTop2).M();
    }
    // --- Category 1: Semi-boosted (1 AK8 top + 1 iso lep + 1 AK4 b-jet) ---
    else if (ntjet == 1) {
        bool isl1lep1 = false;
        for (const auto* jet : jets08) {
            if (jet->lepFlavor_ > 0 && jet->istop(jet->topTagBDT_, year)) {
                out.ak8Jet1 = jet;
                jet1 = jet->p4_;
                out.pairedLep1 = (*selectedNonIsoLeptons)[jet->selectedLepIndex_]->p4_;
		const auto* matchedLep = (*selectedNonIsoLeptons)[jet->selectedLepIndex_];
                isl1lep1 = (l1->lep_ == matchedLep->lep_ && l1->indice_ == matchedLep->indice_);
                break;
            }
        }
        for (const auto* j : jets04) {
            if (!j->btagM_) continue;
            if (deltaR(j->eta_, j->phi_, jet1.Eta(), jet1.Phi()) < 0.8) continue;
            out.bjet2 = j;
            break;
        }
        if (!out.ak8Jet1 || !out.bjet2) return out;

        out.pairedLep2 = isl1lep1 ? l2->p4_ : l1->p4_;
        jet2 = out.bjet2->p4_ + out.pairedLep2;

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
    // --- Category 2: Fully boosted (2 AK8 tops) ---
    else if (ntjet == 2) {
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

    ttMassReg_lep1Pt = S; ttMassReg_lep1Eta = S; ttMassReg_lep1Phi = S; ttMassReg_lep1InJet = false;
    ttMassReg_lep2Pt = S; ttMassReg_lep2Eta = S; ttMassReg_lep2Phi = S; ttMassReg_lep2InJet = false;
    ttMassReg_llDr = S;

    ttMassReg_topJet1Pt = S; ttMassReg_topJet1Eta = S; ttMassReg_topJet1Phi = S; ttMassReg_topJet1Mass = S;
    ttMassReg_topJet1PtlFrac = S; ttMassReg_topJet1Drlj = S; 
    ttMassReg_topJet2Pt = S; ttMassReg_topJet2Eta = S; ttMassReg_topJet2Phi = S; ttMassReg_topJet2Mass = S;
    ttMassReg_topJet2PtlFrac = S; ttMassReg_topJet2Drlj = S; 
    ttMassReg_ttDphi = S; ttMassReg_ttDeta = S;

    ttMassReg_recoTop1Pt = S; ttMassReg_recoTop1Eta = S; ttMassReg_recoTop1Mass = S;
    ttMassReg_recoTop2Pt = S; ttMassReg_recoTop2Eta = S; ttMassReg_recoTop2Mass = S;
    ttMassReg_ttPt = S; ttMassReg_ttRapidity = S; ttMassReg_ttDy = S;

    ttMassReg_nu1Pt = S; ttMassReg_nu2Pt = S; ttMassReg_nu1X = S; ttMassReg_nu2X = S;
    ttMassReg_nu1XOverJetP = S; ttMassReg_nu2XOverJetP = S;
    ttMassReg_nu1XOverLepP = S; ttMassReg_nu2XOverLepP = S;
    ttMassReg_solverOK = false; ttMassReg_solverAtEdge = false;
    ttMassReg_chi2Total = S; ttMassReg_chi2M1 = S; ttMassReg_chi2M2 = S; ttMassReg_chi2Met = S; ttMassReg_chi2Reg = S;
    ttMassReg_solverLambda = S; ttMassReg_metResX = S; ttMassReg_metResY = S; ttMassReg_metResMag = S;

    ttMassReg_metPt = S; ttMassReg_metPhi = S; ttMassReg_metSig = S;
    ttMassReg_metTopJet1DPhi = S; ttMassReg_metTopJet2DPhi = S;
    ttMassReg_metL1DPhi = S; ttMassReg_metL2DPhi = S;
    ttMassReg_metParL1 = S; ttMassReg_metParL2 = S;

    ttMassReg_HT = S; ttMassReg_ST = S; ttMassReg_visMtt = S; ttMassReg_visPt = S; ttMassReg_visMetMtt = S;
    ttMassReg_mT_l1Met = S; ttMassReg_mT_l2Met = S; ttMassReg_nPV = -999;

    ttMassReg_nAk4 = -999;
    ttMassReg_ak4Jet1Pt = S; ttMassReg_ak4Jet1Eta = S; ttMassReg_ak4Jet1Phi = S; ttMassReg_ak4Jet1Mass = S; ttMassReg_ak4Jet1Isb = false; 
    ttMassReg_ak4Jet2Pt = S; ttMassReg_ak4Jet2Eta = S; ttMassReg_ak4Jet2Phi = S; ttMassReg_ak4Jet2Mass = S; ttMassReg_ak4Jet2Isb = false; 
    ttMassReg_ak4Jet3Pt = S; ttMassReg_ak4Jet3Eta = S; ttMassReg_ak4Jet3Phi = S; ttMassReg_ak4Jet3Mass = S; ttMassReg_ak4Jet3Isb = false; 

    ttMassReg_mL1B1 = S; ttMassReg_mL1B2 = S; ttMassReg_mL2B1 = S; ttMassReg_mL2B2 = S;
    ttMassReg_dRL1B1 = S; ttMassReg_dRL1B2 = S; ttMassReg_dRL2B1 = S; ttMassReg_dRL2B2 = S;

    ttMassReg_category = -1;
    ttMassReg_recoMtt = S; ttMassReg_genMtt = S; ttMassReg_regMtt = S; ttMassReg_genNu1X = S; ttMassReg_genNu2X = S;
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
    bool& dyInZPass,
    EventVars& ev
) {
  resetVecInt(reg);
  resetVecInt(allCh);
  dyInZPass = false;
  ev = EventVars{}; // Reset all observable fields to defaults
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

  // 5. Check lepton isolation (must not overlap with a top-tagged AK8 jet)
//  auto isIsolated = [&](const lepton_candidate* lep, bool overlapsTopJet) -> bool {
//    if (overlapsTopJet) return false;
//    if (lep->lep_ == 1)  return Electron_miniPFRelIso_all[lep->indice_] < 0.2;
//    if (lep->lep_ == 10) return Muon_miniPFRelIso_all[lep->indice_] < 0.2;
//    return false;
//  };

  const bool lep0Iso = lep0->iso2d_;
  const bool lep1Iso = lep1->iso2d_;

  // 6. Activate matching regions
  auto setRegion = [&](const std::string& name) {
    int idx = getVecPos(regions, name);
    if (idx >= 0 && idx < static_cast<int>(reg.size())) {
      reg[idx] = idx;
    }
  };

  setRegion("All");
  if (jets08.size() == 0 && lep0Iso && lep1Iso) {
    setRegion("AllLepIso");
    if (ntjet == 0) {
      if (nbjet == 1) setRegion("1b0j");
      else if (nbjet == 2) setRegion("2b0j");
    }
  }

  if (jets08.size() == 1 && (lep0Iso || lep1Iso)) {
    if (ntjet == 0 && nbjet == 1) setRegion("1j0t");
    else if (ntjet == 1) setRegion("1j1t");
  }

  if (jets08.size() >= 2) {
    if (ntjet == 0 && nbjet == 2) setRegion("2j0t");
    else if (ntjet == 1 && nbjet == 1) setRegion("2j1t");
    else if (ntjet == 2) setRegion("2j2t");
  }

  // 7. Populate remaining EventVars observables (MET, ttbar reco, leading clean jet, top-tag jet)
  ev.Met      = metPt;
  ev.MetPhi   = metPhi;
  ev.nVtx     = PV_npvs;
  ev.nVtxGood = PV_npvsGood;
  ev.rho      = Rho_fixedGridRhoFastjetAll;

  if (!jets04.empty()){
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

// Call updated recoTT
  RecoTTOutput ttOut = recoTT(lep0, lep1, jets04, jets08, metPt, metPhi, ntjet);
  ev.ttM  = ttOut.mass;
  ev.ttDY = (ttOut.mass > 0) ? std::abs(ttOut.recoTop1.Rapidity() - ttOut.recoTop2.Rapidity()) : -999.f;

  // Determine analysis category (0, 1, 2; -1 if event fails category cuts)
  int regCat = -1;
  if (ntjet == 2) {
      regCat = 2;
  } else if (ntjet == 1 && (lep0Iso || lep1Iso)) {
      regCat = 1;
  } else if (ntjet == 0 && (lep0Iso && lep1Iso)) {
      regCat = 0;
  }
  ttMassReg_category = regCat;

  if (regCat >= 0 && ttOut.mass > 0.0f) {
      // 1. Leptons (pT-ordered)
      ttMassReg_lep1Pt    = lep0->pt_;
      ttMassReg_lep1Eta   = lep0->eta_;
      ttMassReg_lep1Phi   = lep0->phi_;
      ttMassReg_lep1InJet = lep0IntJet;

      ttMassReg_lep2Pt    = lep1->pt_;
      ttMassReg_lep2Eta   = lep1->eta_;
      ttMassReg_lep2Phi   = lep1->phi_;
      ttMassReg_lep2InJet = lep1IntJet;
      ttMassReg_llDr      = ev.llDr;

      // 2. Visible Top Candidates (visTop1 / visTop2)
      ttMassReg_topJet1Pt      = ttOut.visTop1.Pt();
      ttMassReg_topJet1Eta     = ttOut.visTop1.Eta();
      ttMassReg_topJet1Phi     = ttOut.visTop1.Phi();
      ttMassReg_topJet1Mass    = ttOut.visTop1.M();
      ttMassReg_topJet1PtlFrac = (ttOut.visTop1.Pt() > 0) ? (ttOut.pairedLep1.Pt() / ttOut.visTop1.Pt()) : -999.f;
      ttMassReg_topJet1Drlj    = deltaR(ttOut.pairedLep1.Eta(), ttOut.pairedLep1.Phi(), ttOut.visTop1.Eta(), ttOut.visTop1.Phi());

      ttMassReg_topJet2Pt      = ttOut.visTop2.Pt();
      ttMassReg_topJet2Eta     = ttOut.visTop2.Eta();
      ttMassReg_topJet2Phi     = ttOut.visTop2.Phi();
      ttMassReg_topJet2Mass    = ttOut.visTop2.M();
      ttMassReg_topJet2PtlFrac = (ttOut.visTop2.Pt() > 0) ? (ttOut.pairedLep2.Pt() / ttOut.visTop2.Pt()) : -999.f;
      ttMassReg_topJet2Drlj    = deltaR(ttOut.pairedLep2.Eta(), ttOut.pairedLep2.Phi(), ttOut.visTop2.Eta(), ttOut.visTop2.Phi());

      ttMassReg_ttDphi = std::abs(deltaPhi(ttOut.visTop1.Phi(), ttOut.visTop2.Phi()));
      ttMassReg_ttDeta = std::abs(ttOut.visTop1.Eta() - ttOut.visTop2.Eta());

      // 3. Reconstructed Tops & ttbar System
      TLorentzVector p4tt = ttOut.recoTop1 + ttOut.recoTop2;
      ttMassReg_recoTop1Pt   = ttOut.recoTop1.Pt();
      ttMassReg_recoTop1Eta  = ttOut.recoTop1.Eta();
      ttMassReg_recoTop1Mass = ttOut.recoTop1.M();
      ttMassReg_recoTop2Pt   = ttOut.recoTop2.Pt();
      ttMassReg_recoTop2Eta  = ttOut.recoTop2.Eta();
      ttMassReg_recoTop2Mass = ttOut.recoTop2.M();
      ttMassReg_ttPt         = p4tt.Pt();
      ttMassReg_ttRapidity   = p4tt.Rapidity();
      ttMassReg_ttDy         = std::abs(ttOut.recoTop1.Rapidity() - ttOut.recoTop2.Rapidity());
      ttMassReg_recoMtt      = ttOut.mass;

      // 4. Solver Outputs & Quality (Cat 1 & 2; stays -999 in Cat 0)
      if (regCat >= 1) {
          const auto& s = ttOut.solver;
          ttMassReg_nu1Pt        = s.nu1.Pt();
          ttMassReg_nu2Pt        = s.nu2.Pt();
          ttMassReg_nu1X         = s.x1;
          ttMassReg_nu2X         = s.x2;
          ttMassReg_nu1XOverJetP = (ttOut.visTop1.P() > 0) ? (s.x1 / ttOut.visTop1.P()) : -999.f;
          ttMassReg_nu2XOverJetP = (ttOut.visTop2.P() > 0) ? (s.x2 / ttOut.visTop2.P()) : -999.f;
          ttMassReg_nu1XOverLepP = (ttOut.pairedLep1.P() > 0) ? (s.x1 / ttOut.pairedLep1.P()) : -999.f;
          ttMassReg_nu2XOverLepP = (ttOut.pairedLep2.P() > 0) ? (s.x2 / ttOut.pairedLep2.P()) : -999.f;

          ttMassReg_solverOK     = s.ok;
          ttMassReg_solverAtEdge = s.atEdge;
          ttMassReg_chi2Total    = s.chi2;
          ttMassReg_chi2M1       = s.chi2_m1;
          ttMassReg_chi2M2       = s.chi2_m2;
          ttMassReg_chi2Met      = s.chi2_met;
          ttMassReg_chi2Reg      = s.chi2_reg;
          ttMassReg_solverLambda = s.lambda;
          ttMassReg_metResX      = s.metResX;
          ttMassReg_metResY      = s.metResY;
          ttMassReg_metResMag    = std::hypot(s.metResX, s.metResY);
      }

      // 5. MET & Geometry
      TVector2 metVec(metPt * std::cos(metPhi), metPt * std::sin(metPhi));
      TVector2 uLep1(lep0->p4_.Px(), lep0->p4_.Py());
      TVector2 uLep2(lep1->p4_.Px(), lep1->p4_.Py());

      ttMassReg_metPt          = metPt;
      ttMassReg_metPhi         = metPhi;
      ttMassReg_metSig         = PuppiMET_significance; 
      ttMassReg_metTopJet1DPhi = std::abs(deltaPhi(metPhi, ttOut.visTop1.Phi()));
      ttMassReg_metTopJet2DPhi = std::abs(deltaPhi(metPhi, ttOut.visTop2.Phi()));
      ttMassReg_metL1DPhi      = std::abs(deltaPhi(metPhi, lep0->phi_));
      ttMassReg_metL2DPhi      = std::abs(deltaPhi(metPhi, lep1->phi_));
      ttMassReg_metParL1       = (uLep1.Mod() > 0) ? (metVec * uLep1.Unit()) : -999.f;
      ttMassReg_metParL2       = (uLep2.Mod() > 0) ? (metVec * uLep2.Unit()) : -999.f;

      // 6. Global & Transverse Baselines
      float ht = 0.0f;
      for (const auto* j : jets04) ht += j->pt_;
      for (const auto* j : jets08) ht += j->pt_;
      TLorentzVector p4Vis = ttOut.visTop1 + ttOut.visTop2;
      TLorentzVector p4Met;
      p4Met.SetPtEtaPhiM(metPt, 0.0, metPhi, 0.0);

      float ht_had = ht;
      if (lep0IntJet) ht_had -= lep0->pt_;
      if (lep1IntJet) ht_had -= lep1->pt_;

      ttMassReg_HT = ht_had;
      ttMassReg_ST = ht_had + lep0->pt_ + lep1->pt_ + metPt;

      ttMassReg_visMtt    = p4Vis.M();
      ttMassReg_visPt     = p4Vis.Pt();
      ttMassReg_visMetMtt = (p4Vis + p4Met).M();
      ttMassReg_mT_l1Met  = std::sqrt(2.0f * lep0->pt_ * metPt * (1.0f - std::cos(deltaPhi(lep0->phi_, metPhi))));
      ttMassReg_mT_l2Met  = std::sqrt(2.0f * lep1->pt_ * metPt * (1.0f - std::cos(deltaPhi(lep1->phi_, metPhi))));
      ttMassReg_nPV       = PV_npvs;

      // 7. Leading 3 AK4 Jets
      ttMassReg_nAk4 = static_cast<int>(jets04.size());
      auto fillAk4 = [&](size_t idx, float& pt, float& eta, float& phi, float& m, bool& isb) {
          if (idx >= jets04.size()) return;
          const auto* j = jets04[idx];
          pt    = j->pt_;
          eta   = j->eta_;
          phi   = j->phi_;
          m     = j->p4_.M();
          isb   = j->btagM_;
      };
      fillAk4(0, ttMassReg_ak4Jet1Pt, ttMassReg_ak4Jet1Eta, ttMassReg_ak4Jet1Phi, ttMassReg_ak4Jet1Mass, ttMassReg_ak4Jet1Isb);
      fillAk4(1, ttMassReg_ak4Jet2Pt, ttMassReg_ak4Jet2Eta, ttMassReg_ak4Jet2Phi, ttMassReg_ak4Jet2Mass, ttMassReg_ak4Jet2Isb);
      fillAk4(2, ttMassReg_ak4Jet3Pt, ttMassReg_ak4Jet3Eta, ttMassReg_ak4Jet3Phi, ttMassReg_ak4Jet3Mass, ttMassReg_ak4Jet3Isb);

      // 8. Category 0 Lepton-b Pairings
      if (regCat == 0 && ttOut.bjet1 && ttOut.bjet2) {
          ttMassReg_mL1B1  = (lep0->p4_ + ttOut.bjet1->p4_).M();
          ttMassReg_mL1B2  = (lep0->p4_ + ttOut.bjet2->p4_).M();
          ttMassReg_mL2B1  = (lep1->p4_ + ttOut.bjet1->p4_).M();
          ttMassReg_mL2B2  = (lep1->p4_ + ttOut.bjet2->p4_).M();
          ttMassReg_dRL1B1 = deltaR(lep0->eta_, lep0->phi_, ttOut.bjet1->eta_, ttOut.bjet1->phi_);
          ttMassReg_dRL1B2 = deltaR(lep0->eta_, lep0->phi_, ttOut.bjet2->eta_, ttOut.bjet2->phi_);
          ttMassReg_dRL2B1 = deltaR(lep1->eta_, lep1->phi_, ttOut.bjet1->eta_, ttOut.bjet1->phi_);
          ttMassReg_dRL2B2 = deltaR(lep1->eta_, lep1->phi_, ttOut.bjet2->eta_, ttOut.bjet2->phi_);
      }
      // 8.5 Evaluate ONNX Mass Regression (runs for Data, MC, and all systematic shifts)
      ttMassReg_regMtt = evaluateRegMtt();
      ev.ttM_reg = ttMassReg_regMtt;
      // 9. MC Truth Diagnostics (genMtt & genNu1X/genNu2X matched to pairedLep1/pairedLep2)
      if (data == "mc") {
          std::vector<TLorentzVector> genTops;
          std::vector<TLorentzVector> genNus;
          for (unsigned int iGen = 0; iGen < nGenPart; ++iGen) {
              int pid = std::abs(GenPart_pdgId[iGen]);
              // Last-copy top quarks (statusFlags bit 13 = 8192)
              if (pid == 6 && (GenPart_statusFlags[iGen] & (1 << 13))) {
                  TLorentzVector t;
                  t.SetPtEtaPhiM(GenPart_pt[iGen], GenPart_eta[iGen], GenPart_phi[iGen], GenPart_mass[iGen]);
                  genTops.push_back(t);
              }
              // Final-state neutrinos from W->top decay
              if ((pid == 12 || pid == 14 || pid == 16) && GenPart_status[iGen] == 1 && isFromTop(iGen)) {
                  TLorentzVector nu;
                  nu.SetPtEtaPhiM(GenPart_pt[iGen], GenPart_eta[iGen], GenPart_phi[iGen], 0.0);
                  genNus.push_back(nu);
              }
          }
          if (genTops.size() == 2) {
              ttMassReg_genMtt = (genTops[0] + genTops[1]).M();
          }
          if (genNus.size() == 2) {
              double dR_01 = deltaR(genNus[0].Eta(), genNus[0].Phi(), ttOut.pairedLep1.Eta(), ttOut.pairedLep1.Phi()) +
                             deltaR(genNus[1].Eta(), genNus[1].Phi(), ttOut.pairedLep2.Eta(), ttOut.pairedLep2.Phi());
              double dR_10 = deltaR(genNus[1].Eta(), genNus[1].Phi(), ttOut.pairedLep1.Eta(), ttOut.pairedLep1.Phi()) +
                             deltaR(genNus[0].Eta(), genNus[0].Phi(), ttOut.pairedLep2.Eta(), ttOut.pairedLep2.Phi());
              if (dR_01 <= dR_10) {
                  ttMassReg_genNu1X = genNus[0].P();
                  ttMassReg_genNu2X = genNus[1].P();
              } else {
                  ttMassReg_genNu1X = genNus[1].P();
                  ttMassReg_genNu2X = genNus[0].P();
              }
          }
      }
      // 10. Event Metadata
      ttMassReg_run    = run;
      ttMassReg_lumi   = luminosityBlock;
      ttMassReg_event  = event;
  }

  return true;
}

float MyAnalysis::evaluateRegMtt() {
    if (ttMassReg_category < 0 || ttMassReg_category > 2 || ttMassReg_recoMtt <= 50.0f) {
        return ttMassReg_recoMtt;
    }

    // 63 common features in exact models/ttMassReg_cat*_features.txt order
    std::vector<float> feats = {
        ttMassReg_lep1Pt, ttMassReg_lep1Eta, static_cast<float>(ttMassReg_lep1InJet),
        ttMassReg_lep2Pt, ttMassReg_lep2Eta, static_cast<float>(ttMassReg_lep2InJet),
        ttMassReg_llDr,
        ttMassReg_topJet1Pt, ttMassReg_topJet1Eta, ttMassReg_topJet1Mass,
        ttMassReg_topJet1PtlFrac, ttMassReg_topJet1Drlj,
        ttMassReg_topJet2Pt, ttMassReg_topJet2Eta, ttMassReg_topJet2Mass,
        ttMassReg_topJet2PtlFrac, ttMassReg_topJet2Drlj, 
        ttMassReg_ttDphi, ttMassReg_ttDeta,
        ttMassReg_recoTop1Pt, ttMassReg_recoTop1Eta, ttMassReg_recoTop1Mass,
        ttMassReg_recoTop2Pt, ttMassReg_recoTop2Eta, ttMassReg_recoTop2Mass,
        ttMassReg_ttPt, ttMassReg_ttRapidity, ttMassReg_ttDy,
        ttMassReg_metPt, ttMassReg_metSig,
        ttMassReg_metTopJet1DPhi, ttMassReg_metTopJet2DPhi,
        ttMassReg_metL1DPhi, ttMassReg_metL2DPhi,
        ttMassReg_metParL1, ttMassReg_metParL2,
        ttMassReg_HT, ttMassReg_ST,
        ttMassReg_visMtt, ttMassReg_visPt, ttMassReg_visMetMtt,
        ttMassReg_mT_l1Met, ttMassReg_mT_l2Met, static_cast<float>(ttMassReg_nPV),
        static_cast<float>(ttMassReg_nAk4),
        ttMassReg_ak4Jet1Pt, ttMassReg_ak4Jet1Eta, ttMassReg_ak4Jet1Mass,
        static_cast<float>(ttMassReg_ak4Jet1Isb), 
        ttMassReg_ak4Jet2Pt, ttMassReg_ak4Jet2Eta, ttMassReg_ak4Jet2Mass,
        static_cast<float>(ttMassReg_ak4Jet2Isb), 
        ttMassReg_ak4Jet3Pt, ttMassReg_ak4Jet3Eta, ttMassReg_ak4Jet3Mass,
        static_cast<float>(ttMassReg_ak4Jet3Isb), 
        ttMassReg_recoMtt
    };

    if (ttMassReg_category == 0) {
        // +8 Cat 0 pairing features (71 total)
        feats.insert(feats.end(), {
            ttMassReg_mL1B1, ttMassReg_mL1B2, ttMassReg_mL2B1, ttMassReg_mL2B2,
            ttMassReg_dRL1B1, ttMassReg_dRL1B2, ttMassReg_dRL2B1, ttMassReg_dRL2B2
        });
    } else {
        // +19 Cat 1 & 2 solver features (82 total)
        feats.insert(feats.end(), {
            ttMassReg_nu1Pt, ttMassReg_nu2Pt, ttMassReg_nu1X, ttMassReg_nu2X,
            ttMassReg_nu1XOverJetP, ttMassReg_nu2XOverJetP,
            ttMassReg_nu1XOverLepP, ttMassReg_nu2XOverLepP,
            static_cast<float>(ttMassReg_solverOK), static_cast<float>(ttMassReg_solverAtEdge),
            ttMassReg_chi2Total, ttMassReg_chi2M1, ttMassReg_chi2M2,
            ttMassReg_chi2Met, ttMassReg_chi2Reg,
            ttMassReg_solverLambda, ttMassReg_metResX, ttMassReg_metResY, ttMassReg_metResMag
        });
    }

    return massRegressor_.predictRegMtt(ttMassReg_category, ttMassReg_recoMtt, feats);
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

#pragma once

#include "../JecApplication.h"
#include "InputNanoReader.hpp"
#include "OutputHistWriter.hpp"

namespace CollectJetMet {

/**
 * @brief Select AK8 jets from NanoAOD and record their pT.
 *
 *  - Applies a minimal kinematic selection: pT > 100 GeV and |eta| < 5.2.
 *  - Returns the list of selected FatJet indices.
 *  - Fills a "Nano-level" AK8 pT histogram so we can later compare
 *    distributions before/after corrections.
 */
std::vector<UInt_t> collectAK8Jets(const InputNanoReader::NanoTree& nanoT, TH1F* hNano) {
    std::vector<UInt_t> idxs;
    idxs.reserve(nanoT.nFatJet);
    for (UInt_t j = 0; j < nanoT.nFatJet; ++j) {
        // Basic AK8 selection for this tutorial (can be tightened by users)
        if (nanoT.FatJet_pt[j] < 100 || std::abs(nanoT.FatJet_eta[j]) > 5.2) continue;

        idxs.push_back(j);

        // Fill Nano-level AK8 pT spectrum (before JEC/JER) for monitoring.
        OutputHistWriter::fillHist(hNano, nanoT.FatJet_pt[j]);
    }
    return idxs;
}

/**
 * @brief Select AK4 jets from NanoAOD and record their pT similar to AK8.
 */
std::vector<UInt_t> collectAK4Jets(const InputNanoReader::NanoTree& nanoT, TH1F* hNano) {
    std::vector<UInt_t> idxs;
    idxs.reserve(nanoT.nJet);
    for (UInt_t j = 0; j < nanoT.nJet; ++j) {
        // Basic AK4 selection for this tutorial (can be analysis-specific)
        if (nanoT.Jet_pt[j] < 15 || std::abs(nanoT.Jet_eta[j]) > 5.2) continue;

        idxs.push_back(j);

        // Fill Nano-level AK4 pT spectrum (before JEC/JER).
        OutputHistWriter::fillHist(hNano, nanoT.Jet_pt[j]);
    }
    return idxs;
}

/**
 * @brief Select AK4 jets that do *not* overlap with selected AK8 jets.
 *
 *  - Starts from the same minimal AK4 selection as collectAK4Jets().
 *  - Additionally rejects AK4 jets within ΔR < 0.6 of any selected AK8 jet.
 *    (This avoids double-counting jet energy in analyses where both AK8 and
 *     AK4 jets are used simultaneously.)
 *  - Fills the Nano-level AK4 pT histogram.
 */
std::vector<UInt_t> collectNonOverlappingAK4Jets(const InputNanoReader::NanoTree& nanoT,
                                                 const std::vector<UInt_t>& ak8Idxs,
                                                 TH1F* hNano) {
    std::vector<UInt_t> idxs;
    idxs.reserve(nanoT.nJet);
    for (UInt_t j = 0; j < nanoT.nJet; ++j) {
        if (nanoT.Jet_pt[j] < 15 || std::abs(nanoT.Jet_eta[j]) > 5.2) continue;

        bool overlaps = false;
        // Check overlap with any already-selected AK8 jet.
        for (auto k : ak8Idxs) {
            if (JecApplication::deltaR(nanoT.Jet_eta[j], nanoT.Jet_phi[j],
                                       nanoT.FatJet_eta[k], nanoT.FatJet_phi[k]) < 0.6) {
                overlaps = true;
                break;
            }
        }
        if (overlaps) continue;

        idxs.push_back(j);

        // Fill Nano-level AK4 pT for non-overlapping jets.
        OutputHistWriter::fillHist(hNano, nanoT.Jet_pt[j]);
    }
    return idxs;
}

/**
 * @brief Collect AK4/AK8 jet indices for a given event and fill Nano-level pT hists.
 *
 * This function centralises the jet collection logic used in the tutorial:
 *  - It decides whether to run AK4 and/or AK8 based on runAk4/runAk8.
 *  - It chooses between:
 *      * AK4-only mode (applyOnlyOnAK4 == true),
 *      * or "both" mode (applyOnBoth == true) where AK4 jets overlapping
 *        with AK8 jets are removed.
 *
 * The selected indices are returned via indicesAk4 and indicesAk8, and the
 * corresponding Nano-level pT histograms in H are filled.
 */
void collectJetsForThisEvent(const InputNanoReader::NanoTree& nanoT,
                             bool runAk4, bool runAk8,
                             bool applyOnlyOnAK4, bool applyOnBoth,
                             std::vector<UInt_t>& indicesAk4,
                             std::vector<UInt_t>& indicesAk8,
                             OutputHistWriter::Hists& H) {
    // Ensure we start with empty containers.
    indicesAk4.clear();
    indicesAk8.clear();

    // Optionally collect AK8 jets and fill Nano-level histogram.
    if (runAk8) {
        indicesAk8 = collectAK8Jets(nanoT, H.hJetPt_AK8_Nano);
    }

    // Optionally collect AK4 jets, either:
    //  - including all (AK4-only mode), or
    //  - excluding those overlapping with AK8 (both mode).
    if (runAk4) {
        if (applyOnlyOnAK4) {
            indicesAk4 = collectAK4Jets(nanoT, H.hJetPt_AK4_Nano);
        } else if (applyOnBoth) {
            indicesAk4 = collectNonOverlappingAK4Jets(
                nanoT, indicesAk8, H.hJetPt_AK4_Nano);
        }
    }
}

/**
 * @brief Bundle of all inputs needed to compute Type-1 MET.
 *
 *  - metIn:      raw MET inputs (pT, phi) for the event.
 *  - jetsForMet: list of jets entering the Type-1 correction (CorrT1METJet + AK4).
 *  - jerForMet:  JER-related information for each jet in jetsForMet,
 *                used when applying JER smearing consistently with MET.
 */
struct Type1MetInputsBundle {
    JecApplication::MetInputs metIn;
    std::vector<JecApplication::JetForMet> jetsForMet;
    std::vector<JecApplication::JerInputs> jerForMet;
};

/**
 * @brief Build all inputs required for Type-1 MET correction for a single event.
 *
 * This function encapsulates the logic for constructing MET inputs from NanoAOD:
 *
 *  1. MET input:
 *     - Use the raw MET (pT, phi) as starting point.
 *
 *  2. Jets entering MET:
 *     - CorrT1METJet_ branch from NanoAOD which contains low pT jets 
 *     - Regular Jet_ branch: all reconstructed AK4 jets (before JEC), used for MET
 *       when recomputing corrections in a consistent way with jet corrections.
 *
 *  3. JER inputs:
 *     - For each jet in jetsForMet, build a corresponding JerInputs struct,
 *       including rho, event number, matching to gen jets, etc. This allows
 *       the JER smearing procedure to propagate consistently into MET.
 *
 * The returned bundle can be passed directly to the JecApplication logic that
 * computes corrected jets and Type-1 MET.
 */
Type1MetInputsBundle collectInputsForType1Met(const InputNanoReader::NanoTree& nanoT,
                                              float metRawPt,
                                              float metRawPhi)
{
    Type1MetInputsBundle out{};

    // 1) Store raw MET (pT, phi) as the starting point for Type-1 corrections.
    out.metIn = JecApplication::MetInputs{metRawPt, metRawPhi};

    // 2) Prepare containers for jets entering MET (CorrT1METJet + AK4).
    const int nAk4Jets = std::max(nanoT.nJet, 0);
    const int nCorrT1  = std::max(nanoT.nCorrT1METJet, 0);

    out.jetsForMet.reserve(nAk4Jets + nCorrT1);
    out.jerForMet.reserve(nAk4Jets + nCorrT1);

    // Helper lambda: find the best gen jet for a given (eta, phi) in CorrT1METJet.
    // We restrict to delta < 0.2 to mimic the JER matching cone.
    auto matchGenForCorrT1 = [&](float eta, float phi) -> int {
        int   best   = -1;
        float bestDR = 1e9f;
        for (UInt_t g = 0; g < nanoT.nGenJet; ++g) {
            float dr = JecApplication::deltaR(
                eta, phi,
                nanoT.GenJet_eta[g],
                nanoT.GenJet_phi[g]
            );
            if (dr < 0.2f && dr < bestDR) {
                bestDR = dr;
                best   = static_cast<int>(g);
            }
        }
        return best;  // -1 if no suitable gen jet is found.
    };

    // ---- 2a) CorrT1METJet branch --------------------------------------------
    // These jets are dedicated to MET 
    for (int j = 0; j < nCorrT1; ++j) {
        JecApplication::JetForMet v{};
        v.phi             = nanoT.CorrT1METJet_phi[j];
        v.eta             = nanoT.CorrT1METJet_eta[j];
        v.area            = nanoT.CorrT1METJet_area[j];
        v.rawPt           = nanoT.CorrT1METJet_rawPt[j];
        v.muonSubtrFactor = nanoT.CorrT1METJet_muonSubtrFactor[j];
        // EM fractions are not provided for CorrT1METJet; set to zero explicitly.
        v.chEmEf          = 0.f;
        v.neEmEf          = 0.f;
        out.jetsForMet.push_back(v);

        // Build JER input for this CorrT1 jet.
        JecApplication::JerInputs jin{};
        jin.event = nanoT.event;
        jin.rho   = nanoT.Rho;
        jin.maxDr = 0.2;

        // Try to match to a gen jet (if available) using the helper above.
        const int gi = matchGenForCorrT1(v.eta, v.phi);
        if (gi >= 0) {
            jin.hasGen = true;
            jin.genPt  = nanoT.GenJet_pt[gi];
            jin.genEta = nanoT.GenJet_eta[gi];
            jin.genPhi = nanoT.GenJet_phi[gi];
        }
        out.jerForMet.push_back(jin);
    }

    // ---- 2b) AK4 branch ------------------------------------------------------
    // Add all reconstructed AK4 jets (in raw form) to the MET jet list.
    for (int j = 0; j < nAk4Jets; ++j) {
        JecApplication::JetForMet v{};
        v.phi   = nanoT.Jet_phi[j];
        v.eta   = nanoT.Jet_eta[j];
        v.area  = nanoT.Jet_area[j];
        v.rawPt = (1.f - nanoT.Jet_rawFactor[j]) * nanoT.Jet_pt[j];
        v.muonSubtrFactor = nanoT.Jet_muonSubtrFactor[j];
        v.chEmEf          = nanoT.Jet_chEmEF[j];
        v.neEmEf          = nanoT.Jet_neEmEF[j];
        out.jetsForMet.push_back(v);

        // Build JER inputs using the Jet_genJetIdx association if valid.
        JecApplication::JerInputs jin{};
        jin.event = nanoT.event;
        jin.rho   = nanoT.Rho;
        jin.maxDr = 0.2;

        const int gi = nanoT.Jet_genJetIdx[j];
        if (gi > -1 && static_cast<UInt_t>(gi) < nanoT.nGenJet) {
            jin.hasGen = true;
            jin.genPt  = nanoT.GenJet_pt[gi];
            jin.genEta = nanoT.GenJet_eta[gi];
            jin.genPhi = nanoT.GenJet_phi[gi];
        }
        out.jerForMet.push_back(jin);
    }

    return out;
}

} // namespace CollectJetMet


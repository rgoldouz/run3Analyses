
#include "InputNanoReader.hpp"
#include "CollectJetMet.hpp"
#include "OutputHistWriter.hpp"
#include "PrintHelper.hpp"

#include "../JecConfigReader.h"
#include "../JecApplication.h"
#include "../JvmApplication.h"

using PrintHelper::INDENT_BLOCK;
using PrintHelper::printDebug;

//======================================================================
// JEC/JER/JVM/MET helpers
//======================================================================

namespace ApplicationHelper{

/**
 * @brief Jet Veto Map decision (AK4 path).
 *
 * Returns true if *any* jet in the event lies in a veto region.
 */
bool applyJvmOnAK4(const JvmApplication::VetoChecker& jvmChecker,
                   const InputNanoReader::NanoTree& nanoT) {
    for (int i = 0; i != nanoT.nJet; ++i) {
        if (jvmChecker.checkJetInVetoRegion(nanoT.Jet_eta[i], nanoT.Jet_phi[i],
                                            nanoT.Jet_pt[i], nanoT.Jet_jetId[i],
                                            nanoT.Jet_chEmEF[i], nanoT.Jet_neEmEF[i])) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Apply nominal JEC on AK8 jets.
 */
void applyJecOnAK8(InputNanoReader::NanoTree& nanoT,
                   const std::vector<UInt_t>& indicesAk8,
                   JecApplication::Applier& apAK8,
                   bool print) {
    if (indicesAk8.empty()) return;

    if (print) {
        printDebug(true, INDENT_BLOCK, "AK8 (JES nominal) on ",
                   std::to_string(indicesAk8.size()), " jets");
    }

    for (auto idx : indicesAk8) {
        JecApplication::JesInputs j{
            nanoT.FatJet_pt[idx],
            nanoT.FatJet_eta[idx],
            nanoT.FatJet_phi[idx],
            nanoT.FatJet_area[idx],
            nanoT.Rho,
            nanoT.FatJet_rawFactor[idx]
        };
        const double s = apAK8.jesFactorNominal(j);
        nanoT.FatJet_pt[idx] *= s;
    }
}

/**
 * @brief Apply nominal JEC on AK4 jets.
 */
void applyJecOnAK4(InputNanoReader::NanoTree& nanoT,
                   const std::vector<UInt_t>& indicesAk4,
                   JecApplication::Applier& apAK4,
                   bool print) {
    if (indicesAk4.empty()) return;

    if (print) {
        printDebug(true, INDENT_BLOCK, "AK4 (JES nominal) on ",
                   std::to_string(indicesAk4.size()), " jets");
    }

    for (auto idx : indicesAk4) {
        JecApplication::JesInputs j{
            nanoT.Jet_pt[idx],
            nanoT.Jet_eta[idx],
            nanoT.Jet_phi[idx],
            nanoT.Jet_area[idx],
            nanoT.Rho,
            nanoT.Jet_rawFactor[idx]
        };
        const double s = apAK4.jesFactorNominal(j);
        nanoT.Jet_pt[idx] *= s;
    }
}

/**
 * @brief Apply JES component systematic on AK8 jets (MC only).
 */
void applyJesSystOnAK8(InputNanoReader::NanoTree& nanoT,
                       const std::vector<UInt_t>& indicesAk8,
                       const std::optional<correction::Correction::Ref>& jesSystRefAk8,
                       const std::string& jesSystVar,
                       bool print) {
    if (!jesSystRefAk8.has_value()) return;
    if (jesSystVar.empty()) return;
    if (indicesAk8.empty()) return;

    if (print) {
        printDebug(true, INDENT_BLOCK, "AK8 (JES ", jesSystVar, ")");
    }

    for (auto idx : indicesAk8) {
        const double f = JecApplication::Applier::jesComponentSyst(
            *jesSystRefAk8, jesSystVar,
            nanoT.FatJet_eta[idx],
            nanoT.FatJet_pt[idx],
            print);
        nanoT.FatJet_pt[idx] *= f;
    }
}

/**
 * @brief Apply JES component systematic on AK4 jets (MC only).
 */
void applyJesSystOnAK4(InputNanoReader::NanoTree& nanoT,
                       const std::vector<UInt_t>& indicesAk4,
                       const std::optional<correction::Correction::Ref>& jesSystRefAk4,
                       const std::string& jesSystVar,
                       bool print) {
    if (!jesSystRefAk4.has_value()) return;
    if (jesSystVar.empty()) return;
    if (indicesAk4.empty()) return;

    if (print) {
        printDebug(true, INDENT_BLOCK, "AK4 (JES ", jesSystVar, ")");
    }

    for (auto idx : indicesAk4) {
        const double f = JecApplication::Applier::jesComponentSyst(
            *jesSystRefAk4, jesSystVar,
            nanoT.Jet_eta[idx],
            nanoT.Jet_pt[idx],
            print);
        nanoT.Jet_pt[idx] *= f;
    }
}

/**
 * @brief Apply JER smearing on AK8 jets (MC only, after JES).
 */
void applyJerOnAK8(InputNanoReader::NanoTree& nanoT,
                   const std::vector<UInt_t>& indicesAk8,
                   JecApplication::Applier& apAK8,
                   const std::string& jerVar,
                   const std::optional<JecConfigReader::JerBin>& jerRegion,
                   const std::optional<correction::Correction::Ref>& jesSystRefAk8,
                   const std::string& jesSystVar,
                   bool print) {
    if (indicesAk8.empty()) return;

    JecApplication::SystematicOptions opts{};
    opts.jerVar     = jerVar;      // "nom"/"up"/"down"
    opts.jerRegion  = jerRegion;
    opts.jesSystRef = jesSystRefAk8;
    opts.jesSystVar = jesSystVar;

    if (print) {
        printDebug(true, INDENT_BLOCK, "AK8 (JER ",
                   (jerVar == "nom" ? "nom" :
                    (jerVar == "up" ? "Up" : "Down")), ")");
    }

    for (auto idx : indicesAk8) {
        JecApplication::JesInputs jAfter{
            nanoT.FatJet_pt[idx],
            nanoT.FatJet_eta[idx],
            nanoT.FatJet_phi[idx],
            nanoT.FatJet_area[idx],
            nanoT.Rho,
            0.0
        };

        JecApplication::JerInputs jin{};
        jin.event = nanoT.event;
        jin.rho   = nanoT.Rho;
        jin.maxDr = 0.6;

        const int genIdx = nanoT.FatJet_genJetAK8Idx[idx];
        if (genIdx > -1 && static_cast<UInt_t>(genIdx) < nanoT.nGenJetAK8) {
            jin.hasGen = true;
            jin.genPt  = nanoT.GenJetAK8_pt[genIdx];
            jin.genEta = nanoT.GenJetAK8_eta[genIdx];
            jin.genPhi = nanoT.GenJetAK8_phi[genIdx];
        }

        const double sJer = apAK8.jerFactor(jAfter, jin, opts);
        nanoT.FatJet_pt[idx] *= sJer;
    }
}

/**
 * @brief Apply JER smearing on AK4 jets (MC only, after JES).
 */
void applyJerOnAK4(InputNanoReader::NanoTree& nanoT,
                   const std::vector<UInt_t>& indicesAk4,
                   JecApplication::Applier& apAK4,
                   const std::string& jerVar,
                   const std::optional<JecConfigReader::JerBin>& jerRegion,
                   const std::optional<correction::Correction::Ref>& jesSystRefAk4,
                   const std::string& jesSystVar,
                   bool print) {
    if (indicesAk4.empty()) return;

    JecApplication::SystematicOptions opts{};
    opts.jerVar     = jerVar;      // "nom"/"up"/"down"
    opts.jerRegion  = jerRegion;
    opts.jesSystRef = jesSystRefAk4;
    opts.jesSystVar = jesSystVar;

    if (print) {
        printDebug(true, INDENT_BLOCK, "AK4 (JER ",
                   (jerVar == "nom" ? "nom" :
                    (jerVar == "up" ? "Up" : "Down")), ")");
    }

    for (auto idx : indicesAk4) {
        JecApplication::JesInputs jAfter{
            nanoT.Jet_pt[idx],
            nanoT.Jet_eta[idx],
            nanoT.Jet_phi[idx],
            nanoT.Jet_area[idx],
            nanoT.Rho,
            0.0
        };

        JecApplication::JerInputs jin{};
        jin.event = nanoT.event;
        jin.rho   = nanoT.Rho;
        jin.maxDr = 0.2;

        const int genIdx = nanoT.Jet_genJetIdx[idx];
        if (genIdx > -1 && static_cast<UInt_t>(genIdx) < nanoT.nGenJet) {
            jin.hasGen = true;
            jin.genPt  = nanoT.GenJet_pt[genIdx];
            jin.genEta = nanoT.GenJet_eta[genIdx];
            jin.genPhi = nanoT.GenJet_phi[genIdx];
        }

        const double sJer = apAK4.jerFactor(jAfter, jin, opts);
        nanoT.Jet_pt[idx] *= sJer;
    }
}

/**
 * @brief Recompute Type-1 MET (AK4) using corrected jets.
 *
 * This function encapsulates:
 *  - collecting jets for MET,
 *  - building JER inputs,
 *  - calling the JEC application to get corrected MET,
 *  - and filling the MET histogram.
 */
void applyJecOnMet(const InputNanoReader::NanoTree& nanoT,
                   JecApplication::Applier& apAK4,
                   double metRawPt,
                   double metRawPhi,
                   const std::optional<correction::Correction::Ref>& jesSystRefAk4,
                   const std::string& jesSystVar,
                   const std::string& jerVar,
                   const std::optional<JecConfigReader::JerBin>& jerRegion,
                   OutputHistWriter::Hists& H) {
    auto metInputsForType1 =
        CollectJetMet::collectInputsForType1Met(nanoT, metRawPt, metRawPhi);

    JecApplication::SystematicOptions systForMet{};
    systForMet.jerVar     = jerVar;
    systForMet.jerRegion  = jerRegion;
    systForMet.jesSystRef = jesSystRefAk4;  // AK4 only
    systForMet.jesSystVar = jesSystVar;

    TLorentzVector p4Corr = apAK4.correctedMet(
        metInputsForType1.metIn,
        metInputsForType1.jetsForMet,
        metInputsForType1.jerForMet,
        nanoT.Rho,
        systForMet);

    H.hMET->Fill(p4Corr.Pt());
}
}//namespace

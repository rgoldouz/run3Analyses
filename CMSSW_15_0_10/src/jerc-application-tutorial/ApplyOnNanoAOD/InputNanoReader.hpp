
#pragma once

#include <TChain.h>

namespace InputNanoReader {
/**
 * Subset of NanoAOD branches accessed in this
 * macro.  Arrays are sized to the maximum expected number of objects so that
 * the event can be read directly into C++ types.
 */
struct NanoTree {
    UInt_t    run{};
    UInt_t    luminosityBlock{};
    ULong64_t event{};
    Float_t   Rho{};
    Float_t   MET_pt{};
    Float_t   MET_phi{};
    Float_t   RawMET_pt{};
    Float_t   RawMET_phi{};
    Float_t   RawPuppiMET_phi{};
    Float_t   RawPuppiMET_pt{};
    Int_t     nJet{};
    Float_t   Jet_pt[200]{};
    Float_t   Jet_eta[200]{};
    Float_t   Jet_phi[200]{};
    Float_t   Jet_mass[200]{};
    Float_t   Jet_rawFactor[200]{};
    Float_t   Jet_muonSubtrFactor[200]{};
    Float_t   Jet_area[200]{};
    UChar_t   Jet_jetId[200]{};
    Short_t   Jet_genJetIdx[200]{};
    Float_t   Jet_neEmEF[200]{};
    Float_t   Jet_chEmEF[200]{};

    Float_t   CorrT1METJet_area[200]{};
    Float_t   CorrT1METJet_eta[200]{};
    Float_t   CorrT1METJet_muonSubtrFactor[200]{};
    Float_t   CorrT1METJet_phi[200]{};
    Float_t   CorrT1METJet_rawPt[200]{};
    Int_t     nCorrT1METJet{};

    Int_t     nFatJet{};
    Float_t   FatJet_pt[200]{};
    Float_t   FatJet_eta[200]{};
    Float_t   FatJet_phi[200]{};
    Float_t   FatJet_mass[200]{};
    Float_t   FatJet_rawFactor[200]{};
    Float_t   FatJet_area[200]{};
    UChar_t   FatJet_jetId[200]{};
    Short_t   FatJet_genJetAK8Idx[200]{};
    Int_t     nGenJet{};
    Float_t   GenJet_pt[200]{};
    Float_t   GenJet_eta[200]{};
    Float_t   GenJet_phi[200]{};
    Int_t     nGenJetAK8{};
    Float_t   GenJetAK8_pt[200]{};
    Float_t   GenJetAK8_eta[200]{};
    Float_t   GenJetAK8_phi[200]{};
};

/**
 * Attach the branches of the given TChain to the fields of a NanoTree
 * instance.  Only the branches needed for the corrections are connected.  For
 * data samples the generator level branches are omitted.
 *
 * @param chain  Input chain containing the NanoAOD tree.
 * @param nanoT  Structure that will receive the branch addresses.
 * @param isData Set to true for data samples to skip MC-only branches.
 */
void setupNanoBranches(TChain* chain, NanoTree& nanoT, bool isData) {
    chain->SetBranchStatus("*", true);
    chain->SetBranchAddress("run", &nanoT.run);
    chain->SetBranchAddress("luminosityBlock", &nanoT.luminosityBlock);
    chain->SetBranchAddress("event", &nanoT.event);
    chain->SetBranchAddress("Rho_fixedGridRhoFastjetAll", &nanoT.Rho);
    chain->SetBranchAddress("MET_pt", &nanoT.MET_pt);
    chain->SetBranchAddress("MET_phi", &nanoT.MET_phi);
    chain->SetBranchAddress("RawMET_pt", &nanoT.RawMET_pt);
    chain->SetBranchAddress("RawMET_phi", &nanoT.RawMET_phi);
    chain->SetBranchAddress("RawPuppiMET_pt", &nanoT.RawPuppiMET_pt);
    chain->SetBranchAddress("RawPuppiMET_phi", &nanoT.RawPuppiMET_phi);
    chain->SetBranchAddress("nJet", &nanoT.nJet);
    chain->SetBranchAddress("Jet_pt", &nanoT.Jet_pt);
    chain->SetBranchAddress("Jet_eta", &nanoT.Jet_eta);
    chain->SetBranchAddress("Jet_phi", &nanoT.Jet_phi);
    chain->SetBranchAddress("Jet_mass", &nanoT.Jet_mass);
    chain->SetBranchAddress("Jet_rawFactor", &nanoT.Jet_rawFactor);
	chain->SetBranchAddress("Jet_muonSubtrFactor"  , &nanoT.Jet_muonSubtrFactor);
    chain->SetBranchAddress("Jet_area", &nanoT.Jet_area);
    chain->SetBranchAddress("Jet_jetId", &nanoT.Jet_jetId);
	chain->SetBranchAddress("Jet_chEmEF"  , &nanoT.Jet_chEmEF);
	chain->SetBranchAddress("Jet_neEmEF"  , &nanoT.Jet_neEmEF);

    chain->SetBranchAddress("nCorrT1METJet", &nanoT.nCorrT1METJet);
    chain->SetBranchAddress("CorrT1METJet_area", &nanoT.CorrT1METJet_area);
    chain->SetBranchAddress("CorrT1METJet_eta", &nanoT.CorrT1METJet_eta);
    chain->SetBranchAddress("CorrT1METJet_phi", &nanoT.CorrT1METJet_phi);
	chain->SetBranchAddress("CorrT1METJet_muonSubtrFactor"  , &nanoT.CorrT1METJet_muonSubtrFactor);
    chain->SetBranchAddress("CorrT1METJet_rawPt", &nanoT.CorrT1METJet_rawPt);

    chain->SetBranchAddress("nFatJet", &nanoT.nFatJet);
    chain->SetBranchAddress("FatJet_pt", &nanoT.FatJet_pt);
    chain->SetBranchAddress("FatJet_eta", &nanoT.FatJet_eta);
    chain->SetBranchAddress("FatJet_phi", &nanoT.FatJet_phi);
    chain->SetBranchAddress("FatJet_mass", &nanoT.FatJet_mass);
    chain->SetBranchAddress("FatJet_rawFactor", &nanoT.FatJet_rawFactor);
    chain->SetBranchAddress("FatJet_area", &nanoT.FatJet_area);
    chain->SetBranchAddress("FatJet_jetId", &nanoT.FatJet_jetId);
    if(!isData){// Only for MC samples; these branches are required for JER smearing.
        chain->SetBranchAddress("Jet_genJetIdx", &nanoT.Jet_genJetIdx);
        chain->SetBranchAddress("FatJet_genJetAK8Idx", &nanoT.FatJet_genJetAK8Idx);
        chain->SetBranchAddress("nGenJet", &nanoT.nGenJet);
        chain->SetBranchAddress("GenJet_pt", &nanoT.GenJet_pt);
        chain->SetBranchAddress("GenJet_eta", &nanoT.GenJet_eta);
        chain->SetBranchAddress("GenJet_phi", &nanoT.GenJet_phi);
        chain->SetBranchAddress("nGenJetAK8", &nanoT.nGenJetAK8);
        chain->SetBranchAddress("GenJetAK8_pt", &nanoT.GenJetAK8_pt);
        chain->SetBranchAddress("GenJetAK8_eta", &nanoT.GenJetAK8_eta);
        chain->SetBranchAddress("GenJetAK8_phi", &nanoT.GenJetAK8_phi);
    }
}

}//namespace

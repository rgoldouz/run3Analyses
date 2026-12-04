#!/usr/bin/env python3
"""
Very light JERC application tutorial (Python version).
Run as:
    python3 applyJecAndJvmLite.py
"""

from __future__ import annotations

import awkward as ak

import JecConfigReader
import JecApplication
import JvmConfigReader
import JvmApplication


def applyJecAndJvmLite():
    # ---------------------------------------------------------
    # Choose year and build config / refs / JVM
    # ---------------------------------------------------------
    isData = False        # MC to see JER
    year = "2024"
    era = None           # not needed for MC

    # JEC config / references for AK4
    cfgAK4 = JecConfigReader.CorrCache.get_cfg("AK4")
    refsAK4 = JecConfigReader.CorrCache.get_refs("AK4", year, isData, era)

    # JVM for this year
    jvm_ref, jvm_key = JvmConfigReader.CorrCache.get_jvm(year)

    # ---------------------------------------------------------
    print("---- Dummy event inputs: ")
    # ---------------------------------------------------------
    eventNumber = 42
    rho = 20.0  # GeV

    # NanoAOD-like AK4 jet inputs 
    jet_pt_nano = 50.0   
    jet_eta = 0.30
    jet_phi = 1.00
    jet_mass = 10.0      
    jet_area = 0.80
    jet_rawFactor = 0.02 

    # Raw jet pT used in JES (undo rawFactor)
    jet_pt_raw = jet_pt_nano * (1.0 - jet_rawFactor)

    jetId = 6           # tight
    chEmEF = 0.05
    neEmEF = 0.10

    # Dummy gen jet (for JER + MET JER inputs)
    hasGen = True
    gen_pt = 52.0
    gen_eta = 0.32
    gen_phi = 1.05

    # Raw MET
    met_pt_raw = 80.0
    met_phi_raw = -2.0

    print(f"isData      = {isData}")
    print(f"event       = {eventNumber}")
    print(f"rho         = {rho} GeV\n")

    print("AK4 jet (NanoAOD-like):")
    print(f"  pt        = {jet_pt_nano} GeV")
    print(f"  eta, phi  = {jet_eta}, {jet_phi}")
    print(f"  mass      = {jet_mass} GeV")
    print(f"  area      = {jet_area}")
    print(f"  rawFactor = {jet_rawFactor}\n")

    print("Raw MET:")
    print(f"  pt, phi   = {met_pt_raw}, {met_phi_raw}\n")

    # Represent everything as one-event awkward arrays
    pt_raw_arr = ak.Array([[jet_pt_raw]])      # per-event, per-jet
    eta_arr    = ak.Array([[jet_eta]])
    phi_arr    = ak.Array([[jet_phi]])
    area_arr   = ak.Array([[jet_area]])

    # scalars per event
    rho_arr  = ak.Array([rho])
    run_arr  = ak.Array([1])                  # dummy run
    evt_arr  = ak.Array([eventNumber])

    # ---------------------------------------------------------
    print("---- JES nominal: ")
    # ---------------------------------------------------------
    pt_corr_nom_arr, pt_after_l1_arr = JecApplication.jes_nominal(
        pt_raw=pt_raw_arr,
        eta=eta_arr,
        phi=phi_arr,
        area=area_arr,
        rho=rho_arr,
        year=year,
        isData=isData,
        runs=run_arr,
        refs=refsAK4,
    )
    # All arrays are shape (events, jets); we only have (1,1)
    pt_corr_nom = float(pt_corr_nom_arr[0, 0])
    print(f"Raw pt (undo rawFactor)       = {jet_pt_raw}")
    print(f"Jet pt after JES nominal      = {pt_corr_nom}\n")

    # ---------------------------------------------------------
    print("---- One JES systematic (CMS_scale_j_Total, Up): ")
    # ---------------------------------------------------------
    sAK4 = JecConfigReader.get_syst_tag_names(cfgAK4, year)
    total_pairs = sAK4.get("JesUncertaintySetTotal", [])
    # pairs: list of (fullTag, baseName)
    fullTag = None
    baseName = None
    for tag, base in total_pairs:
        if base == "CMS_scale_j_Total":
            fullTag, baseName = tag, base
            break
    print(f"   Using JesUncertaintySetTotal component: {baseName}")
    print(f"   tag = {fullTag}")
    pt_after_jes_arr = ak.Array([[pt_corr_nom]])
    pt_total_up_arr = JecApplication.jes_syst_shift(
        pt_after_jes_arr,
        eta_arr,
        refsAK4.cs,     # underlying correction::CorrectionSet
        fullTag,        # node name in CS
        "Up",           # direction
        None,           # print_evt
    )
    pt_after_jes_syst = float(pt_total_up_arr[0, 0])


    # ---------------------------------------------------------
    print("---- JER nominal (MC only): ")
    # ---------------------------------------------------------
    if hasGen:
        genIdx_arr  = ak.Array([[0]])             # gen index for our only jet
        gen_pt_arr  = ak.Array([[gen_pt]])
        gen_eta_arr = ak.Array([[gen_eta]])
        gen_phi_arr = ak.Array([[gen_phi]])
    else:
        genIdx_arr  = ak.Array([[-1]])
        gen_pt_arr  = ak.Array([[]])
        gen_eta_arr = ak.Array([[]])
        gen_phi_arr = ak.Array([[]])

    pt_in_arr = ak.Array([[pt_after_jes_syst]])
    pt_corr_jer_arr = JecApplication.jer_smear(
        pt_in=pt_in_arr,
        eta=eta_arr,
        phi=phi_arr,
        rho=rho_arr,
        year=year,
        refs=refsAK4,
        var="nom",              # "nom" / "up" / "down"
        events=evt_arr,
        genIdx=genIdx_arr,
        gen_pt=gen_pt_arr,
        gen_eta=gen_eta_arr,
        gen_phi=gen_phi_arr,
        mindr=0.2,
        region=None,
        print_evt=None,
    )
    pt_corr_jer = float(pt_corr_jer_arr[0, 0])
    print(f"   Jet pt after JES+TotalUp+JER= {pt_corr_jer} GeV\n")


    # ---------------------------------------------------------
    print("---- Jet Veto Map (JVM): ")
    # ---------------------------------------------------------
    ak4_eta = ak.Array([[jet_eta]])
    ak4_phi = ak.Array([[jet_phi]])
    ak4_pt  = ak.Array([[jet_pt_nano]])
    ak4_id  = ak.Array([[jetId]])
    ak4_chEm = ak.Array([[chEmEF]])
    ak4_neEm = ak.Array([[neEmEF]])

    jvm_flag = JvmApplication.apply_jvm_flag(
        ak4_eta=ak4_eta,
        ak4_phi=ak4_phi,
        ak4_pt=ak4_pt,
        ak4_id=ak4_id,
        ak4_chEm=ak4_chEm,
        ak4_neEm=ak4_neEm,
        jvm_ref=jvm_ref,
        jvm_key=jvm_key,
    )
    veto = bool(ak.any(jvm_flag))
    print(
        "   JVM decision: IN VETO REGION -> veto event"
        if veto
        else "   JVM decision: NOT in veto region -> keep event"
    )
    print()


    # ---------------------------------------------------------
    print("---- Type-1 corrected MET: ")
    # ---------------------------------------------------------
    # Scalars per event
    MET_pt_arr  = ak.Array([met_pt_raw])
    MET_phi_arr = ak.Array([met_phi_raw])

    # For 2024 uses PUPPI, so we stub both MET and PuppiMET/RawPuppiMET.
    arrs = {
        # event-level
        "event": ak.Array([eventNumber]),
        "Rho_fixedGridRhoFastjetAll": ak.Array([rho]),

        # MET branches
        "MET_pt": MET_pt_arr,
        "MET_phi": MET_phi_arr,
        "RawMET_pt": MET_pt_arr,
        "RawMET_phi": MET_phi_arr,
        "PuppiMET_pt": MET_pt_arr,
        "PuppiMET_phi": MET_phi_arr,
        "RawPuppiMET_pt": MET_pt_arr,
        "RawPuppiMET_phi": MET_phi_arr,

        # AK4 jets (one per event)
        "Jet_pt": ak.Array([[jet_pt_nano]]),
        "Jet_eta": ak.Array([[jet_eta]]),
        "Jet_phi": ak.Array([[jet_phi]]),
        "Jet_area": ak.Array([[jet_area]]),
        "Jet_rawFactor": ak.Array([[jet_rawFactor]]),
        "Jet_muonSubtrFactor": ak.Array([[0.0]]),
        "Jet_chEmEF": ak.Array([[chEmEF]]),
        "Jet_neEmEF": ak.Array([[neEmEF]]),
        "Jet_jetId": ak.Array([[jetId]]),
        "Jet_genJetIdx": ak.Array([[0 if hasGen else -1]]),

        # CorrT1METJet jets (none in this toy example)
        "CorrT1METJet_pt": ak.Array([[]]),
        "CorrT1METJet_eta": ak.Array([[]]),
        "CorrT1METJet_phi": ak.Array([[]]),
        "CorrT1METJet_area": ak.Array([[]]),
        "CorrT1METJet_rawPt": ak.Array([[]]),
        "CorrT1METJet_muonSubtrFactor": ak.Array([[]]),

        # Gen jets (one per event)
        "GenJet_pt": ak.Array([[gen_pt]] if hasGen else [[]]),
        "GenJet_eta": ak.Array([[gen_eta]] if hasGen else [[]]),
        "GenJet_phi": ak.Array([[gen_phi]] if hasGen else [[]]),
    }

    met_pt_corr_arr = JecApplication.get_corrected_met(
        arrs=arrs,
        year=year,
        isData=isData,
        refsAK4=refsAK4,
        syst_kind="Nominal",   # JES+JER nominal chain
        jes_ak4_tag=None,
        jes_var=None,
        jer_bin=None,
        jer_var="nom",
        print_evt=None,
    )
    # get_corrected_met returns per-event corrected MET pT
    met_pt_corr = float(met_pt_corr_arr[0])

if __name__ == "__main__":
    applyJecAndJvmLite()


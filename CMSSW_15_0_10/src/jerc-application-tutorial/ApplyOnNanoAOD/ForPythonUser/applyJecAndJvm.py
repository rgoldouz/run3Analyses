#!/usr/bin/env python3
"""
applyJecAndJvm.py
-----------------
Columnar (Python) port of applyJecAndJvm.C using:

  * uproot + awkward for NanoAOD I/O,
  * correctionlib for JEC/JER/JVM,
  * PyROOT only for writing output histograms in the same directory layout.

High-level structure
~~~~~~~~~~~~~~~~~~~
  * Global mode switches (AK4 / AK8 / both, MET, debug).
  * process_events(...)      - single pass over a given systematic configuration.
  * process_with_nominal_and_syst(...)
                             - builds the full task list (Nominal + JES + JER)
                               and calls process_events for each.
  * main()                   - mirrors the C++ macro: selects years/eras and
                               orchestrates data vs MC runs.

Modes (mutually exclusive for the *jet paths*)
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
  - applyOnlyOnAK4 : run AK4 "jet path" only (AK8 jet path disabled).
  - applyOnlyOnAK8 : run AK8 "jet path" only (AK4 jet path disabled).
  - applyOnBoth    : run both; AK4 jet path uses non-overlapping AK4
                     (deltaR < 0.6 vs selected AK8).

IMPORTANT:
  * MET Type-1 and JVM always use **all** AK4 jets, independent of mode.
  * For the AK4 jet path the code is fully split by mode; there is no
    "if (MODE_AK4 or MODE_BOTH)" branch.
"""

from typing import Optional
from dataclasses import dataclass

import ROOT
from tqdm.auto import tqdm  

import numpy as np
import awkward as ak

import InputNanoReader
import JecConfigReader
import JecApplication
import PrintHelper
import ApplicationHelper
import CollectJetMet
import BuildJecSystPass
import OutputHistWriter
import ColumnarHelper
import JvmConfigReader
import JvmApplication


# ============================================================
# Global switches (kept as simple module-level flags)
# ============================================================
applyOnlyOnAK4  = False
applyOnlyOnAK8  = False
applyOnBoth     = True
applyOnMET      = True
isDebug         = True

def _normalize_modes() -> None:
    """
    Ensure that *exactly one* of the three mode flags is True.
    """
    global applyOnlyOnAK4, applyOnlyOnAK8, applyOnBoth
    true_count = int(applyOnlyOnAK4) + int(applyOnlyOnAK8) + int(applyOnBoth)
    if true_count != 1:
        applyOnlyOnAK4 = False
        applyOnlyOnAK8 = False
        applyOnBoth    = True
_normalize_modes()

def is_mc(isData: bool) -> bool:
    """Convenience helper: `isData == False` → MC."""
    return not isData

# ============================================================
# Event processing (columnar)
# ============================================================
def process_events(
    fout: ROOT.TFile,
    year: str,
    isData: bool,
    era: Optional[str],
    syst_kind: str,                 # "Nominal", "JES", "JER"
    jes_ak4_tag: Optional[str],
    jes_ak8_tag: Optional[str],
    jes_var: Optional[str],         # "Up" / "Down"
    jer_bin: Optional[JecConfigReader.JerBin],
    jer_var: Optional[str],         # "up" / "down" / "nom"
    refsAK4: JecConfigReader.CorrectionRefs,
    refsAK8: JecConfigReader.CorrectionRefs,
    jvm_ref,
    jvm_key: Optional[str],
    arrs,
    # Optional overrides from tasks **kwargs
    syst_set: Optional[str] = None,
    syst_name: Optional[str] = None,
) -> None:
    """
    Single-pass driver for a given systematic configuration.
    """

    # ---------------------------
    # Mode configuration
    # ---------------------------
    modes = ApplicationHelper.ModeConfig(
        ak4_only=applyOnlyOnAK4,
        ak8_only=applyOnlyOnAK8,
        both=applyOnBoth,
    )

    # ---------------------------
    # Debug header
    # ---------------------------
    PrintHelper.printDebug(
        f"[Debug] Processing syst_kind={syst_kind}, year={year}, isData={isData}, "
        f"era={era}, syst_set={syst_set}, syst_name={syst_name}"
    )
    PrintHelper.printDebug(
        f"[Debug] Mode flags: AK4-only={modes.ak4_only}, AK8-only={modes.ak8_only}, Both={modes.both}"
    )

    # ------------------------------------------------------------------
    # Decide histogram group (directory) and leaf (variation name)
    # -> Use a single naming helper to keep layout consistent.
    # ------------------------------------------------------------------
    syst_set_name, syst_name_final = OutputHistWriter.resolve_syst_names(
        syst_kind=syst_kind,
        syst_set=syst_set,
        syst_name=syst_name,
        jes_ak4_tag=jes_ak4_tag,
        jes_ak8_tag=jes_ak8_tag,
        jes_var=jes_var,
        jer_bin=jer_bin,
        jer_var=jer_var,
    )

    # ---------------------------
    # Basic event-level columns
    # ---------------------------
    evt_cols = InputNanoReader.EventColumns.from_arrs(arrs)

    # ---------------------------
    # Book histograms for this (year, config, syst)
    # ---------------------------
    H, hist_dir = OutputHistWriter.make_hists(
        fout=fout,
        year=year,
        isData=isData,
        era=era,
        syst_set=syst_set_name,
        syst_name=syst_name_final,
        also_nano=(syst_kind == "Nominal"),
    )
    PrintHelper.printDebug(
        f"[Debug] OutputHistWriter.make_hists -> set='{syst_set_name}', name='{syst_name_final}'"
    )

    # ---------------------------
    # Jet-level columns
    # ---------------------------
    ak8_cols = InputNanoReader.AK8Columns.from_arrs(arrs)  # only used if AK8 enabled
    ak4_cols = InputNanoReader.AK4Columns.from_arrs(arrs)  # always needed (MET/JVM use all AK4)

    # ---------------------------
    # Preselection masks (centralised in CollectJetMet)
    # ---------------------------
    jet_sel = CollectJetMet.build_jet_selections(
        arrs=arrs,
        mode_ak4=modes.ak4_only,
        mode_ak8=modes.ak8_only,
        mode_both=modes.both,
    )

    ak8_sel            = jet_sel.ak8_sel
    basic_ak4          = jet_sel.basic_ak4
    ak4_nonoverlap     = jet_sel.ak4_nonoverlap
    ak4_mask_for_debug = jet_sel.ak4_mask_for_debug

    # Fill AK8 Nano pT histogram using the same selection (Nominal comparison)
    if modes.ak8_enabled and H.get("hJetPt_AK8_Nano") is not None:
        OutputHistWriter.fill_h1_from_array(H["hJetPt_AK8_Nano"], ak8_cols.pt[ak8_sel])

    # ---------------------------
    # Debug event index (based on jet-path masks from CollectJetMet)
    # ---------------------------
    print_evt = None
    if isDebug:
        print_evt = ColumnarHelper.find_debug_event_index(
            ak4_mask_for_debug, ak8_sel, modes.ak4_only, modes.ak8_only, modes.both
        )

    print_ak4_debug = (print_evt is not None) and modes.ak4_enabled
    print_ak8_debug = (print_evt is not None) and modes.ak8_enabled

    # ============================================================
    # AK8 jet path (Nominal / JES / JER)
    # ============================================================
    def _run_ak8_path():
        if not modes.ak8_enabled:
            return None

        # --- Debug print for AK8 ---
        if print_ak8_debug:
            PrintHelper.debug_values(
                "[AK8] NanoAOD pt:", ak8_cols.pt,
                indent=4, event_index=print_evt, mask=ak8_sel
            )
            PrintHelper.debug_values(
                "[AK8] Raw (undo rawFactor) pt:", ak8_cols.pt_raw,
                indent=6, event_index=print_evt, mask=ak8_sel
            )

        # --- Gen info for AK8 (MC only) ---
        if is_mc(isData):
            fat_gen_idx = arrs["FatJet_genJetAK8Idx"]
            gen8_pt  = arrs["GenJetAK8_pt"]
            gen8_eta = arrs["GenJetAK8_eta"]
            gen8_phi = arrs["GenJetAK8_phi"]
            jer_var_eff_ak8 = jer_var if syst_kind == "JER" else "nom"
        else:
            fat_gen_idx = None
            gen8_pt = gen8_eta = gen8_phi = None
            jer_var_eff_ak8 = "nom"

        # --- Single call for full AK8 correction chain ---
        ak8_pt_corr, _ = ApplicationHelper.correct_ak8_subset(
            pt_raw_sub=ak8_cols.pt_raw[ak8_sel],
            eta_sub=ak8_cols.eta[ak8_sel],
            phi_sub=ak8_cols.phi[ak8_sel],
            area_sub=ak8_cols.area[ak8_sel],
            rho=evt_cols.rho,
            year=year,
            isData=isData,
            run=evt_cols.run,
            refsAK8=refsAK8,
            syst_kind=syst_kind,
            jes_ak8_tag=jes_ak8_tag,
            jes_var=jes_var,
            evt=evt_cols.evt,
            jer_bin=jer_bin,
            jer_var_eff=jer_var_eff_ak8,
            jet_gen_idx_sub=(fat_gen_idx[ak8_sel] if is_mc(isData) else None),
            gen_pt=gen8_pt,
            gen_eta=gen8_eta,
            gen_phi=gen8_phi,
            print_evt=print_evt,
        )

        # --- Histogram fill: AK8 jet path ---
        if H.get("hJetPt_AK8") is not None:
            OutputHistWriter.fill_h1_from_array(H["hJetPt_AK8"], ak8_pt_corr)

        return ak8_pt_corr

    # Run AK8 jet path (if enabled)
    ak8_pt_corr = _run_ak8_path()

    # ============================================================
    # AK4 jet path - fully split by MODE (no "MODE_AK4 or MODE_BOTH")
    # ============================================================
    if is_mc(isData):
        jet_gen_idx = arrs["Jet_genJetIdx"]
        gen_pt  = arrs["GenJet_pt"]
        gen_eta = arrs["GenJet_eta"]
        gen_phi = arrs["GenJet_phi"]
        jer_var_eff = jer_var if syst_kind == "JER" else "nom"
    else:
        jet_gen_idx = None
        gen_pt = gen_eta = gen_phi = None
        jer_var_eff = "nom"

    def _run_ak4_path(ak4_sel, label: str) -> None:
        """
        Run the AK4 jet path for a given selection:
          * MODE_AK4   : all selected AK4
          * MODE_BOTH  : non-overlap AK4 (w.r.t. selected AK8)
        """
        # --- Debug inputs ---
        if print_ak4_debug:
            PrintHelper.debug_values(
                f"[AK4] NanoAOD pt{label}:", ak4_cols.pt,
                indent=4, event_index=print_evt, mask=ak4_sel
            )
            PrintHelper.debug_values(
                f"[AK4] Raw pt{label}:", ak4_cols.pt_raw,
                indent=6, event_index=print_evt, mask=ak4_sel
            )

        # --- Single call for full AK4 correction chain ---
        ak4_pt_corr_sub, _ = ApplicationHelper.correct_ak4_subset(
            pt_raw_sub=ak4_cols.pt_raw[ak4_sel],
            eta_sub=ak4_cols.eta[ak4_sel],
            phi_sub=ak4_cols.phi[ak4_sel],
            area_sub=ak4_cols.area[ak4_sel],
            rho=evt_cols.rho,
            year=year,
            isData=isData,
            run=evt_cols.run,
            refsAK4=refsAK4,
            syst_kind=syst_kind,
            jes_ak4_tag=jes_ak4_tag,
            jes_var=jes_var,
            evt=evt_cols.evt,
            jer_bin=jer_bin,
            jer_var_eff=(jer_var_eff if is_mc(isData) else "nom"),
            jet_gen_idx_sub=(jet_gen_idx[ak4_sel] if is_mc(isData) else None),
            gen_pt=(gen_pt if is_mc(isData) else None),
            gen_eta=(gen_eta if is_mc(isData) else None),
            gen_phi=(gen_phi if is_mc(isData) else None),
            print_evt=print_evt,
            debug_prefix=f"[AK4]{label}",
        )

        # --- Histogram fills: AK4 Nano vs corrected ---
        if H.get("hJetPt_AK4_Nano") is not None:
            OutputHistWriter.fill_h1_from_array(H["hJetPt_AK4_Nano"], ak4_cols.pt[ak4_sel])
        if H.get("hJetPt_AK4") is not None:
            OutputHistWriter.fill_h1_from_array(H["hJetPt_AK4"], ak4_pt_corr_sub)

    # MODE_AK4: ALL selected AK4
    if modes.ak4_only:
        _run_ak4_path(basic_ak4, label="")

    # MODE_BOTH: NON-OVERLAPPING AK4 (w.r.t. selected AK8)
    elif modes.both:
        _run_ak4_path(ak4_nonoverlap, label=" (non-overlap)")

    # ============================================================
    # MET Type-1 propagation + Jet Veto Map
    # ============================================================
    def _apply_met_and_jvm() -> None:
        # --- Type-1 MET propagation from jets (always uses ALL AK4 jets) ---
        if applyOnMET:
            OutputHistWriter.fill_h1_from_array(H["hMET_Nano"], arrs["MET_pt"])
            met_pt_corr = JecApplication.get_corrected_met(
                arrs=arrs,
                year=year,
                isData=isData,
                refsAK4=refsAK4,
                syst_kind=syst_kind,
                jes_ak4_tag=jes_ak4_tag,
                jes_var=jes_var,
                jer_bin=jer_bin,
                jer_var=jer_var,
                print_evt=print_evt,
            )
            if H.get("hMET") is not None:
                OutputHistWriter.fill_h1_from_array(H["hMET"], met_pt_corr)
        else:
            # If MET is not applied, we still print the raw MET for debugging.
            PrintHelper.debug_values(
                "[MET] MET_pt without Type-1 corrections:",
                arrs["MET_pt"],
                indent=4,
                event_index=print_evt,
            )

        # --- Jet Veto Map 
        # Always uses ALL AK4 jets, independent of mode.
        _ = JvmApplication.apply_jvm_flag(
            ak4_eta=ak4_cols.eta,
            ak4_phi=ak4_cols.phi,
            ak4_pt=ak4_cols.pt,
            ak4_id=ak4_cols.jetId,
            ak4_chEm=ak4_cols.chEm,
            ak4_neEm=ak4_cols.neEm,
            jvm_ref=jvm_ref,
            jvm_key=jvm_key,
        )

    _apply_met_and_jvm()

    # Persist histograms to the output file inside the correct directory tree.
    OutputHistWriter.write_histograms_to_directory(hist_dir, H)


# ============================================================
# High-level driver (years & systematics)
# ============================================================
def process_with_nominal_and_syst(
    input_file: str,
    fout: ROOT.TFile,
    year: str,
    isData: bool,
    era: Optional[str] = None,
) -> None:
    """
    Build and run the full set of systematic passes (Nominal + JES + JER)
    for a given (input_file, year, isData, era) configuration.

    This function:
      * Loads / caches the JEC/JER configs for AK4 and AK8.
      * Builds JES tag lists and JER sets.
      * Fetches correctionlib references and JVM for the given year/config.
      * Builds a task list (one entry per systematic variation).
      * Loops over tasks and calls process_events(...) for each.

    """

    # --- Tag JSONs (cached) ---
    cfgAK4 = JecConfigReader.CorrCache.get_cfg("AK4")
    cfgAK8 = JecConfigReader.CorrCache.get_cfg("AK8")

    # --- JES sets for AK4/AK8 (derive once per year) ---
    sAK4 = JecConfigReader.get_syst_tag_names(cfgAK4, year)
    sAK8 = (
        JecConfigReader.get_syst_tag_names(cfgAK8, year)
        if year in cfgAK8
        else sAK4  # fallback if AK8 tags not explicitly listed
    )

    # --- JER sets (use AK4 JSON for binning) ---
    jerSets = JecConfigReader.get_jer_sets(cfgAK4, year)

    # --- Build corrections and JVM once per (year, isData, era) ---
    refsAK4 = JecConfigReader.CorrCache.get_refs("AK4", year, isData, era)
    refsAK8 = JecConfigReader.CorrCache.get_refs("AK8", year, isData, era)
    jvm_ref, jvm_key = JvmConfigReader.CorrCache.get_jvm(year)

    # --- Fresh arrays provider so every pass starts from raw NanoAOD ---
    def fresh_arrays():
        return InputNanoReader.read_event_arrays(input_file, isData)

    # --- Build task list (Nominal + JES + JER) for this year/config ---
    tasks = BuildJecSystPass.build_syst_tasks(
        is_mc_flag=is_mc(isData),
        apply_only_on_ak4=applyOnlyOnAK4,
        apply_only_on_ak8=applyOnlyOnAK8,
        sAK4=sAK4,
        sAK8=sAK8,
        jerSets=jerSets,
    )

    # Small progress description (Data/MC | Year | Era)
    desc_parts = ["Data" if isData else "MC", year]
    if isData and era:
        desc_parts.append(era)
    progress_desc = " | ".join(desc_parts)

    progress = (
        tqdm(total=len(tasks), desc=f"Passes {progress_desc}", unit="pass")
        if PrintHelper.TQDM_AVAILABLE
        else None
    )

    # --- Loop over all (Nominal + JES + JER) passes ---
    for label, kwargs in tasks:
        PrintHelper.progress_print(str(label))
        process_events(
            fout=fout,
            year=year,
            isData=isData,
            era=era,
            refsAK4=refsAK4,
            refsAK8=refsAK8,
            jvm_ref=jvm_ref,
            jvm_key=jvm_key,
            arrs=fresh_arrays(),
            **kwargs,
        )
        if progress is not None:
            progress.update(1)

    if progress is not None:
        progress.close()


# ============================================================
# Main entry point.
# ============================================================
def main() -> None:
    # Input files (same names as in the C++ tutorial)
    fInputData = "../NanoAOD_Data.root"
    fInputMc   = "../NanoAOD_MC.root"

    # Output file
    outName = "outputHist.root"
    fout = ROOT.TFile(outName, "RECREATE")

    # Year configs 
    mcYears = [
        "2016Pre", "2016Post", "2017", "2018",
        "2022Pre", "2022Post", "2023Pre", "2023Post", "2024", "2025", 
        "2026"
    ]

    dataYearsEras = [
       ("2016Pre", "Era2016PreAll"),
       ("2016Post", "Era2016PostAll"),
       ("2017", "Era2017All"), 
       ("2018", "Era2018All"), 
       ("2022Pre", "Era2022PreAll"), 
       ("2022Post", "Era2022PostAll"), 
       ("2023Pre", "Era2023PreAll"),
       ("2023Post", "Era2023PostAll"),
       ("2024", "Era2024All"),
       ("2025", "Era2025All"),
       ("2026", "Era2026All"),
    ]

    # --- MC passes ---
    for year in mcYears:
        print("-----------------")
        print(f"[MC]   : {year}")
        print("-----------------")
        process_with_nominal_and_syst(fInputMc, fout, year, isData=False)

    # --- Data passes ---
    for year, era in dataYearsEras:
        print("-----------------")
        print(f"[Data] : {year} : {era}")
        print("-----------------")
        process_with_nominal_and_syst(fInputData, fout, year, isData=True, era=era)

    # Finalize output
    fout.Write("", ROOT.TObject.kOverwrite)
    fout.Close()
    print(f"Wrote output to {outName}")


if __name__ == "__main__":
    main()


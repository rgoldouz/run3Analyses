from typing import Optional
from dataclasses import dataclass

import ROOT
import awkward as ak
import numpy as np
import math
import uproot

import JecApplication
import JecConfigReader
import PrintHelper
import ColumnarHelper

# ============================================================
# Struct-like containers for jet correction
# ============================================================
@dataclass
class ModeConfig:
    """
    Simple container for the AK4 / AK8 jet-path mode flags.
    """
    ak4_only: bool
    ak8_only: bool
    both: bool

    @property
    def ak4_enabled(self) -> bool:
        """Return True if the AK4 jet path should be executed."""
        return self.ak4_only or self.both

    @property
    def ak8_enabled(self) -> bool:
        """Return True if the AK8 jet path should be executed."""
        return self.ak8_only or self.both



@dataclass
class JetSubsetInputs:
    """
    Collect all per-collection jet inputs in one POD-like object.

    Columnar analogue of C++ JesInputs + JerInputs, but for a *subset*
    (AK4-only, AK8-only, or a masked subset).
    """
    pt_raw: ak.Array
    eta: ak.Array
    phi: ak.Array
    area: ak.Array
    rho: ak.Array
    run: ak.Array
    evt: ak.Array

    # Gen-jet matching info (MC only)
    gen_idx: Optional[ak.Array] = None
    gen_pt: Optional[ak.Array] = None
    gen_eta: Optional[ak.Array] = None
    gen_phi: Optional[ak.Array] = None


@dataclass
class JetCorrectionConfig:
    """
    Configuration + handles for correcting a jet subset.

    Mirrors the spirit of the C++ JecContext + SystematicOptions:

      - year / isData
      - refs (JEC/JER handles)
      - JES systematic choice
      - JER systematic choice & region
      - matching radius, debug options
    """
    year: str
    isData: bool
    refs: JecConfigReader.CorrectionRefs

    # Systematic kind: "Nominal", "JES", "JER"
    syst_kind: str

    # JES systematics (MC only)
    jes_tag: Optional[str]      # node name in CorrectionSet
    jes_var: Optional[str]      # "Up" | "Down"

    # JER systematics (MC only)
    jer_bin: Optional[JecConfigReader.JerBin]
    jer_var_eff: str            # "nom" | "up" | "down"

    # Extra configuration
    mindr: float = 0.2          # ΔR for JER gen-match
    print_evt: Optional[int] = None
    debug_prefix: str = "[JETS]"


# ============================================================
# Core implementation using the struct-like units
# ============================================================

def _correct_jet_subset_structured(
    config: JetCorrectionConfig,
    inputs: JetSubsetInputs,
):
    """
    Core implementation of jet corrections using POD-like units.

    This keeps the logic clear while preserving fully columnar operations.
    """

    # -------------------------
    # 1) Nominal JES (L1, L2, residuals on data)
    # -------------------------
    pt_corr_nom, pt_after_l1 = JecApplication.jes_nominal(
        pt_raw=inputs.pt_raw,
        eta=inputs.eta,
        phi=inputs.phi,
        area=inputs.area,
        rho=inputs.rho,
        year=config.year,
        isData=config.isData,
        runs=inputs.run,
        refs=config.refs,
    )

    PrintHelper.debug_values(
        f"{config.debug_prefix} After L1FastJet pt:",
        pt_after_l1, indent=6, event_index=config.print_evt
    )
    PrintHelper.debug_values(
        f"{config.debug_prefix} JES nominal corrected pt:",
        pt_corr_nom, indent=6, event_index=config.print_evt
    )

    # -------------------------
    # 2) JES systematics (MC only)
    # -------------------------
    if (not config.isData) and config.syst_kind == "JES" and config.jes_tag:
        pt_corr_nom = JecApplication.jes_syst_shift(
            pt_corr_nom, inputs.eta, config.refs.cs,
            config.jes_tag, config.jes_var, config.print_evt
        )

    # -------------------------
    # 3) JER smearing (MC only)
    # -------------------------
    if not config.isData:
        pt_corr = JecApplication.jer_smear(
            pt_in=pt_corr_nom,
            eta=inputs.eta,
            phi=inputs.phi,
            rho=inputs.rho,
            year=config.year,
            refs=config.refs,
            var=config.jer_var_eff,
            events=inputs.evt,
            genIdx=inputs.gen_idx,
            gen_pt=inputs.gen_pt,
            gen_eta=inputs.gen_eta,
            gen_phi=inputs.gen_phi,
            mindr=config.mindr,
            region=config.jer_bin,
            print_evt=config.print_evt,
        )
    else:
        pt_corr = pt_corr_nom

    PrintHelper.debug_values(
        f"{config.debug_prefix} Final (JER) corrected pt:",
        pt_corr, indent=4, event_index=config.print_evt
    )
    return pt_corr, pt_after_l1


# ============================================================
# Public helpers (API preserved, just forward into structured core)
# ============================================================

def correct_jet_subset(
    *,
    pt_raw_sub, eta_sub, phi_sub, area_sub,
    rho, year: str, isData: bool, run,
    refs,                      # JecConfigReader.CorrectionRefs (AK4 or AK8)
    syst_kind: str,            # "Nominal" | "JES" | "JER"
    jes_tag: Optional[str],    # collection-specific JES tag
    jes_var: Optional[str],    # "Up" | "Down"
    evt,
    jer_bin,                   # Optional[JecConfigReader.JerBin]
    jer_var_eff: str,          # "nom" | "up" | "down"
    jet_gen_idx_sub=None,      # gen-idx for this collection (masked) if MC
    gen_pt=None, gen_eta=None, gen_phi=None,
    mindr: float = 0.2,        # DeltaR for JER gen-match (AK4=0.2, AK8=0.4)
    print_evt: Optional[int] = None,
    debug_prefix: str = "[JETS]",
):
    """
    Wrapper with the original signature, now internally packing arguments
    into JetSubsetInputs + JetCorrectionConfig.

    This keeps call-sites unchanged while making the implementation
    struct-like and self-explanatory.
    """
    inputs = JetSubsetInputs(
        pt_raw=pt_raw_sub,
        eta=eta_sub,
        phi=phi_sub,
        area=area_sub,
        rho=rho,
        run=run,
        evt=evt,
        gen_idx=jet_gen_idx_sub,
        gen_pt=gen_pt,
        gen_eta=gen_eta,
        gen_phi=gen_phi,
    )

    config = JetCorrectionConfig(
        year=year,
        isData=isData,
        refs=refs,
        syst_kind=syst_kind,
        jes_tag=jes_tag,
        jes_var=jes_var,
        jer_bin=jer_bin,
        jer_var_eff=jer_var_eff,
        mindr=mindr,
        print_evt=print_evt,
        debug_prefix=debug_prefix,
    )

    return _correct_jet_subset_structured(config, inputs)


def correct_ak4_subset(**kwargs):
    """
    AK4-specialised wrapper: just sets defaults and renames keys
    before delegating to correct_jet_subset.
    """
    kwargs.setdefault("mindr", 0.2)
    kwargs.setdefault("debug_prefix", "[AK4]")
    # rename for generic helper
    kwargs["refs"]    = kwargs.pop("refsAK4")
    kwargs["jes_tag"] = kwargs.pop("jes_ak4_tag")
    return correct_jet_subset(**kwargs)


def correct_ak8_subset(**kwargs):
    """
    AK8-specialised wrapper: just sets defaults and renames keys
    before delegating to correct_jet_subset.
    """
    kwargs.setdefault("mindr", 0.4)
    kwargs.setdefault("debug_prefix", "[AK8]")
    # rename for generic helper
    kwargs["refs"]    = kwargs.pop("refsAK8")
    kwargs["jes_tag"] = kwargs.pop("jes_ak8_tag")
    return correct_jet_subset(**kwargs)


import uproot
import awkward as ak
from dataclasses import dataclass

"""
InputNanoReader
----------------
Small helper module to read the minimal set of NanoAOD branches needed for
the JEC/JVM tutorial.
"""


def read_event_arrays(input_file: str, isData: bool):
    """
    Read a curated set of NanoAOD branches into awkward arrays.

    Parameters
    ----------
    input_file : str
        Path (or XRootD URL) to the NanoAOD ROOT file.
    isData : bool
        If True, read only reconstructed-level branches (no generator-level info).
        If False (MC), also read generator-level jet branches used for JER and
        response studies.

    Returns
    -------
    dict[str, ak.Array]
        A dictionary mapping branch names to awkward arrays, as returned by
        `uproot.TTree.arrays(..., library="ak", how=dict)`.

    Notes
    -----
    The branch list here should match what is actually used in the rest of
    the tutorial code. If you add/remove branches elsewhere, please update
    this function as well.
    """
    with uproot.open(input_file) as fin:
        # Main NanoAOD event tree
        t = fin["Events"]

        # --- Common branches (data + MC) -------------------------------------
        branches = [
            # Event identity
            "run", "luminosityBlock", "event",

            # Event-level pileup density
            "Rho_fixedGridRhoFastjetAll",

            # Reco MET (Type-1 corrected MET is derived later)
            "MET_pt", "MET_phi",

            # Raw PF MET
            "RawMET_pt", "RawMET_phi",

            # Raw Puppi MET
            "RawPuppiMET_pt", "RawPuppiMET_phi",

            # AK4 jets used for JES/JER and JVM
            "nJet",
            "Jet_pt", "Jet_eta", "Jet_phi", "Jet_mass",
            "Jet_rawFactor",           # to undo raw → corrected, or vice versa
            "Jet_muonSubtrFactor",     # to restore muons when propagating JEC to MET
            "Jet_area",
            "Jet_jetId",
            "Jet_neEmEF", "Jet_chEmEF",

            # Low pT jets specifically used in Type-1 MET corrections
            "nCorrT1METJet",
            "CorrT1METJet_rawPt",
            "CorrT1METJet_eta",
            "CorrT1METJet_phi",
            "CorrT1METJet_muonSubtrFactor",
            "CorrT1METJet_area",

            # AK8 jets used for the "fat-jet path" of the tutorial
            "nFatJet",
            "FatJet_pt", "FatJet_eta", "FatJet_phi", "FatJet_mass",
            "FatJet_rawFactor",
            "FatJet_area",
            "FatJet_jetId",
        ]

        # --- Additional generator-level branches (MC only) -------------------
        if not isData:
            branches += [
                # Reco → gen index for AK4 and AK8
                "Jet_genJetIdx",
                "FatJet_genJetAK8Idx",

                # Gen-level AK4 jets
                "nGenJet",
                "GenJet_pt", "GenJet_eta", "GenJet_phi",

                # Gen-level AK8 jets
                "nGenJetAK8",
                "GenJetAK8_pt", "GenJetAK8_eta", "GenJetAK8_phi",
            ]

        # Return as a dict of awkward arrays, keyed by branch name
        return t.arrays(branches, library="ak", how=dict)


@dataclass
class EventColumns:
    """Per-event scalar columns used across flows."""
    run: ak.Array
    lumi: ak.Array
    evt: ak.Array
    rho: ak.Array

    @classmethod
    def from_arrs(cls, arrs):
        """
        Build EventColumns from the NanoAOD arrays dict.
        """
        return cls(
            run=arrs["run"],
            lumi=arrs["luminosityBlock"],
            evt=arrs["event"],
            rho=arrs["Rho_fixedGridRhoFastjetAll"],
        )


@dataclass
class AK8Columns:
    """AK8 NanoAOD jet branches with a convenience raw pT property."""
    pt: ak.Array
    eta: ak.Array
    phi: ak.Array
    area: ak.Array
    rawFactor: ak.Array

    @property
    def pt_raw(self) -> ak.Array:
        return self.pt * (1.0 - self.rawFactor)

    @classmethod
    def from_arrs(cls, arrs):
        """
        Build AK8Columns from the NanoAOD arrays dict.
        """
        return cls(
            pt=arrs["FatJet_pt"],
            eta=arrs["FatJet_eta"],
            phi=arrs["FatJet_phi"],
            area=arrs["FatJet_area"],
            rawFactor=arrs["FatJet_rawFactor"],
        )


@dataclass
class AK4Columns:
    """AK4 NanoAOD jet branches with a convenience raw pT property."""
    pt: ak.Array
    eta: ak.Array
    phi: ak.Array
    area: ak.Array
    rawFactor: ak.Array
    muSub: ak.Array
    neEm: ak.Array
    chEm: ak.Array
    jetId: ak.Array

    @property
    def pt_raw(self) -> ak.Array:
        return self.pt * (1.0 - self.rawFactor)

    @classmethod
    def from_arrs(cls, arrs):
        """
        Build AK4Columns from the NanoAOD arrays dict.
        """
        return cls(
            pt=arrs["Jet_pt"],
            eta=arrs["Jet_eta"],
            phi=arrs["Jet_phi"],
            area=arrs["Jet_area"],
            rawFactor=arrs["Jet_rawFactor"],
            muSub=arrs["Jet_muonSubtrFactor"],
            neEm=arrs["Jet_neEmEF"],
            chEm=arrs["Jet_chEmEF"],
            jetId=arrs["Jet_jetId"],
        )



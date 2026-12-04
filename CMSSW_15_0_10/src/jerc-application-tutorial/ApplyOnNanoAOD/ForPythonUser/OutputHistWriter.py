from typing import Dict, List, Optional
import math

import awkward as ak
import numpy as np
import ROOT

"""
OutputHistWriter
----------------
Small helper module to define, fill, and write ROOT histograms for the
ApplyOnNanoAOD tutorial.

Design goals:
  * Keep all ROOT histogram / directory handling in one place.
  * Make directory naming for systematics explicit and easy to follow.
  * Avoid subtle ROOT gDirectory surprises when creating / writing objects.
"""


# ----------------------------------------------------------------------
# ROOT directory helpers
# ----------------------------------------------------------------------
def mkdirs(root_dir: ROOT.TDirectory, parts: List[str]) -> ROOT.TDirectory:
    """
    Recursively create (or reuse) subdirectories under `root_dir`.

    Parameters
    ----------
    root_dir : ROOT.TDirectory
        Top-level directory (usually the TFile).
    parts : list[str]
        Sequence of subdirectory names, e.g. ["2018", "Data", "Nominal"].

    Returns
    -------
    ROOT.TDirectory
        The deepest subdirectory corresponding to the full path.
    """
    cur = root_dir
    for p in parts:
        nxt = cur.Get(p)
        if not nxt:
            cur.cd()
            cur = cur.mkdir(p)
        else:
            cur = nxt
    cur.cd()
    return cur


def _norm_dir_name(x, default: str = "Nominal") -> str:
    """
    Normalize a directory name.

    Treats None, empty string, and "None" (case-insensitive) as `default`.
    Always returns a plain Python string.
    """
    if x is None:
        return default
    s = str(x).strip()
    if s == "" or s.lower() == "none":
        return default
    return s


def ensure_dir(parent: ROOT.TDirectory, name: str) -> ROOT.TDirectory:
    """
    Ensure a subdirectory exists under `parent` and return it.

    Parameters
    ----------
    parent : ROOT.TDirectory
        Parent directory.
    name : str
        Name of the subdirectory. Normalized through `_norm_dir_name`.

    Returns
    -------
    ROOT.TDirectory
        The existing or newly created subdirectory.

    Raises
    ------
    TypeError
        If `parent` is not a ROOT.TDirectory.
    """
    if not isinstance(parent, ROOT.TDirectory):
        raise TypeError(f"ensure_dir: 'parent' must be a TDirectory, got {type(parent)}")

    name = _norm_dir_name(name, default="Nominal")

    # Try GetDirectory; if not found, mkdir. ROOT sometimes caches TDirectories,
    # so we also check a generic Get before creating a new one.
    d = parent.GetDirectory(name)
    if not d:
        got = parent.Get(name)
        d = got if isinstance(got, ROOT.TDirectory) else parent.mkdir(name)

    d.cd()
    return d


# ----------------------------------------------------------------------
# Histogram creation / writing
# ----------------------------------------------------------------------
def make_hists(
    fout: ROOT.TFile,
    year: str,
    isData: bool,
    era: Optional[str],
    syst_set: str,
    syst_name: str,
    also_nano: bool,
):
    """
    Create a small set of 1D histograms in a directory that encodes
    (year, data/MC, era, syst set, syst name).

    Parameters
    ----------
    fout : ROOT.TFile
        Output ROOT file.
    year : str
        Year label, e.g. "2018".
    isData : bool
        True for data, False for MC.
    era : str or None
        Data-taking era (e.g. "A", "B", "RunCD"). Used only for data.
    syst_set : str
        Group name for systematics (e.g. "Nominal", "ForUncertaintyJES").
    syst_name : str
        Leaf name for a specific variation (e.g. "Nominal", "JESAbsoluteUp").
    also_nano : bool
        If True, also create histograms for "Nano" (unmodified) quantities.

    Returns
    -------
    (dict[str, ROOT.TH1F or None], ROOT.TDirectory)
        A dictionary of histograms and the directory where they live.
    """
    # Directory path:  Year / (Data|MC) / [Era] / SystSet / SystName
    parts = [year, "Data" if isData else "MC"]
    if isData and era:
        parts.append(era)
    parts += [syst_set, syst_name]

    # Preserve the current directory so we can restore it after creating
    # the subdirectory structure. PyROOT updates gDirectory implicitly.
    prev_dir = ROOT.gDirectory
    d = mkdirs(fout, parts)

    def h1(name: str) -> ROOT.TH1F:
        """
        Helper to define a standard 1D histogram for this tutorial.

        Currently:
          * 50 bins from 10 to 510 GeV
          * Sumw2 enabled
        """
        h = ROOT.TH1F(name, "", 50, 10.0, 510.0)
        h.Sumw2()
        h.SetDirectory(d)
        return h

    H = {
        # Corrected-level objects
        "hJetPt_AK4": h1("hJetPt_AK4"),
        "hJetPt_AK8": h1("hJetPt_AK8"),
        "hMET": h1("hMET"),

        # Optional NanoAOD-level (unmodified) objects for comparison
        "hJetPt_AK4_Nano": h1("hJetPt_AK4_Nano") if also_nano else None,
        "hJetPt_AK8_Nano": h1("hJetPt_AK8_Nano") if also_nano else None,
        "hMET_Nano": h1("hMET_Nano") if also_nano else None,
    }

    if prev_dir:
        prev_dir.cd()

    return H, d


def write_histograms_to_directory(
    directory: ROOT.TDirectory,
    histograms: Dict[str, Optional[ROOT.TH1]],
) -> None:
    """
    Write all non-null histograms from `histograms` into `directory`.

    Histograms are written with kOverwrite and their directory ownership
    is set to `directory` to avoid surprises if gDirectory changes.

    Parameters
    ----------
    directory : ROOT.TDirectory
        Target directory to write into.
    histograms : dict[str, ROOT.TH1 or None]
        Mapping from label to histogram. Any None entries are ignored.

    Raises
    ------
    TypeError
        If `directory` is not a ROOT.TDirectory.
    """

    if not isinstance(directory, ROOT.TDirectory):
        raise TypeError(
            f"write_histograms_to_directory: expected ROOT.TDirectory, got {type(directory)}"
        )

    prev_dir = ROOT.gDirectory
    directory.cd()
    try:
        for hist in histograms.values():
            if hist is None:
                continue

            # Ensure the histogram is owned by the destination directory and
            # write / overwrite it. SetDirectory keeps ROOT from auto-assigning
            # it elsewhere if gDirectory changes between calls.
            hist.SetDirectory(directory)
            hist.Write(hist.GetName(), ROOT.TObject.kOverwrite)
    finally:
        if prev_dir:
            prev_dir.cd()


def fill_h1_from_array(h: ROOT.TH1F, arr) -> None:
    """
    Fill a TH1F using a (possibly jagged) awkward array.

    This function:
      * flattens `arr` to 1D with awkward,
      * uses numpy.histogram to match the existing binning of `h`,
      * sets bin contents and sqrt(N) errors,
      * sets the histogram "entries" counter to the number of elements.

    Parameters
    ----------
    h : ROOT.TH1F
        Target histogram. If `h` is None, nothing is done.
    arr : awkward.Array or array-like
        Input values (can be jagged).
    """
    if h is None:
        return

    flat = ak.to_numpy(ak.flatten(arr, axis=None))
    n_entries = float(flat.size)

    # Even if there are no entries, we want the Entries counter to be set.
    if flat.size == 0:
        h.SetEntries(n_entries)
        return

    counts, edges = np.histogram(
        flat,
        bins=h.GetNbinsX(),
        range=(h.GetXaxis().GetXmin(), h.GetXaxis().GetXmax()),
    )

    for i in range(1, h.GetNbinsX() + 1):
        c = counts[i - 1]
        h.SetBinContent(i, c)
        h.SetBinError(i, math.sqrt(c))

    h.SetEntries(n_entries)


# ----------------------------------------------------------------------
# Systematic naming helpers
# ----------------------------------------------------------------------
def resolve_syst_names(
    syst_kind,
    syst_set=None,
    syst_name=None,
    jes_ak4_tag=None,
    jes_ak8_tag=None,
    jes_var=None,
    jer_bin=None,
    jer_var=None,
):
    """
    Decide (1) the histogram group (directory) name and
           (2) the final systematic leaf name.

    This is the single point of truth for naming the systematic
    directories and variations written to the output ROOT file.

    Returns
    -------
    (str, str)
        (syst_set_name, syst_name_final), where:
          * syst_set_name is the directory / group name.
          * syst_name_final is the leaf name for the variation.
    """

    # ------------------------------------------------------------------
    # 1. Decide histogram group / directory (syst_set_name)
    # ------------------------------------------------------------------
    if syst_set is None:
        if syst_kind == "Nominal":
            syst_set_name = "Nominal"
        elif syst_kind == "JES":
            syst_set_name = "ForUncertaintyJES"
        elif syst_kind == "JER":
            syst_set_name = "ForUncertaintyJER"
        else:
            syst_set_name = syst_kind
    else:
        syst_set_name = syst_set

    # ------------------------------------------------------------------
    # 2. Decide final systematic name (syst_name_final)
    # ------------------------------------------------------------------
    if syst_name is None:
        # Default naming if the caller does not force a name
        if syst_kind == "Nominal":
            syst_name_final = "Nominal"

        elif syst_kind == "JES":
            # Prefer AK4 tag, then AK8 tag, then generic "JES"
            base = jes_ak4_tag or jes_ak8_tag or "JES"
            syst_name_final = f"{base}_{jes_var}" if jes_var else base

        elif syst_kind == "JER":
            if jer_bin is not None and jer_var in ("up", "down"):
                suffix = "Up" if jer_var == "up" else "Down"
                syst_name_final = f"{jer_bin.label}_{suffix}"
            else:
                syst_name_final = "JER"

        else:
            syst_name_final = syst_kind

    else:
        # Caller provided a base name; we only decorate it where needed
        if syst_kind == "JES" and jes_var:
            syst_name_final = f"{syst_name}_{jes_var}"

        elif syst_kind == "JER" and jer_bin is not None and jer_var in ("up", "down"):
            suffix = "Up" if jer_var == "up" else "Down"
            syst_name_final = f"{syst_name}_{suffix}"

        else:
            syst_name_final = syst_name

    return syst_set_name, syst_name_final


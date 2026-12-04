#!/usr/bin/env python3
#
# Helper to construct the list of (label, kwargs) tasks for
# Nominal + JES + JER passes, given the current mode flags.

from typing import List, Dict, Tuple


def build_syst_tasks(
    is_mc_flag: bool,
    apply_only_on_ak4: bool,
    apply_only_on_ak8: bool,
    sAK4,
    sAK8,
    jerSets,
) -> List[Tuple[str, Dict[str, object]]]:
    """
    Build the list of (label, kwargs) tasks for a given (year, data/MC) config.

    Parameters
    ----------
    is_mc_flag        : True for MC, False for data.
    apply_only_on_ak4 : Current AK4-only mode flag.
    apply_only_on_ak8 : Current AK8-only mode flag.
    sAK4, sAK8        : JES systematic tag maps for AK4/AK8.
    jerSets           : JER region/bin definitions.

    Returns
    -------
    tasks : list of (label, kwargs) to be fed to `process_events`.
    """
    tasks: List[Tuple[str, Dict[str, object]]] = []

    def add_task(
        label: str,
        *,
        syst_kind: str,
        jes_ak4_tag=None,
        jes_ak8_tag=None,
        jes_var=None,
        jer_bin=None,
        jer_var=None,
        syst_set=None,
        syst_name=None,
    ) -> None:
        """Small helper to keep the task dictionaries uniform."""
        tasks.append((
            label,
            {
                "syst_kind": syst_kind,
                "jes_ak4_tag": jes_ak4_tag,
                "jes_ak8_tag": jes_ak8_tag,
                "jes_var": jes_var,
                "jer_bin": jer_bin,
                "jer_var": jer_var,
                "syst_set": syst_set,
                "syst_name": syst_name,
            },
        ))

    # Always add Nominal
    add_task(
        " [Nominal]",
        syst_kind="Nominal",
        syst_set="Nominal",
        syst_name="Nominal",
    )

    # MC-only: JES + JER variations
    if is_mc_flag:
        # 1) Correlated JES systematics
        if apply_only_on_ak4:
            for setName, pairs in sAK4.items():
                for fullTag, baseName in pairs:
                    for var in ("Up", "Down"):
                        add_task(
                            f"\n [JES Syst]: {baseName}_{var}",
                            syst_kind="JES",
                            jes_ak4_tag=fullTag,
                            jes_ak8_tag=None,
                            jes_var=var,
                            jer_bin=None,
                            jer_var=None,
                            syst_set=setName,
                            syst_name=baseName,
                        )
        elif apply_only_on_ak8:
            for setName, pairs in sAK8.items():
                for fullTag, baseName in pairs:
                    for var in ("Up", "Down"):
                        add_task(
                            f"\n [JES Syst]: {baseName}_{var}",
                            syst_kind="JES",
                            jes_ak4_tag=None,
                            jes_ak8_tag=fullTag,
                            jes_var=var,
                            jer_bin=None,
                            jer_var=None,
                            syst_set=setName,
                            syst_name=baseName,
                        )
        else:
            # loop over every set present in either AK4 or AK8
            for setName in sorted(set(sAK4.keys()) | set(sAK8.keys())):
                ak4_pairs = sAK4.get(setName, [])
                ak8_pairs = sAK8.get(setName, [])

                # base -> full tag maps for this set
                base_to_ak4 = {base: full for (full, base) in ak4_pairs}
                base_to_ak8 = {base: full for (full, base) in ak8_pairs}

                # intersection per-set
                common_bases = sorted(set(base_to_ak4) & set(base_to_ak8))
                for base in common_bases:
                    for var in ("Up", "Down"):
                        add_task(
                            f"\n [JES Syst]: {base}_{var}",
                            syst_kind="JES",
                            jes_ak4_tag=base_to_ak4[base],
                            jes_ak8_tag=base_to_ak8[base],
                            jes_var=var,
                            jer_bin=None,
                            jer_var=None,
                            syst_set=setName,
                            syst_name=base,
                        )

        # 2) JER systematics (region-gated up/down)
        for setName, bins in jerSets.items():
            for b in bins:
                for var in ("up", "down"):
                    add_task(
                        f"\n [JER Syst]: {setName}/{b.label}_{'Up' if var == 'up' else 'Down'}",
                        syst_kind="JER",
                        jes_ak4_tag=None,
                        jes_ak8_tag=None,
                        jes_var=None,
                        jer_bin=b,
                        jer_var=var,
                        syst_set=setName,
                        syst_name=b.label,
                    )

    return tasks


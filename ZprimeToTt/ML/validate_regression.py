import glob
import os
from concurrent.futures import ThreadPoolExecutor
import matplotlib
matplotlib.use("Agg")  # headless rendering on glados
import matplotlib.pyplot as plt
import numpy as np
import onnxruntime as ort
import pandas as pd
import uproot

HISTS_DIR = "/groups/mhildret/rgoldouz/run3Analyses/ZprimeToTt/hists"
EVAL_PKL = "models/test_eval.pkl"
MODEL_NAME = "ttMassReg_global"
PLOT_DIR = "models/plots"
HOLDOUT_MASSES = {2000, 4500}

REGION_NAMES = {
    0: "1b0j",
    1: "2b0j",
    2: "1j0t",
    3: "1j1t",
    4: "2j0t",
    5: "2j1t",
    6: "2j2t",
}


def weighted_quantiles(values, weights, quantiles=(0.16, 0.50, 0.84)):
    values = np.asarray(values, dtype=np.float64)
    weights = np.abs(np.asarray(weights, dtype=np.float64))
    mask = np.isfinite(values) & np.isfinite(weights) & (weights > 0)
    values, weights = values[mask], weights[mask]
    if len(values) == 0:
        return [np.nan] * len(quantiles)
    sorter = np.argsort(values)
    values, weights = values[sorter], weights[sorter]
    cdf = (np.cumsum(weights) - 0.5 * weights) / np.sum(weights)
    return np.interp(quantiles, cdf, values)


def check_onnx_parity():
    print("\n=== [Check 1] Verifying ONNX Runtime Inference Parity ===", flush=True)
    onnx_path = f"models/{MODEL_NAME}.onnx"
    txt_path = f"models/{MODEL_NAME}.txt"
    feat_path = f"models/{MODEL_NAME}_features.txt"

    if not (os.path.exists(onnx_path) and os.path.exists(txt_path) and os.path.exists(feat_path)):
        print("  Skipping parity check (model or feature file missing).", flush=True)
        return

    import lightgbm as lgb

    cand_files = sorted(glob.glob(os.path.join(HISTS_DIR, "2024_*ZPrime*.root")))
    if not cand_files:
        cand_files = [os.path.join(HISTS_DIR, "2024_TT_TTTo2L2Nu.root")]
    cand_files = [p for p in cand_files if os.path.exists(p)]
    if not cand_files:
        print("  Skipping parity check (no ROOT files found).", flush=True)
        return

    with open(feat_path) as f:
        features = [line.strip() for line in f if line.strip()]

    needed = sorted(set(features + ["ttMassReg_inRegion", "ttMassReg_regionId", "ttMassReg_recoMtt"]))
    with uproot.open(cand_files[0]) as f:
        arr = f["ttMassRegression"].arrays(needed, entry_stop=20000, library="np")

    valid = (
        (arr["ttMassReg_inRegion"] != 0)
        & (arr["ttMassReg_regionId"] >= 0)
        & (arr["ttMassReg_regionId"] <= 6)
        & (arr["ttMassReg_recoMtt"] > 50.0)
    )
    idx = np.flatnonzero(valid)[:1000]
    if len(idx) == 0:
        print("  Skipping parity check (no valid events in first 20k entries).", flush=True)
        return

    X_np = np.column_stack([arr[col][idx].astype(np.float32) for col in features])
    X_np[X_np <= -998.0] = np.nan

    booster = lgb.Booster(model_file=txt_path)
    pred_lgb = booster.predict(X_np)

    sess = ort.InferenceSession(onnx_path, providers=["CPUExecutionProvider"])
    pred_onnx = sess.run(None, {"input": X_np})[0].ravel()

    reco = arr["ttMassReg_recoMtt"][idx]
    reg_lgb = reco * np.exp(pred_lgb)
    reg_onnx = reco * np.exp(pred_onnx)
    max_rel_diff = np.max(np.abs(reg_onnx - reg_lgb) / np.maximum(reg_lgb, 1.0))
    print(f"  Checked {len(idx)} events from {os.path.basename(cand_files[0])}: "
          f"max relative diff = {max_rel_diff:.2e}", flush=True)

import re


def load_w1p_from_root(onnx_path, feat_path):
    """Evaluate the trained ONNX model directly on W1p ROOT files in HISTS_DIR."""
    with open(feat_path) as f:
        features = [line.strip() for line in f if line.strip()]

    needed = sorted(set(features + [
        "ttMassReg_inRegion", "ttMassReg_regionId",
        "ttMassReg_genMtt", "ttMassReg_recoMtt", "ttMassReg_weight",
    ]))

    w1p_files = sorted(
        p for p in glob.glob(os.path.join(HISTS_DIR, "*.root"))
        if "zprime" in os.path.basename(p).lower()
        and re.search(r"W1p?(?:[_.]|$)", os.path.basename(p), flags=re.IGNORECASE)
    )
    if not w1p_files:
        print("  No W1p ROOT files found in HISTS_DIR.", flush=True)
        return pd.DataFrame()

    sess = ort.InferenceSession(onnx_path, providers=["CPUExecutionProvider"])
    dfs = []

    for path in w1p_files:
        fname = os.path.basename(path)
        m = re.search(r"M(\d+)", fname, flags=re.IGNORECASE)
        if not m:
            continue
        mass_pt = int(m.group(1))

        with uproot.open(path) as f:
            if "ttMassRegression" not in f:
                continue
            tree = f["ttMassRegression"]
            if set(needed) - set(tree.keys()):
                print(f"  Skipping {fname} (stale tree schema)", flush=True)
                continue
            arr = tree.arrays(needed, library="np")

        valid = (
            (arr["ttMassReg_inRegion"] != 0)
            & (arr["ttMassReg_regionId"] >= 0)
            & (arr["ttMassReg_regionId"] <= 6)
            & (arr["ttMassReg_genMtt"] > 100.0)
            & (arr["ttMassReg_recoMtt"] > 50.0)
        )
        if not np.any(valid):
            continue

        X_np = np.column_stack([arr[col][valid].astype(np.float32) for col in features])
        X_np[X_np <= -998.0] = np.nan
        pred = sess.run(None, {"input": X_np})[0].ravel()

        reco = arr["ttMassReg_recoMtt"][valid]
        dfs.append(pd.DataFrame({
            "ttMassReg_regionId": arr["ttMassReg_regionId"][valid].astype(np.int32),
            "sample_mass": mass_pt,
            "sample_width": 1,
            "is_ttbar": 0,
            "ttMassReg_weight": arr["ttMassReg_weight"][valid],
            "ttMassReg_genMtt": arr["ttMassReg_genMtt"][valid],
            "ttMassReg_recoMtt": reco,
            "regMtt": reco * np.exp(pred),
        }))

    return pd.concat(dfs, ignore_index=True) if dfs else pd.DataFrame()


def analyze_signals_and_ttbar():
    print("\n=== [Check 2] Generating Signal Closure, Resolution & SM ttbar Plots ===", flush=True)
    if not os.path.exists(EVAL_PKL):
        print(f"  ERROR: {EVAL_PKL} not found.", flush=True)
        return

    df = pd.read_pickle(EVAL_PKL)
    if not ((df["is_ttbar"] == 0) & (df["sample_width"] == 1)).any():
        w1p_df = load_w1p_from_root(f"models/{MODEL_NAME}.onnx", f"models/{MODEL_NAME}_features.txt")
        if not w1p_df.empty:
            df = pd.concat([df, w1p_df], ignore_index=True)
    os.makedirs(PLOT_DIR, exist_ok=True)
    print(f"  Loaded {EVAL_PKL}: {len(df):,} total rows "
          f"(signal={(df['is_ttbar'] == 0).sum():,}, ttbar={(df['is_ttbar'] == 1).sum():,})", flush=True)

    sig_all = df[df["is_ttbar"] == 0]
    avail_widths = sorted(sig_all["sample_width"].unique()) if not sig_all.empty else []
    target_width = 1 if 1 in avail_widths else (avail_widths[0] if avail_widths else None)
    if target_width is not None:
        print(f"  Available signal widths: {avail_widths} -> using W{target_width}p for closure/peak plots", flush=True)
    else:
        print("  WARNING: No signal rows (is_ttbar == 0) in test_eval.pkl; only ttbar plots will be made.", flush=True)

    slices = [(None, "all_regions", "All Regions Combined")] + [
        (rid, f"reg{rid}_{rname}", f"Region {rid} ({rname})")
        for rid, rname in REGION_NAMES.items()
    ]

    region_curves = {}
    n_plots = 0

    for rid, file_prefix, title_prefix in slices:
        sub = df if rid is None else df[df["ttMassReg_regionId"] == rid]
        if sub.empty:
            continue

        # --- Signal Closure & Peak Plots (independent of ttbar plot) ---
        if target_width is not None:
            w_sig = sub[(sub["is_ttbar"] == 0) & (sub["sample_width"] == target_width)]
            masses = sorted(w_sig["sample_mass"].unique())

            stats = []
            for m in masses:
                s = w_sig[w_sig["sample_mass"] == m]
                if len(s) < 20:
                    continue
                w = s["ttMassReg_weight"].values
                r_reco = s["ttMassReg_recoMtt"].values / s["ttMassReg_genMtt"].values
                r_reg = s["regMtt"].values / s["ttMassReg_genMtt"].values

                q16_0, q50_0, q84_0 = weighted_quantiles(r_reco, w)
                q16_1, q50_1, q84_1 = weighted_quantiles(r_reg, w)
                res_0 = (q84_0 - q16_0) / (2.0 * q50_0)
                res_1 = (q84_1 - q16_1) / (2.0 * q50_1)
                stats.append((m, q50_0, q50_1, res_0, res_1))

            if stats:
                st = np.array(stats)
                if rid is not None:
                    region_curves[rid] = st

                # Plot 1: Closure & Effective Resolution vs m_Z'
                fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(8, 7), sharex=True)
                ax1.plot(st[:, 0], st[:, 1], "o--", label="Reco $m_{t\\bar{t}}$")
                ax1.plot(st[:, 0], st[:, 2], "s-", label="Regressed $m_{t\\bar{t}}$")
                ax1.axhline(1.0, color="k", linestyle=":", linewidth=1)
                for hm in HOLDOUT_MASSES:
                    ax1.axvline(hm, color="red", alpha=0.3, linestyle="--")
                ax1.set_ylabel("Median($m / m_{\\mathrm{gen}}$)")
                ax1.set_ylim(0.50, max(1.15, np.max(st[:, 1:3]) * 1.06))
                ax1.set_title(f"{title_prefix} (W{target_width}p): Closure & Resolution")
                ax1.legend()
                ax1.grid(alpha=0.3)

                ax2.plot(st[:, 0], st[:, 3], "o--", label="Reco $\\sigma_{\\mathrm{eff}}/\\mu$")
                ax2.plot(st[:, 0], st[:, 4], "s-", label="Regressed $\\sigma_{\\mathrm{eff}}/\\mu$")
                for hm in HOLDOUT_MASSES:
                    ax2.axvline(hm, color="red", alpha=0.3, linestyle="--")
                ax2.set_xlabel("$m_{Z'}$ [GeV]")
                ax2.set_ylabel("Effective Resolution $(Q_{84}-Q_{16})/(2 Q_{50})$")
                ax2.set_ylim(0.0, max(0.35, np.max(st[:, 3:5]) * 1.12))
                ax2.legend()
                ax2.grid(alpha=0.3)
                fig.tight_layout()
                fig.savefig(f"{PLOT_DIR}/{file_prefix}_closure_resolution.png", dpi=130)
                plt.close(fig)
                n_plots += 1

                # Plot 2: Peak Sharpening
                fig, ax = plt.subplots(figsize=(9, 5))
                demo_masses = [m for m in [800, 2000, 3000, 4500, 6000] if m in masses]
                if not demo_masses:
                    demo_masses = masses[::max(1, len(masses) // 5)][:5]
                for idx, m in enumerate(demo_masses):
                    color = f"C{idx}"
                    s = w_sig[w_sig["sample_mass"] == m]
                    w_abs = np.abs(s["ttMassReg_weight"].values)
                    if np.sum(w_abs) <= 0:
                        continue
                    w_norm = w_abs / np.sum(w_abs)
                    bins = np.linspace(0.2 * m, 1.6 * m, 45)

                    ax.hist(s["ttMassReg_recoMtt"], bins=bins, weights=w_norm,
                            histtype="step", linestyle="--", linewidth=1.3, color=color, alpha=0.75)
                    ax.hist(s["regMtt"], bins=bins, weights=w_norm,
                            histtype="step", linestyle="-", linewidth=2.0, color=color, label=f"M{m}")

                ax.plot([], [], color="k", linestyle="--", linewidth=1.3, label="Reco $m_{t\\bar{t}}$")
                ax.plot([], [], color="k", linestyle="-", linewidth=2.0, label="Regressed $m_{t\\bar{t}}$")
                ax.set_xlabel("$m_{t\\bar{t}}$ [GeV]")
                ax.set_ylabel("Fraction of Events / Bin")
                ax.set_title(f"{title_prefix} (W{target_width}p): Peak Sharpening")
                ax.legend(ncol=2)
                ax.grid(alpha=0.3)
                fig.tight_layout()
                fig.savefig(f"{PLOT_DIR}/{file_prefix}_signal_peaks.png", dpi=130)
                plt.close(fig)
                n_plots += 1

        # --- Plot 3: Held-Out SM ttbar Non-Sculpting Check ---
        tt = sub[sub["is_ttbar"] == 1]
        if len(tt) > 50:
            fig, ax = plt.subplots(figsize=(9, 5))
            bins = np.arange(300, 4550, 50)
            w_tt = np.abs(tt["ttMassReg_weight"].values)
            ax.hist(tt["ttMassReg_recoMtt"], bins=bins, weights=w_tt,
                    histtype="step", linewidth=1.5, linestyle="--", label="SM $t\\bar{t}$ Reco")
            ax.hist(tt["regMtt"], bins=bins, weights=w_tt,
                    histtype="step", linewidth=1.8, label="SM $t\\bar{t}$ Regressed")
            ax.set_yscale("log")
            ax.set_xlabel("$m_{t\\bar{t}}$ [GeV] (50 GeV bins)")
            ax.set_ylabel("Weighted Events / 50 GeV")
            ax.set_title(f"{title_prefix}: Held-Out SM $t\\bar{{t}}$ Non-Sculpting Check")
            ax.legend()
            ax.grid(alpha=0.3)
            fig.tight_layout()
            fig.savefig(f"{PLOT_DIR}/{file_prefix}_ttbar_sculpting.png", dpi=130)
            plt.close(fig)
            n_plots += 1

    # --- Plot 4: Multi-Region Overview Comparison ---
    if region_curves:
        fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(10, 8), sharex=True)
        for rid, st in sorted(region_curves.items()):
            lbl = f"{rid}: {REGION_NAMES[rid]}"
            ax1.plot(st[:, 0], st[:, 2], "o-", linewidth=1.6, markersize=4, label=lbl)
            ax2.plot(st[:, 0], st[:, 4], "o-", linewidth=1.6, markersize=4, label=lbl)

        ax1.axhline(1.0, color="k", linestyle=":", linewidth=1)
        ax1.set_ylabel("Regressed Median($m / m_{\\mathrm{gen}}$)")
        ax1.set_ylim(0.75, 1.15)
        ax1.set_title("Unified Global Model: Cross-Region Closure & Resolution Overview")
        ax1.legend(ncol=4, fontsize=9)
        ax1.grid(alpha=0.3)

        ax2.set_xlabel("$m_{Z'}$ [GeV]")
        ax2.set_ylabel("Regressed $\\sigma_{\\mathrm{eff}}/\\mu$")
        ax2.set_ylim(0.0, 0.25)
        ax2.grid(alpha=0.3)

        fig.tight_layout()
        fig.savefig(f"{PLOT_DIR}/all_regions_overview.png", dpi=130)
        plt.close(fig)
        n_plots += 1

    print(f"  Generated {n_plots} plots in {PLOT_DIR}/", flush=True)


def check_other_backgrounds(max_events_per_file=300_000, chunk_size=16384):
    """Evaluate global ONNX model on non-ttbar MC backgrounds in HISTS_DIR."""
    print(f"\n=== [Check 3] Checking Non-ttbar Backgrounds in {HISTS_DIR} ===", flush=True)
    onnx_path = f"models/{MODEL_NAME}.onnx"
    feat_path = f"models/{MODEL_NAME}_features.txt"
    if not (os.path.exists(onnx_path) and os.path.exists(feat_path)):
        print("  Skipping background check (ONNX model or feature file missing).", flush=True)
        return

    all_roots = sorted(glob.glob(os.path.join(HISTS_DIR, "2024_*.root")))
    bkg_paths = [
        p for p in all_roots
        if "ZPrime" not in p and "ttbar" not in p and "2024_TT_" not in p and "data" not in p.lower()
    ]
    if not bkg_paths:
        print("  No additional MC background files found in HISTS_DIR.", flush=True)
        return

    opts = ort.SessionOptions()
    opts.intra_op_num_threads = 4
    sess = ort.InferenceSession(onnx_path, sess_options=opts, providers=["CPUExecutionProvider"])
    with open(feat_path) as f:
        features = [line.strip() for line in f if line.strip()]

    needed = sorted(set(features + ["ttMassReg_inRegion", "ttMassReg_regionId", "ttMassReg_recoMtt", "ttMassReg_weight"]))

    for path in bkg_paths:
        fname = os.path.basename(path)
        with uproot.open(path, decompression_executor=ThreadPoolExecutor(max_workers=4)) as f:
            if "ttMassRegression" not in f:
                continue
            tree = f["ttMassRegression"]
            missing = set(needed) - set(tree.keys())
            if missing:
                continue
            print(f"  Reading {fname} (up to {max_events_per_file:,} entries)...", flush=True)
            arr = tree.arrays(needed, entry_stop=max_events_per_file, library="np")

        valid = (
            (arr["ttMassReg_inRegion"] != 0)
            & (arr["ttMassReg_regionId"] >= 0)
            & (arr["ttMassReg_regionId"] <= 6)
            & (arr["ttMassReg_recoMtt"] > 50.0)
        )
        if not np.any(valid):
            continue

        X_np = np.column_stack([arr[col][valid].astype(np.float32) for col in features])
        X_np[X_np <= -998.0] = np.nan

        preds = np.empty(len(X_np), dtype=np.float32)
        for start in range(0, len(X_np), chunk_size):
            end = start + chunk_size
            preds[start:end] = sess.run(None, {"input": X_np[start:end]})[0].ravel()

        reco = arr["ttMassReg_recoMtt"][valid]
        reg = reco * np.exp(preds)
        w_bkg = np.abs(arr["ttMassReg_weight"][valid])

        print(f"  {fname:35s} | N={len(reco):6d} | median reco={np.median(reco):6.1f} -> reg={np.median(reg):6.1f} GeV", flush=True)

        if len(reco) > 100:
            fig, ax = plt.subplots(figsize=(9, 5))
            bins = np.arange(300, 4550, 50)
            ax.hist(reco, bins=bins, weights=w_bkg,
                    histtype="step", linewidth=1.5, linestyle="--", label="Reco $m_{t\\bar{t}}$")
            ax.hist(reg, bins=bins, weights=w_bkg,
                    histtype="step", linewidth=1.8, label="Regressed $m_{t\\bar{t}}$")
            ax.set_yscale("log")
            ax.set_xlabel("$m_{t\\bar{t}}$ [GeV] (50 GeV bins)")
            ax.set_ylabel("Weighted Events / 50 GeV")
            ax.set_title(f"{fname}: Background Non-Sculpting Check (All Regions)")
            ax.legend()
            ax.grid(alpha=0.3)
            fig.tight_layout()
            stem = os.path.splitext(fname)[0]
            fig.savefig(f"{PLOT_DIR}/{stem}_sculpting.png", dpi=120)
            plt.close(fig)


if __name__ == "__main__":
    check_onnx_parity()
    analyze_signals_and_ttbar()
    check_other_backgrounds()
    print(f"\nAll plots saved under {PLOT_DIR}/", flush=True)

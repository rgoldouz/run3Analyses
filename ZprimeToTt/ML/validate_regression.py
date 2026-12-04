import glob
import os
import matplotlib
matplotlib.use("Agg")  # headless rendering on glados
import matplotlib.pyplot as plt
import numpy as np
import onnxruntime as ort
import pandas as pd
import uproot

HISTS_DIR = "/groups/mhildret/rgoldouz/run3Analyses/ZprimeToTt/hists"
EVAL_PKL = "models/test_eval.pkl"
CACHE_PKL = "models/cached_ttMassReg.pkl"
PLOT_DIR = "models/plots"
HOLDOUT_MASSES = {2000, 4500}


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
    print("\n=== [Check 5] Verifying ONNX Runtime Inference Parity ===")
    if not os.path.exists(CACHE_PKL):
        print("Skipping parity check (cached_ttMassReg.pkl not found).")
        return

    full_df = pd.read_pickle(CACHE_PKL)
    eval_df = pd.read_pickle(EVAL_PKL)

    for cat in [0, 1, 2]:
        onnx_path = f"models/ttMassReg_cat{cat}.onnx"
        feat_path = f"models/ttMassReg_cat{cat}_features.txt"
        if not (os.path.exists(onnx_path) and os.path.exists(feat_path)):
            continue

        with open(feat_path) as f:
            features = [line.strip() for line in f if line.strip()]

        sub = full_df[
            (full_df["ttMassReg_category"] == cat)
            & (full_df["sample_width"] == 1)
            & (full_df["ttMassReg_genMtt"] > 100.0)
            & (full_df["ttMassReg_recoMtt"] > 50.0)
        ].head(500)

        X = sub[features].astype(np.float32).replace(-999.0, np.nan)
        for col in X.select_dtypes(include=["bool"]).columns:
            X[col] = X[col].astype(np.float32)

        sess = ort.InferenceSession(onnx_path, providers=["CPUExecutionProvider"])
        pred_onnx = sess.run(None, {"input": X.to_numpy(dtype=np.float32)})[0].ravel()
        reg_onnx = sub["ttMassReg_recoMtt"].values * np.exp(pred_onnx)

        ref = eval_df[
            (eval_df["ttMassReg_category"] == cat) & (eval_df["sample_width"] == 1)
        ]["regMtt"].values[: len(reg_onnx)]

        max_rel_diff = np.max(np.abs(reg_onnx - ref) / np.maximum(ref, 1.0))
        print(f"  Cat {cat}: max relative diff (ONNX vs LightGBM) = {max_rel_diff:.2e}")

def analyze_signals_and_ttbar():
    df = pd.read_pickle(EVAL_PKL)
    os.makedirs(PLOT_DIR, exist_ok=True)

    for cat in [0, 1, 2]:
        sub = df[df["ttMassReg_category"] == cat]
        if sub.empty:
            continue

        w1p = sub[sub["sample_width"] == 1]
        masses = sorted(w1p["sample_mass"].unique())

        stats = []
        for m in masses:
            s = w1p[w1p["sample_mass"] == m]
            if len(s) < 30:
                continue
            w = s["ttMassReg_weight"].values
            r_reco = s["ttMassReg_recoMtt"].values / s["ttMassReg_genMtt"].values
            r_reg = s["regMtt"].values / s["ttMassReg_genMtt"].values

            q16_0, q50_0, q84_0 = weighted_quantiles(r_reco, w)
            q16_1, q50_1, q84_1 = weighted_quantiles(r_reg, w)
            res_0 = (q84_0 - q16_0) / (2.0 * q50_0)
            res_1 = (q84_1 - q16_1) / (2.0 * q50_1)
            stats.append((m, q50_0, q50_1, res_0, res_1))

        if not stats:
            continue
        st = np.array(stats)

        # Plot 1: Closure & Resolution with dynamic y-ranges
        fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(8, 7), sharex=True)
        ax1.plot(st[:, 0], st[:, 1], "o--", label="Reco $m_{t\\bar{t}}$")
        ax1.plot(st[:, 0], st[:, 2], "s-", label="Regressed $m_{t\\bar{t}}$")
        ax1.axhline(1.0, color="k", linestyle=":", linewidth=1)
        for hm in HOLDOUT_MASSES:
            ax1.axvline(hm, color="red", alpha=0.3, linestyle="--")
        ax1.set_ylabel("Median($m / m_{\\mathrm{gen}}$)")
        ax1.set_ylim(0.50, max(1.15, np.max(st[:, 1:3]) * 1.06))
        ax1.set_title(f"Category {cat}: Closure & Resolution (* = Held-Out Mass Points)")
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
        fig.savefig(f"{PLOT_DIR}/cat{cat}_closure_resolution.png", dpi=150)
        plt.close(fig)

        # Plot 2: Matched Colors & Fraction-Normalized Peak Shapes
        fig, ax = plt.subplots(figsize=(9, 5))
        demo_masses = [m for m in [800, 2000, 3000, 4500, 6000] if m in masses]
        for idx, m in enumerate(demo_masses):
            color = f"C{idx}"
            s = w1p[w1p["sample_mass"] == m]
            w_abs = np.abs(s["ttMassReg_weight"].values)
            w_norm = w_abs / np.sum(w_abs)  # unit-area fraction per bin
            bins = np.linspace(0.2 * m, 1.6 * m, 45)

            ax.hist(s["ttMassReg_recoMtt"], bins=bins, weights=w_norm,
                    histtype="step", linestyle="--", linewidth=1.3, color=color, alpha=0.75)
            ax.hist(s["regMtt"], bins=bins, weights=w_norm,
                    histtype="step", linestyle="-", linewidth=2.0, color=color, label=f"M{m}")

        # Add clean legend entries for line styles
        ax.plot([], [], color="k", linestyle="--", linewidth=1.3, label="Reco $m_{t\\bar{t}}$")
        ax.plot([], [], color="k", linestyle="-", linewidth=2.0, label="Regressed $m_{t\\bar{t}}$")
        ax.set_xlabel("$m_{t\\bar{t}}$ [GeV]")
        ax.set_ylabel("Fraction of Events / Bin")
        ax.set_title(f"Category {cat}: Narrow W1p Peak Sharpening")
        ax.legend(ncol=2)
        ax.grid(alpha=0.3)
        fig.tight_layout()
        fig.savefig(f"{PLOT_DIR}/cat{cat}_signal_peaks.png", dpi=150)
        plt.close(fig)

        # Plot 3: SM ttbar Non-Sculpting Check (50 GeV fine bins)
        tt = sub[sub["is_ttbar"] == 1]
        if len(tt) > 100:
            fig, ax = plt.subplots(figsize=(9, 5))
            bins = np.arange(300, 4550, 50)
            w_tt = np.abs(tt["ttMassReg_weight"].values)
            ax.hist(tt["ttMassReg_recoMtt"], bins=bins, weights=w_tt,
                    histtype="step", linewidth=1.5, linestyle="--", label="SM $t\\bar{{t}}$ Reco")
            ax.hist(tt["regMtt"], bins=bins, weights=w_tt,
                    histtype="step", linewidth=1.8, label="SM $t\\bar{{t}}$ Regressed")
            ax.set_yscale("log")
            ax.set_xlabel("$m_{t\\bar{t}}$ [GeV] (50 GeV bins)")
            ax.set_ylabel("Weighted Events / 50 GeV")
            ax.set_title(f"Category {cat}: Held-Out SM $t\\bar{{t}}$ Background Non-Sculpting Check")
            ax.legend()
            ax.grid(alpha=0.3)
            fig.tight_layout()
            fig.savefig(f"{PLOT_DIR}/cat{cat}_ttbar_sculpting.png", dpi=150)
            plt.close(fig)



def check_other_backgrounds():
    """Evaluate ONNX models on non-ttbar backgrounds in HISTS_DIR to verify no sculpting."""
    print(f"\n=== [Check 4] Checking Non-ttbar Backgrounds in {HISTS_DIR} ===")
    all_roots = sorted(glob.glob(os.path.join(HISTS_DIR, "2024_DY.root")))
    bkg_paths = [
        p for p in all_roots
        if "Signal_ZPrime" not in p and "ttbar2l" not in p and "Data" not in p
    ]
    if not bkg_paths:
        print("  No additional MC background files found in HISTS_DIR.")
        return

    sessions, feat_map = {}, {}
    all_needed = {"ttMassReg_category", "ttMassReg_recoMtt", "ttMassReg_weight"}
    for cat in [0, 1, 2]:
        onnx_path = f"models/ttMassReg_cat{cat}.onnx"
        feat_path = f"models/ttMassReg_cat{cat}_features.txt"
        if os.path.exists(onnx_path):
            sessions[cat] = ort.InferenceSession(onnx_path, providers=["CPUExecutionProvider"])
            with open(feat_path) as f:
                feat_map[cat] = [line.strip() for line in f if line.strip()]
            all_needed.update(feat_map[cat])

    for path in bkg_paths:
        fname = os.path.basename(path)
        with uproot.open(path) as f:
            if "ttMassRegression" not in f:
                continue
            df = f["ttMassRegression"].arrays(list(all_needed), library="pd")

        df = df[df["ttMassReg_recoMtt"] > 50.0].copy()
        if df.empty:
            continue

        df["regMtt"] = np.nan
        for cat, sess in sessions.items():
            mask = df["ttMassReg_category"] == cat
            if not mask.any():
                continue
            X = df.loc[mask, feat_map[cat]].astype(np.float32).replace(-999.0, np.nan)
            for col in X.select_dtypes(include=["bool"]).columns:
                X[col] = X[col].astype(np.float32)
            pred = sess.run(None, {"input": X.to_numpy(dtype=np.float32)})[0].ravel()
            df.loc[mask, "regMtt"] = df.loc[mask, "ttMassReg_recoMtt"].values * np.exp(pred)

        valid = df["regMtt"].notna()
        if valid.any():
            med_reco = np.median(df.loc[valid, "ttMassReg_recoMtt"])
            med_reg = np.median(df.loc[valid, "regMtt"])
            print(f"  {fname:35s} | N={valid.sum():6d} | median reco={med_reco:6.1f} -> reg={med_reg:6.1f} GeV")


if __name__ == "__main__":
    check_onnx_parity()
    analyze_signals_and_ttbar()
    check_other_backgrounds()
    print(f"\nAll plots saved under {PLOT_DIR}/")

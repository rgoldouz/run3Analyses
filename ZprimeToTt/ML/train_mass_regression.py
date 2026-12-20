import glob
import os
import re
from concurrent.futures import ProcessPoolExecutor
import numpy as np
import pandas as pd
import uproot
import lightgbm as lgb
from onnxmltools.convert import convert_lightgbm
from onnxmltools.convert.common.data_types import FloatTensorType

# ==========================================
# 1. Configuration & Unified 107-Feature List
# ==========================================
DATA_DIR = "/groups/mhildret/rgoldouz/run3Analyses/ZprimeToTt/hists"  # directory containing 2024_*.root files
TREE_NAME = "ttMassRegression"
MODEL_NAME = "ttMassReg_global"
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

# Must match MyAnalysis::evaluateRegMtt() in src/eventSelection.cc in exact order (107 features)
FEATURES = [
    # 1. Multiplicities (5)
    "ttMassReg_nAk8",
    "ttMassReg_nTopTag",
    "ttMassReg_nAk4",
    "ttMassReg_nBTag",
    "ttMassReg_nPV",

    # 2. Dilepton system (14)
    "ttMassReg_lep1Pt", "ttMassReg_lep1Eta", "ttMassReg_lep1Phi",
    "ttMassReg_lep1Iso", "ttMassReg_lep1InJet",
    "ttMassReg_lep2Pt", "ttMassReg_lep2Eta", "ttMassReg_lep2Phi",
    "ttMassReg_lep2Iso", "ttMassReg_lep2InJet",
    "ttMassReg_llM", "ttMassReg_llPt", "ttMassReg_llDr", "ttMassReg_llDphi",

    # 3. Leading 2 AK8 jets + di-AK8 geometry (16)
    "ttMassReg_ak8Jet1Pt", "ttMassReg_ak8Jet1Eta", "ttMassReg_ak8Jet1Phi", "ttMassReg_ak8Jet1Mass",
    "ttMassReg_ak8Jet1IsTop", "ttMassReg_ak8Jet1LepIdx", "ttMassReg_ak8Jet1PtlFrac",
    "ttMassReg_ak8Jet2Pt", "ttMassReg_ak8Jet2Eta", "ttMassReg_ak8Jet2Phi", "ttMassReg_ak8Jet2Mass",
    "ttMassReg_ak8Jet2IsTop", "ttMassReg_ak8Jet2LepIdx", "ttMassReg_ak8Jet2PtlFrac",
    "ttMassReg_ak8_12_dPhi", "ttMassReg_ak8_12_dEta",

    # 4. Leading 4 AK4 jets (32)
    "ttMassReg_ak4Jet1Pt", "ttMassReg_ak4Jet1Eta", "ttMassReg_ak4Jet1Phi", "ttMassReg_ak4Jet1Mass",
    "ttMassReg_ak4Jet1IsB", "ttMassReg_ak4Jet1dRL1", "ttMassReg_ak4Jet1dRL2", "ttMassReg_ak4Jet1dRAk8_1",
    "ttMassReg_ak4Jet2Pt", "ttMassReg_ak4Jet2Eta", "ttMassReg_ak4Jet2Phi", "ttMassReg_ak4Jet2Mass",
    "ttMassReg_ak4Jet2IsB", "ttMassReg_ak4Jet2dRL1", "ttMassReg_ak4Jet2dRL2", "ttMassReg_ak4Jet2dRAk8_1",
    "ttMassReg_ak4Jet3Pt", "ttMassReg_ak4Jet3Eta", "ttMassReg_ak4Jet3Phi", "ttMassReg_ak4Jet3Mass",
    "ttMassReg_ak4Jet3IsB", "ttMassReg_ak4Jet3dRL1", "ttMassReg_ak4Jet3dRL2", "ttMassReg_ak4Jet3dRAk8_1",
    "ttMassReg_ak4Jet4Pt", "ttMassReg_ak4Jet4Eta", "ttMassReg_ak4Jet4Phi", "ttMassReg_ak4Jet4Mass",
    "ttMassReg_ak4Jet4IsB", "ttMassReg_ak4Jet4dRL1", "ttMassReg_ak4Jet4dRL2", "ttMassReg_ak4Jet4dRAk8_1",

    # 5. MET & global scales (12)
    "ttMassReg_metPt", "ttMassReg_metPhi", "ttMassReg_metSig",
    "ttMassReg_metL1DPhi", "ttMassReg_metL2DPhi",
    "ttMassReg_metParL1", "ttMassReg_metParL2",
    "ttMassReg_mT_l1Met", "ttMassReg_mT_l2Met",
    "ttMassReg_HT", "ttMassReg_ST", "ttMassReg_visMetMtt",

    # 6. Kinematic reconstruction & solver outputs (28)
    "ttMassReg_recoMtt", "ttMassReg_visMtt", "ttMassReg_visPt",
    "ttMassReg_ttPt", "ttMassReg_ttRapidity", "ttMassReg_ttDy",
    "ttMassReg_ttDphi", "ttMassReg_ttDeta",
    "ttMassReg_topJet1Pt", "ttMassReg_topJet1Eta", "ttMassReg_topJet1Mass",
    "ttMassReg_topJet1PtlFrac", "ttMassReg_topJet1Drlj",
    "ttMassReg_topJet2Pt", "ttMassReg_topJet2Eta", "ttMassReg_topJet2Mass",
    "ttMassReg_topJet2PtlFrac", "ttMassReg_topJet2Drlj",
    "ttMassReg_recoTop1Pt", "ttMassReg_recoTop1Eta", "ttMassReg_recoTop1Mass",
    "ttMassReg_recoTop2Pt", "ttMassReg_recoTop2Eta", "ttMassReg_recoTop2Mass",
    "ttMassReg_nu1Pt", "ttMassReg_nu2Pt",
    "ttMassReg_chi2Total", "ttMassReg_metResMag",
]
assert len(FEATURES) == 107, f"Expected 107 features, got {len(FEATURES)}"

META_BRANCHES = [
    "ttMassReg_inRegion",
    "ttMassReg_regionId",
    "ttMassReg_genMtt",
    "ttMassReg_weight",
    "ttMassReg_event",
]
ALL_NEEDED = sorted(set(FEATURES + META_BRANCHES))


# ==========================================
# 2. Parallel ROOT Loader + Pickle Cache
# ==========================================
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor

SIGNAL_GLOB = "2024_*Sig*30p.root"  # adjust if your filenames use lowercase 'Zprime' or a different prefix


def _read_one_file(path):
    fname = os.path.basename(path)
    if fname == "2024_ttbar2l.root":
        mass_pt, width_pct, is_tt = 0, 0, 1
    else:
        m = re.search(r"M(\d+)W(\d+)p", fname, flags=re.IGNORECASE)
        if not m:
            return None
        mass_pt, width_pct, is_tt = int(m.group(1)), int(m.group(2)), 0

    with uproot.open(path, decompression_executor=ThreadPoolExecutor(max_workers=4)) as f:
        arrays = f[TREE_NAME].arrays(ALL_NEEDED, library="np")

    data = {}
    for col, arr in arrays.items():
        if col == "ttMassReg_event":
            data[col] = arr.astype(np.int64)
        elif col in ("ttMassReg_regionId", "ttMassReg_inRegion"):
            data[col] = arr.astype(np.int32)
        else:
            data[col] = arr.astype(np.float32)

    n_rows = len(data["ttMassReg_event"])
    data["sample_mass"] = np.full(n_rows, mass_pt, dtype=np.int32)
    data["sample_width"] = np.full(n_rows, width_pct, dtype=np.int32)
    data["is_ttbar"] = np.full(n_rows, is_tt, dtype=np.int8)

    print(f"  Loaded {fname}: {n_rows:,} events", flush=True)
    return pd.DataFrame(data)


def load_dataset(cache_file="models/cached_ttMassReg_global.pkl"):
    if os.path.exists(cache_file):
        print(f"Loading cached dataset from {cache_file}...", flush=True)
        full_df = pd.read_pickle(cache_file)
    else:
        sig_paths = sorted(glob.glob(os.path.join(DATA_DIR, SIGNAL_GLOB)))
        if not sig_paths:
            raise FileNotFoundError(
                f"No signal files matched {os.path.join(DATA_DIR, SIGNAL_GLOB)}. "
                "Check filenames in DATA_DIR and update SIGNAL_GLOB."
            )

        paths = list(sig_paths)
        tt_path = os.path.join(DATA_DIR, "2024_ttbar2l.root")
        if os.path.exists(tt_path):
            paths.append(tt_path)

        print(f"Reading {len(paths)} ROOT files ({len(sig_paths)} signal) using 4 workers x 4 threads...", flush=True)
        with ProcessPoolExecutor(max_workers=4) as pool:
            dfs = [df for df in pool.map(_read_one_file, paths) if df is not None]
        full_df = pd.concat(dfs, ignore_index=True)
        full_df.to_pickle(cache_file)
        print(f"Saved cache to {cache_file} ({len(full_df):,} total rows).", flush=True)

    is_holdout_sig = (full_df["is_ttbar"] == 0) & (
        (full_df["sample_width"] == 1) | (full_df["sample_mass"].isin(HOLDOUT_MASSES))
    )
    is_val_sig = (full_df["is_ttbar"] == 0) & (~is_holdout_sig) & ((full_df["ttMassReg_event"] % 7) == 0)
    is_test_tt = (full_df["is_ttbar"] == 1) & ((full_df["ttMassReg_event"] % 2) == 0)

    is_test = is_holdout_sig | is_val_sig | is_test_tt
    return full_df[~is_test].copy(), full_df[is_test].copy()


# ==========================================
# 3. Region-Balanced Flattening Weights & Target
# ==========================================
def compute_flat_gen_weights(df, n_bins=60, region_power=0.75):
    """
    Flatten the log(genMtt) spectrum within each regionId and temper cross-region
    sample counts (region_power=1.0 -> equal total weight per region; 0.0 -> raw proportions).
    """
    gen_m = df["ttMassReg_genMtt"].values
    mc_w = np.abs(df["ttMassReg_weight"].values)
    reg_ids = df["ttMassReg_regionId"].values

    log_m = np.log(np.clip(gen_m, 300.0, 12000.0))
    bins = np.linspace(log_m.min(), log_m.max(), n_bins + 1)
    bin_idx = np.clip(np.digitize(log_m, bins) - 1, 0, n_bins - 1)

    flat_w = np.zeros_like(mc_w, dtype=np.float64)
    for rid in sorted(REGION_NAMES.keys()):
        mask = reg_ids == rid
        if not np.any(mask):
            continue

        r_bins = bin_idx[mask]
        r_mc_w = mc_w[mask]
        bin_sums = np.bincount(r_bins, weights=r_mc_w, minlength=n_bins)

        # Normalize each populated mass bin within this region to unit sum
        scale = np.where(bin_sums > 0, 1.0 / np.maximum(bin_sums, 1e-12), 0.0)
        r_w = r_mc_w * scale[r_bins]

        # Re-scale region total weight by N_region^(1 - region_power)
        r_sum = r_w.sum()
        if r_sum > 0:
            target_reg_sum = (np.sum(mask) ** (1.0 - region_power))
            r_w *= target_reg_sum / r_sum

        flat_w[mask] = r_w

    pos = flat_w > 0
    if np.any(pos):
        flat_w /= np.mean(flat_w[pos])
    return np.clip(flat_w, 0.0, 20.0)


def prepare_xyw(df, features, is_train=True):
    valid = (
        df["ttMassReg_inRegion"].astype(bool)
        & (df["ttMassReg_regionId"] >= 0)
        & (df["ttMassReg_regionId"] <= 6)
        & (df["ttMassReg_genMtt"] > 100.0)
        & (df["ttMassReg_recoMtt"] > 50.0)
    )
    sub = df[valid].copy()

    X = sub[features].copy()
    for col in X.select_dtypes(include=["bool"]).columns:
        X[col] = X[col].astype(np.float32)
    X = X.astype(np.float32)
    X = X.mask(X <= -998.0, np.nan)

    y = np.log(sub["ttMassReg_genMtt"].values / sub["ttMassReg_recoMtt"].values).astype(np.float32)
    w = compute_flat_gen_weights(sub) if is_train else np.abs(sub["ttMassReg_weight"].values)
    return sub, X, y, w


# ==========================================
# 4. Train, Export to ONNX & Evaluate per Region
# ==========================================
def export_huber_lgbm_to_onnx(model, n_features, onnx_path, X_check):
    """Strip Huber parameter from booster header so onnxmltools exports TreeEnsembleRegressor."""
    model_str = model.booster_.model_to_string()
    model_str = re.sub(r"^objective=.*$", "objective=regression", model_str, flags=re.MULTILINE)
    clean_booster = lgb.Booster(model_str=model_str)

    assert np.allclose(model.predict(X_check), clean_booster.predict(X_check), atol=1e-5)

    onnx_model = convert_lightgbm(
        clean_booster,
        initial_types=[("input", FloatTensorType([None, n_features]))],
        target_opset=15,
    )
    with open(onnx_path, "wb") as f:
        f.write(onnx_model.SerializeToString())


def print_resolution_summary(df, label):
    w1p = df[df["sample_width"] == 1]
    if len(w1p) == 0:
        return
    r_reco = w1p["ttMassReg_recoMtt"] / w1p["ttMassReg_genMtt"]
    r_reg = w1p["regMtt"] / w1p["ttMassReg_genMtt"]
    iqr_reco = (np.percentile(r_reco, 84) - np.percentile(r_reco, 16)) / (2.0 * np.median(r_reco))
    iqr_reg = (np.percentile(r_reg, 84) - np.percentile(r_reg, 16)) / (2.0 * np.median(r_reg))
    print(f"  [{label:10s}] N={len(w1p):7d} | W1p 68%-width: reco={iqr_reco:.3f} -> reg={iqr_reg:.3f}", flush=True)


def main():
    os.makedirs("models", exist_ok=True)
    train_df, test_df = load_dataset()

    _, X_tr, y_tr, w_tr = prepare_xyw(train_df, FEATURES, is_train=True)
    sub_te, X_te, y_te, w_te = prepare_xyw(test_df, FEATURES, is_train=False)

    print(f"\n--- Training Unified Global Model ({len(X_tr)} train, {len(X_te)} test, {len(FEATURES)} features) ---", flush=True)
    for rid, rname in REGION_NAMES.items():
        n_tr_r = int((train_df["ttMassReg_regionId"] == rid).sum())
        n_te_r = int((sub_te["ttMassReg_regionId"] == rid).sum())
        print(f"  regionId={rid} ({rname}): train={n_tr_r}, test={n_te_r}", flush=True)

    model = lgb.LGBMRegressor(
        objective="huber",
        alpha=0.15,
        n_estimators=3000,
        learning_rate=0.04,
        num_leaves=63,
        min_child_samples=100,
        subsample=0.8,
        subsample_freq=1,
        colsample_bytree=0.8,
        reg_alpha=1.0,
        reg_lambda=5.0,
        n_jobs=8,
        random_state=42,
    )

    model.fit(
        X_tr, y_tr,
        sample_weight=w_tr,
        eval_set=[(X_te, y_te)],
        eval_sample_weight=[w_te],
        callbacks=[
            lgb.early_stopping(stopping_rounds=50, verbose=False),
            lgb.log_evaluation(period=250),
        ],
    )

    model.booster_.save_model(f"models/{MODEL_NAME}.txt")

    onnx_path = f"models/{MODEL_NAME}.onnx"
    export_huber_lgbm_to_onnx(model, len(FEATURES), onnx_path, X_te.iloc[:100])
    with open(f"models/{MODEL_NAME}_features.txt", "w") as f:
        f.write("\n".join(FEATURES) + "\n")

    pred_log_ratio = model.predict(X_te)
    sub_te["regMtt"] = sub_te["ttMassReg_recoMtt"] * np.exp(pred_log_ratio)

    eval_out = sub_te[[
        "ttMassReg_regionId", "sample_mass", "sample_width", "is_ttbar",
        "ttMassReg_weight", "ttMassReg_genMtt", "ttMassReg_recoMtt", "regMtt",
    ]]
    eval_out.to_pickle("models/test_eval.pkl")

    print(f"\nDone! Best iter: {model.best_iteration_} | Exported {onnx_path}", flush=True)
    print_resolution_summary(sub_te, "ALL_REGIONS")
    for rid, rname in REGION_NAMES.items():
        print_resolution_summary(sub_te[sub_te["ttMassReg_regionId"] == rid], f"{rid}:{rname}")


if __name__ == "__main__":
    main()

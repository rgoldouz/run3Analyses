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
# 1. Configuration & Feature Lists
# ==========================================
DATA_DIR = "/groups/mhildret/rgoldouz/run3Analyses/ZprimeToTt/hists"  # <-- set to the directory containing your 2024_*.root files
TREE_NAME = "ttMassRegression"
HOLDOUT_MASSES = {2000, 4500}

COMMON_FEATURES = [
    "ttMassReg_lep1Pt", "ttMassReg_lep1Eta", "ttMassReg_lep1InJet",
    "ttMassReg_lep2Pt", "ttMassReg_lep2Eta", "ttMassReg_lep2InJet",
    "ttMassReg_llDr",
    "ttMassReg_topJet1Pt", "ttMassReg_topJet1Eta", "ttMassReg_topJet1Mass",
    "ttMassReg_topJet1PtlFrac", "ttMassReg_topJet1Drlj",
    "ttMassReg_topJet2Pt", "ttMassReg_topJet2Eta", "ttMassReg_topJet2Mass",
    "ttMassReg_topJet2PtlFrac", "ttMassReg_topJet2Drlj",
    "ttMassReg_ttDphi", "ttMassReg_ttDeta",
    "ttMassReg_recoTop1Pt", "ttMassReg_recoTop1Eta", "ttMassReg_recoTop1Mass",
    "ttMassReg_recoTop2Pt", "ttMassReg_recoTop2Eta", "ttMassReg_recoTop2Mass",
    "ttMassReg_ttPt", "ttMassReg_ttRapidity", "ttMassReg_ttDy",
    "ttMassReg_metPt", "ttMassReg_metSig",
    "ttMassReg_metTopJet1DPhi", "ttMassReg_metTopJet2DPhi",
    "ttMassReg_metL1DPhi", "ttMassReg_metL2DPhi",
    "ttMassReg_metParL1", "ttMassReg_metParL2",
    "ttMassReg_HT", "ttMassReg_ST",
    "ttMassReg_visMtt", "ttMassReg_visPt", "ttMassReg_visMetMtt",
    "ttMassReg_mT_l1Met", "ttMassReg_mT_l2Met", "ttMassReg_nPV",
    "ttMassReg_nAk4",
    "ttMassReg_ak4Jet1Pt", "ttMassReg_ak4Jet1Eta", "ttMassReg_ak4Jet1Mass",
    "ttMassReg_ak4Jet1Isb", 
    "ttMassReg_ak4Jet2Pt", "ttMassReg_ak4Jet2Eta", "ttMassReg_ak4Jet2Mass",
    "ttMassReg_ak4Jet2Isb", 
    "ttMassReg_ak4Jet3Pt", "ttMassReg_ak4Jet3Eta", "ttMassReg_ak4Jet3Mass",
    "ttMassReg_ak4Jet3Isb", 
    "ttMassReg_recoMtt",
]

SOLVER_FEATURES = [
    "ttMassReg_nu1Pt", "ttMassReg_nu2Pt", "ttMassReg_nu1X", "ttMassReg_nu2X",
    "ttMassReg_nu1XOverJetP", "ttMassReg_nu2XOverJetP",
    "ttMassReg_nu1XOverLepP", "ttMassReg_nu2XOverLepP",
    "ttMassReg_solverOK", "ttMassReg_solverAtEdge",
    "ttMassReg_chi2Total", "ttMassReg_chi2M1", "ttMassReg_chi2M2",
    "ttMassReg_chi2Met", "ttMassReg_chi2Reg",
    "ttMassReg_solverLambda", "ttMassReg_metResX", "ttMassReg_metResY", "ttMassReg_metResMag",
]

CAT0_PAIRING_FEATURES = [
    "ttMassReg_mL1B1", "ttMassReg_mL1B2", "ttMassReg_mL2B1", "ttMassReg_mL2B2",
    "ttMassReg_dRL1B1", "ttMassReg_dRL1B2", "ttMassReg_dRL2B1", "ttMassReg_dRL2B2",
]

FEATURES_BY_CAT = {
    0: COMMON_FEATURES + CAT0_PAIRING_FEATURES,
    1: COMMON_FEATURES + SOLVER_FEATURES,
    2: COMMON_FEATURES + SOLVER_FEATURES,
}

META_BRANCHES = ["ttMassReg_category", "ttMassReg_genMtt", "ttMassReg_weight", "ttMassReg_event"]
ALL_NEEDED = sorted(set(COMMON_FEATURES + SOLVER_FEATURES + CAT0_PAIRING_FEATURES + META_BRANCHES))


# ==========================================
# 2. Parallel ROOT Loader + Pickle Cache
# ==========================================
def _read_one_file(path):
    fname = os.path.basename(path)
    if fname == "2024_ttbar2l.root":
        mass_pt, width_pct, is_tt = 0, 0, 1
    else:
        m = re.search(r"M(\d+)W(\d+)p", fname)
        if not m:
            return None
        mass_pt, width_pct, is_tt = int(m.group(1)), int(m.group(2)), 0

    with uproot.open(path) as f:
        df = f[TREE_NAME].arrays(ALL_NEEDED, library="pd")

    df["sample_mass"] = mass_pt
    df["sample_width"] = width_pct
    df["is_ttbar"] = is_tt
    return df


def load_dataset(cache_file="models/cached_ttMassReg.pkl"):
    if os.path.exists(cache_file):
        print(f"Loading cached dataset from {cache_file}...", flush=True)
        full_df = pd.read_pickle(cache_file)
    else:
        paths = sorted(glob.glob(os.path.join(DATA_DIR, "2024_Signal_ZPrimeToTTM*.root")))
        tt_path = os.path.join(DATA_DIR, "2024_ttbar2l.root")
        if os.path.exists(tt_path):
            paths.append(tt_path)

        print(f"Reading {len(paths)} ROOT files using 8 workers...", flush=True)
        with ProcessPoolExecutor(max_workers=8) as pool:
            dfs = [df for df in pool.map(_read_one_file, paths) if df is not None]
        full_df = pd.concat(dfs, ignore_index=True)
        full_df.to_pickle(cache_file)
        print(f"Saved cache to {cache_file} ({len(full_df)} total rows).", flush=True)

    is_holdout_sig = (full_df["is_ttbar"] == 0) & (
        (full_df["sample_width"] == 1) | (full_df["sample_mass"].isin(HOLDOUT_MASSES))
    )
    is_val_sig = (full_df["is_ttbar"] == 0) & (~is_holdout_sig) & ((full_df["ttMassReg_event"] % 7) == 0)
    is_test_tt = (full_df["is_ttbar"] == 1) & ((full_df["ttMassReg_event"] % 2) == 0)

    is_test = is_holdout_sig | is_val_sig | is_test_tt
    return full_df[~is_test].copy(), full_df[is_test].copy()


# ==========================================
# 3. Flattening Weights & Target Definition
# ==========================================
def compute_flat_gen_weights(df, n_bins=60):
    gen_m = df["ttMassReg_genMtt"].values
    mc_w = np.abs(df["ttMassReg_weight"].values)

    log_m = np.log(np.clip(gen_m, 300.0, 12000.0))
    bins = np.linspace(log_m.min(), log_m.max(), n_bins + 1)
    bin_idx = np.clip(np.digitize(log_m, bins) - 1, 0, n_bins - 1)

    bin_sums = np.bincount(bin_idx, weights=mc_w, minlength=n_bins)
    scale = np.where(bin_sums > 0, 1.0 / np.maximum(bin_sums, 1e-12), 0.0)
    flat_w = mc_w * scale[bin_idx]
    flat_w /= np.mean(flat_w[flat_w > 0])
    return np.clip(flat_w, 0.0, 20.0)


def prepare_xyw(df, features, is_train=True):
    valid = (df["ttMassReg_genMtt"] > 100.0) & (df["ttMassReg_recoMtt"] > 50.0)
    sub = df[valid].copy()

    X = sub[features].astype(np.float32).replace(-999.0, np.nan)
    for col in X.select_dtypes(include=["bool"]).columns:
        X[col] = X[col].astype(np.float32)

    y = np.log(sub["ttMassReg_genMtt"].values / sub["ttMassReg_recoMtt"].values).astype(np.float32)
    w = compute_flat_gen_weights(sub) if is_train else np.abs(sub["ttMassReg_weight"].values)
    return sub, X, y, w


# ==========================================
# 4. Train, Export to ONNX & Save Validation Set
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


def main():
    os.makedirs("models", exist_ok=True)
    train_df, test_df = load_dataset()
    eval_dfs = []

    for cat in [0, 1, 2]:
        features = FEATURES_BY_CAT[cat]
        tr_cat = train_df[train_df["ttMassReg_category"] == cat]
        te_cat = test_df[test_df["ttMassReg_category"] == cat]

        if len(tr_cat) < 500:
            print(f"[Cat {cat}] Skipping (only {len(tr_cat)} training events)", flush=True)
            continue

        print(f"\n--- Training Category {cat} ({len(tr_cat)} train, {len(te_cat)} test) ---", flush=True)
        _, X_tr, y_tr, w_tr = prepare_xyw(tr_cat, features, is_train=True)
        sub_te, X_te, y_te, w_te = prepare_xyw(te_cat, features, is_train=False)

        model = lgb.LGBMRegressor(
            objective="huber",
            alpha=0.15,
            n_estimators=2000,
            learning_rate=0.04,
            num_leaves=31,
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

        model.booster_.save_model(f"models/ttMassReg_cat{cat}.txt")

        onnx_path = f"models/ttMassReg_cat{cat}.onnx"
        export_huber_lgbm_to_onnx(model, len(features), onnx_path, X_te.iloc[:100])
        with open(f"models/ttMassReg_cat{cat}_features.txt", "w") as f:
            f.write("\n".join(features) + "\n")

        pred_log_ratio = model.predict(X_te)
        sub_te["regMtt"] = sub_te["ttMassReg_recoMtt"] * np.exp(pred_log_ratio)
        eval_dfs.append(
            sub_te[["ttMassReg_category", "sample_mass", "sample_width", "is_ttbar",
                    "ttMassReg_weight", "ttMassReg_genMtt", "ttMassReg_recoMtt", "regMtt"]]
        )

        w1p = sub_te[sub_te["sample_width"] == 1]
        r_reco = w1p["ttMassReg_recoMtt"] / w1p["ttMassReg_genMtt"]
        r_reg = w1p["regMtt"] / w1p["ttMassReg_genMtt"]
        iqr_reco = (np.percentile(r_reco, 84) - np.percentile(r_reco, 16)) / (2.0 * np.median(r_reco))
        iqr_reg = (np.percentile(r_reg, 84) - np.percentile(r_reg, 16)) / (2.0 * np.median(r_reg))
        print(f"[Cat {cat}] Done! Best iter: {model.best_iteration_} | "
              f"W1p 68%-width: reco={iqr_reco:.3f} -> reg={iqr_reg:.3f}", flush=True)

    if eval_dfs:
        pd.concat(eval_dfs, ignore_index=True).to_pickle("models/test_eval.pkl")
        print("\nSaved validation predictions to models/test_eval.pkl", flush=True)


if __name__ == "__main__":
    main()

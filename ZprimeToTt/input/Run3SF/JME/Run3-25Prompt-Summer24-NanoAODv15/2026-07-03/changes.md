## Changes: 2026-07-03 (Fix Regrouped Uncertainty tag name)

Merge Request: [!2](https://gitlab.cern.ch/cms-analysis-corrections/JME/Run3-25Prompt-Summer24-NanoAODv15/-/merge_requests/2)

This MR introduces the `Summer24Prompt25_V1` JEC tag specifically intended for user analyses that combine 2025 data with the Summer24 MC, as currently recommended.

**Note:** This MR does not introduce any new JERC payloads. It simply rearranges and consolidates previous recommendations under this new unified tag into a single JSON file.

- `Summer24Prompt25_V1_MC` JECs:
    - Cloned from `Summer24Prompt24_V3_MC`
    - Contains Summer24 MC-truth JECs
- `Summer24Prompt25_V1_DATA` JECs:
    - Cloned from `Winter25Prompt25_V3_DATA`
    - Contains MC-truth JECs derived with 2025-like conditions (using POG Winter25 MC) + L2L3Residuals derived by comparing 2025 data against the Summer24 MC
- `Summer24Prompt25_RunCDEFG_V1` JVM:
    - Cloned from previously used `Winter25Prompt25_RunCDEFG_V1`
- JetID:
    - Cloned from [Run3-24CDEReprocessingFGHIPrompt-Summer24-NanoAODv15](https://gitlab.cern.ch/cms-analysis-corrections/JME/Run3-24CDEReprocessingFGHIPrompt-Summer24-NanoAODv15/-/blob/latest/jetid.json.gz?ref_type=heads)

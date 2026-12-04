## Changes: 2026-07-14 (\[Summer24Prompt24\] Update JEC version to V4 and JER version to JRV2)

Merge Request: [!3](https://gitlab.cern.ch/cms-analysis-corrections/JME/Run3-24CDEReprocessingFGHIPrompt-Summer24-NanoAODv15/-/merge_requests/3)

In this MR, the JEC and JER versions within the `jet_jerc.json.gz` and `fatJet_jerc.json.gz` files are updated to

- JEC: `Summer24Prompt24_V4_MC`, `Summer24Prompt24_V4_DATA`
- JER: `Summer24Prompt24_JRV2_MC`

These updates introduce improvements to both the residual corrections (`L2L3Residual`) and the JER scale factors (SFs). Notably, the residual corrections are now derived as a function of $\eta$ instead of $|\eta|$ to better account for observed detector asymmetries.

Corresponds to [JECDatabase PR #228](https://github.com/cms-jet/JECDatabase/pull/228) and [JRDatabase PR #31](https://github.com/cms-jet/JRDatabase/pull/31).

## Changes: 2026-06-09 (Split JER SF nom and up/down tags)

Merge Request: [!2](https://gitlab.cern.ch/cms-analysis-corrections/JME/Run2-2016postVFP-UL-NanoAODv9/-/merge_requests/2)

In this MR, we have reorganised tags for JER:

- Split JER nominal and up/down SF tags
- Homogeneous content (formula and arguments) for all years
- fixed nan for few JEC Unc 

More details are available in [JRDatabase MR-30](https://github.com/cms-jet/JRDatabase/pull/30).


## Changes: 2026-04-22 ([Summer19UL16_V7][NanoAODv9] Update JERC JSON format with Run-Dependent Residuals for DATA (L1FastJet, L2L3Residual))

Merge Request: [!1](https://gitlab.cern.ch/cms-analysis-corrections/JME/Run2-2016postVFP-UL-NanoAODv9/-/merge_requests/1)

In this MR, we update the JERC JSON format to include run-dependent residuals for DATA (L1FastJet, L2L3Residual).

This change homogenizes the JSON structure across Run 2 and Run 3, making the interface simpler and easier. For DATA, the L2L3Residual and L1FastJet JECs vary across eras; therefore, they now require the `run` number as an input variable. This allows the appropriate correction to be selected automatically for each era.

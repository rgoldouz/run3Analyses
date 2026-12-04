## Changes: 2026-06-05 (Split JER SF nom and up/down tags, fixed nan for JES Unc)

Merge Request: [!2](https://gitlab.cern.ch/cms-analysis-corrections/JME/Run2-2016postVFP-UL-NanoAODv15/-/merge_requests/2)

In this MR, we have reorganised tags for JER:

- Split JER nominal and up/down SF tags
- Homogeneous content (formula and arguments) for all years

More details are available in [JRDatabase MR-30](https://github.com/cms-jet/JRDatabase/pull/30).

There are a few minor updates on the JES side as well:

- Some Unc had null for 2016Pre and 2016Post, replaced them with 0.0

cc: @izisopou, @anmalara, @nbinnorj

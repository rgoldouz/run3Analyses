## Changes: 2026-06-04 (Split JER SF nom and up/down tags)

Merge Request: [!2](https://gitlab.cern.ch/cms-analysis-corrections/JME/Run2-2018-UL-NanoAODv15/-/merge_requests/2)

In this MR, we have reorganised tags for JER:

- Split JER nominal and up/down SF tags
- Homogeneous content (formula and arguments) for all years

More details are available in [JRDatabase MR-30](https://github.com/cms-jet/JRDatabase/pull/30).



## Changes: 2026-04-13 ([Summer20UL18NanoV15_V1] Add V1 recommendation for UL Run2 PUPPI JECs (NanoAODv15))

Merge Request: [!1](https://gitlab.cern.ch/cms-analysis-corrections/JME/Run2-2018-UL-NanoAODv15/-/merge_requests/1)

In this MR, we add the AK4 and AK8 `jerc.json` files containing the V1 recommendation for UL Run2 PUPPI jets in NanoAODv15 datasets --> `Summer20UL18NanoV15_V1_MC` and `Summer20UL18NanoV15_V1_DATA`.

- We have used dedicated MC-truth JECs for `AK4PFPuppi` and `AK8PFPuppi` jets, derived from Summer20 MiniAODv2 UL MC datasets.
    - MC-truth JECs (`L2Relative`) presented in [JERC, 30 Mar. 2022](https://indico.cern.ch/event/1145302/#3-mc-truth-for-puppi-with-summ)
    - Closure of MC-truth JECs on NanoAODv15: [JME Hackathon, 22 Jan. 2026](https://indico.cern.ch/event/1616654/#52-jerc-mc-truth-jecs-for-run)

- The residual JECs (`L2L3Residual`) are cloned from the `Summer19UL18_V5` `AK4PFchs` files.
    - Extensive validation studies presented in: [JME, 10 Feb. 2026](https://indico.cern.ch/event/1641553/#8-validation-of-ak4-puppi-jecs), [JERC, 03 Mar. 2026](https://indico.cern.ch/event/1657604/#3-update-on-validation-of-ak4), and [JME, 16 Mar. 2026](https://cms-talk.web.cern.ch/t/using-jet-map-veto-in-analysis-without-jets-or-met/140517/4)
    - We adopt here a run-dependent format of the `L2L3Residual` files, same as in Run3.

- JES uncertainties are cloned from the `Summer19UL18_V5` `AK4PFchs` files, which in turn were cloned from EOY uncertainties.

- JER files are cloned from the `Summer19UL18_JRV2_MC` tag.

- Note: The jet veto map (JVM) recommendation remains the same as before. Therefore, the corresponding `jetvetomaps.json.gz` file is copied from [Run2-2018-UL-NanoAODv9](https://gitlab.cern.ch/cms-analysis-corrections/JME/Run2-2018-UL-NanoAODv9).

Corresponding PR in JECDatabase: [#221](https://github.com/cms-jet/JECDatabase/pull/221)


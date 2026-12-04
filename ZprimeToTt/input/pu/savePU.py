import ROOT

ROOT.gROOT.SetBatch(ROOT.kTRUE)
ROOT.gROOT.ProcessLine("gErrorIgnoreLevel = 1;")
ROOT.TH1.AddDirectory(ROOT.kFALSE)
ROOT.gStyle.SetOptStat(0)

# ============================================================
# Input
# ============================================================
data_file = ROOT.TFile.Open("MyDataPileupHistogram_2024_75300.root")
h_data_orig = data_file.Get("pileup")

if not h_data_orig:
    raise RuntimeError(
        "Could not find histogram 'pileup' in MyDataPileupHistogram_2024_75300.root"
    )

# Clone so we don't modify the file histogram
h_data = h_data_orig.Clone("h_data")
h_data.SetDirectory(0)
data_file.Close()


# ============================================================
# MC pileup distribution
# ============================================================
mc_pu = [
    1.0599126204703409e-05, 3.951260716440464e-05, 5.582896642311492e-05, 6.453438928373494e-05, 7.94442211109479e-05,
    7.937281404906837e-05, 8.907245068638336e-05, 9.415642420373598e-05, 9.502623228017968e-05, 9.199478729752352e-05,
    0.00013938048564508576, 0.00017010543636561607, 0.0001134056824651737, 0.00014296639146898143, 0.0002581456179543262,
    0.0005678611952417843, 0.0008332593678487858, 0.0009099520114358141, 0.0009172050801512289, 0.0009505506810280174,
    0.0010644229070947433, 0.001339110596250398, 0.0018834003581107888, 0.0029865186505389474, 0.004897011268804792,
    0.007488712649153006, 0.010316155472531027, 0.01280202341832599, 0.014747096050878332, 0.016326943326136174,
    0.017545204330173675, 0.018522496650041513, 0.019313535713508023, 0.01993990862588472, 0.020383348878016044,
    0.020721612374020128, 0.02102766065973508, 0.02150180376692927, 0.022073985047278605, 0.0226770721698269,
    0.023284487595937403, 0.02396015609623849, 0.024817192902298803, 0.026070521311442062, 0.02789493736924733,
    0.03041415774056745, 0.03431433930850965, 0.03926963065106093, 0.04413912495173111, 0.0482701694536395,
    0.051618664470990054, 0.05375451405860295, 0.052590289193478454, 0.049365338159627375, 0.04486833402546383,
    0.03819745898668014, 0.030826335590683835, 0.023458382461983215, 0.017085594960378436, 0.01195868965716555,
    0.0078471509432766, 0.005033866678064158, 0.0031381464673017096, 0.001932392575354725, 0.0012357872700131897,
    0.0007126320704765079, 0.0003612978990027777, 0.000182623168268646, 8.818852384472863e-05, 3.151355162852159e-05,
    1.0187289280910454e-05, 4.7968992292803826e-06, 1.8577163576511699e-06, 5.729305524684033e-07, 2.602401818463374e-07,
    0.0, 0.0, 0.0, 0.0, 0.0,
    0.0, 0.0, 0.0, 0.0, 9.949892938900103e-09,
    0.0, 0.0, 0.0, 0.0, 0.0,
    0.0, 0.0, 0.0, 0.0, 0.0,
    0.0, 0.0, 0.0, 0.0, 0.0
]

mc_pu_ext = [
    0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
    0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
    0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.12256344316043376, 0.12676315621117115,
    0.12579282863566849, 0.11954730144057775, 0.10870039845646493, 0.09458937558067051, 0.07881941250408198,
    0.06297388667752914, 0.048358495016897485, 0.03577339508707011, 0.025564923045438285, 0.017703136561970104,
    0.011916765634275664, 0.007822713943001415, 0.005023346586180434, 0.003164626500245302, 0.0019609980859019624,
    0.001197959009206448, 0.0007228516479997502, 0.0004315079230050516, 0.00025516972277959645, 0.00014963844569730833,
    8.710324797470473e-05, 5.036844842034251e-05, 2.895610546885033e-05, 1.6560783363163227e-05, 9.428949106294511e-06,
    5.3474865675413075e-06, 3.022590914277658e-06, 1.7035964390897003e-06, 9.578632095231036e-07, 5.374864472039026e-07,
    3.011203453857521e-07, 1.6851276620438812e-07, 9.425907795339588e-08, 5.274691315982996e-08, 2.9566002640787087e-08,
    1.6627938241167884e-08, 9.40313164203987e-09, 5.360763310460135e-09, 3.0899921852652075e-09, 1.8059890850702527e-09,
    1.072902096767092e-09
]

nPu = []
resPu = []

# Normalize MC
mc_sum = sum(mc_pu)
mc_pu = [x / mc_sum for x in mc_pu]
npu = len(mc_pu)

# Normalize Extension MC
mc_ext_sum = sum(mc_pu_ext)
if mc_ext_sum > 0:
    mc_pu_ext_norm = [x / mc_ext_sum for x in mc_pu_ext]
else:
    mc_pu_ext_norm = mc_pu_ext
npu_ext = len(mc_pu_ext_norm)


# ============================================================
# Normalize DATA
# ============================================================
data_integral = h_data.Integral()
if data_integral <= 0:
    raise RuntimeError("Data histogram has zero integral.")

h_data.Scale(1.0 / data_integral)


# ============================================================
# MC histograms (Standard and Extension)
# ============================================================
h_mc = ROOT.TH1F("h_mc", "MC Pileup", npu, 0, npu)
for i, prob in enumerate(mc_pu):
    h_mc.SetBinContent(i + 1, prob)

h_mc_ext = ROOT.TH1F("h_mc_ext", "MC Pileup Extension", npu_ext, 0.0, npu_ext)
for i, prob in enumerate(mc_pu_ext_norm):
    h_mc_ext.SetBinContent(i + 1, prob)


# ============================================================
# Calculate Data / MC PU weights
# ============================================================
h_ratio = h_data.Clone("h_ratio")
h_ratio.Reset()

for i in range(1, npu + 1):
    data_value = h_data.GetBinContent(i)
    mc_value = h_mc.GetBinContent(i)

    ratio = data_value / mc_value if mc_value > 0 else 0.0
    h_ratio.SetBinContent(i, ratio)


# ============================================================
# Print PU weights
# ============================================================
print()
print("==============================================")
print(" PU reweighting factors: Data / MC")
print("==============================================")
print(f"{'PU':>5} {'Data':>15} {'MC':>15} {'Weight':>15}")
print("----------------------------------------------")

for i in range(1, npu + 1):
    data_value = h_data.GetBinContent(i)
    mc_value = h_mc.GetBinContent(i)
    weight = h_ratio.GetBinContent(i)
    integral = h_mc.Integral(i, 100)
    integral_data = h_data.Integral(i, 100)
    nPu.append(i - 1)

    if weight > 2 or weight == 0:
        resPu.append(data_value)
    else:
        resPu.append(0.0)

    if data_value != 0 or mc_value != 0:
        print(
            f"{i-1:5d} "
            f"{data_value:15.6e} "
            f"{mc_value:15.6e} "
            f"{weight:15.6f} "
            f"{integral:15.6e} "
            f"{integral_data:15.6e}"
        )


# ============================================================
# ROOT Canvas and Style
# ============================================================
canvas = ROOT.TCanvas("canvas", "Pileup Data vs MC", 900, 900)

pad1 = ROOT.TPad("pad1", "pad1", 0.0, 0.30, 1.0, 1.0)
pad1.SetBottomMargin(0.02)
pad1.SetLeftMargin(0.12)
pad1.SetRightMargin(0.05)
pad1.Draw()
pad1.cd()

h_data.SetTitle("")
h_data.GetXaxis().SetLabelSize(0)
h_data.GetXaxis().SetTitleSize(0)
h_data.GetYaxis().SetTitle("Normalized probability")
h_data.GetYaxis().SetTitleSize(0.055)
h_data.GetYaxis().SetTitleOffset(1.0)
h_data.GetYaxis().SetLabelSize(0.045)
h_data.SetMarkerStyle(20)
h_data.SetMarkerSize(0.7)
h_data.SetLineWidth(2)

h_mc.SetLineWidth(3)
h_mc.SetLineStyle(2)

h_data.GetXaxis().SetRangeUser(0, 100)
h_mc.GetXaxis().SetRangeUser(0, 100)

maximum = max(h_data.GetMaximum(), h_mc.GetMaximum())
h_data.SetMaximum(1.20 * maximum)

h_data.Draw("E1")
h_mc.Draw("HIST SAME")

legend = ROOT.TLegend(0.65, 0.72, 0.88, 0.88)
legend.SetBorderSize(0)
legend.SetFillStyle(0)
legend.AddEntry(h_data, "Data", "lep")
legend.AddEntry(h_mc, "MC", "l")
legend.Draw()

canvas.cd()

pad2 = ROOT.TPad("pad2", "pad2", 0.0, 0.0, 1.0, 0.30)
pad2.SetTopMargin(0.02)
pad2.SetBottomMargin(0.30)
pad2.SetLeftMargin(0.12)
pad2.SetRightMargin(0.05)
pad2.Draw()
pad2.cd()

h_ratio.SetTitle("")
h_ratio.GetXaxis().SetTitle("Number of pileup interactions")
h_ratio.GetXaxis().SetTitleSize(0.11)
h_ratio.GetXaxis().SetTitleOffset(1.0)
h_ratio.GetXaxis().SetLabelSize(0.09)

h_ratio.GetYaxis().SetTitle("Data / MC")
h_ratio.GetYaxis().SetTitleSize(0.10)
h_ratio.GetYaxis().SetTitleOffset(0.45)
h_ratio.GetYaxis().SetLabelSize(0.08)

h_ratio.GetXaxis().SetRangeUser(0, 100)
h_ratio.SetMarkerStyle(20)
h_ratio.SetMarkerSize(0.65)
h_ratio.SetLineWidth(2)
h_ratio.SetMinimum(0.0)
h_ratio.SetMaximum(20.0)

h_ratio.Draw("E1")

line = ROOT.TLine(0, 1.0, 80, 1.0)
line.SetLineStyle(2)
line.SetLineWidth(2)
line.Draw("SAME")

# ============================================================
# Save Plots and ROOT File
# ============================================================
canvas.cd()
canvas.SaveAs("pileup_data_vs_mc_ratio.pdf")
canvas.SaveAs("pileup_data_vs_mc_ratio.png")

out_root_file = ROOT.TFile.Open("pileup_output.root", "RECREATE")
out_root_file.cd()

h_data.Write("h_data")
h_mc.Write("h_mc")
h_mc_ext.Write("h_mc_ext")

out_root_file.Close()
print("\nHistograms successfully saved to 'pileup_output.root'.")

total_sum = sum(resPu)
if total_sum > 0:
    normalized_data = [x / total_sum for x in resPu]
    print(normalized_data)
    print(sum(normalized_data))

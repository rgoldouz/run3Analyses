import math
import gc
import sys
import ROOT
import numpy as np
import copy
import os
ROOT.gROOT.SetBatch(ROOT.kTRUE)
ROOT.gROOT.ProcessLine("gErrorIgnoreLevel = 1;")
ROOT.TH1.AddDirectory(ROOT.kFALSE)
ROOT.gStyle.SetOptStat(0)
import array
from ROOT import TColor
from ROOT import TGaxis
from ROOT import THStack
import gc
from copy import deepcopy
TGaxis.SetMaxDigits(2)

#year=['2016preVFP', '2016postVFP', '2017','2018']
year=['2024']
regions=["All", "AllLepIso","2b0j","1b0j","1j0t","1j1t","2j0t","2j1t","2j2t"]
regionsName=["All", "AllLepIso","2b0j","1b0j","1j0t","1j1t","2j0t","2j1t","2j2t"]
channels=["2l_eeInZ", "2l_mmInZ", "2l_eeOutZ", "2l_mmOutZ", "2l_em"]
channelsFake=["2lssEE_LF", "2lssEE_FF", "2lssEM_LF", "2lssEM_FF","2lssMM_LF", "2lssMM_FF", "3lonZ_LLF", "3lonZ_LFF","3lonZ_FFF","3loffZhigh_LLF", "3loffZhigh_LFF","3loffZhigh_FFF", "3loffZlow_LLF", "3loffZlow_LFF","3loffZlow_FFF"]

variables_dict = {
    "lep1Pt": "p_{T}(leading lepton)",
    "lep1Eta": "#eta(leading lepton)",
    "lep1Phi": "#Phi(leading lepton)",
    "lep2Pt": "p_{T}(sub-leading lepton)",
    "lep2Eta": "#eta(sub-leading lepton)",
    "lep2Phi": "#Phi(sub-leading lepton)",
    "llM": "M(ll)",
    "llPt": "p_{T}(ll)",
    "llDr": "#Delta R(ll)",
    "llDphi": "#Delta #Phi(ll)",
    "jet1Pt": "p_{T}(leading Ak8 jet)",
    "jet1Eta": "#eta(leading Ak8 jet)",
    "jet1Phi": "#Phi(leading Ak8 jet)",
    "njet": "Number of AK4 jets",
    "nbjet": "Number of b-tagged jets",
    "njet08": "Number of AK8 jets",
    "Met": "MET",
    "MetPhi": "#Phi(MET)",
    "nVtx": "Number of vertices",
    "llMZw": "M(ll) [Z window]",
    "t1MuonPt": "p_{T}(top jet candidate with muon)",            
    "t1MuonEta": "#eta(top jet candidate with muon)",            
    "t1MuonMass": "M(top jet candidate with muon)",           
    "t1MuonPtlOptJ": "p_{T}(l) / p_{T}(top jet candidate with muon)",        
    "t1MuonProb": "BDT output (top jet candidatewith muon)",           
    "t1MuonMuEF": "Muon energy fraction (top jet candidatewith muon)",           
    "t1MuonDxy":"Muon dxy (top jet candidatewith muon)",
    "t1MuonDz":"Muon dz (top jet candidatewith muon)",
    "t1ElePt": "p_{T}(top jet candidate with electron)",              
    "t1EleEta": "#eta(top jet candidate  with electron)",             
    "t1EleMass": "M(top jet candidate with electron)",            
    "t1ElePtlOptJ": "p_{T}(l) / p_{T}(top jet candidate  with electron)",         
    "t1EleProb": "BDT output (top jet candidate  with electron)",            
    "t1EleChEmEF": "ChEmEF fraction (top jet candidate  with electron)",          
    "ttM": "M(tt)",
    "ttM_reg": "M(tt)[Regressed]",
    "ttDY":"Dy(tt)",
    "t1llMZw": "M(ll) [Z window] (for top jet candidate)",
    "jetSumPt": "Ak8 sum PT",
    "ST":"ST",
    "nVtxBeforePur": "Number of vertices before PU selection",
    "nVtxGoodBeforePur": "Number of good vertices before PU selection",
    "RhoFixedGridRhoFastjetAllBeforePur": "Rho_fixedGridRhoFastjetAll before PU selection",
    "nVtxGood": "Number of good vertices",
    "RhoFixedGridRhoFastjetAll": "Rho_fixedGridRhoFastjetAll",
    "ntTagjet08": "Number of top-tagged AK8 jets"
}

HistAddress = '/groups/mhildret/rgoldouz/run3Analyses/ZprimeToTt/hists/'

Samples = ['data.root','Wjets.root','Diboson.root','ST.root','DY.root','ttbar2l.root','ttbar1l.root','ttbar0l.root','TTX.root','Signal_ZPrimeToTTM1000W1p.root','Signal_ZPrimeToTTM2000W1p.root']
SamplesNormErr = [0, 0.1, 0.06, 0.05, 0.1, 0.05, 0.05, 0.5, 0.15, 0.15, 0.15,0,0]
SamplesName = ['Data','Wjets','Diboson','Single top','DY','t#bar{t} (2l)', 't#bar{t} (1l)', 't#bar{t} (0l)','ttX','Z\' (m=1TeV) [10pb]','Z\' (m=2TeV) [10pb]']#
channelsSys=["2lss","2lssEE", "2lssEM","2lssMM", "3lonZ", "3loffZhigh"]
sys = ["eleReco","eleId","eleIso","muReco","muId","triggerSF","pu","bcTagSfCorr","LTagSfCorr","bcTagSfUnCorr","LTagSfUnCorr"]
jetSys=["Jes","Jer"]
ThSys=["PDF","Renormalization","Factorization", "ISR", "FSR"]
colors = [
    ROOT.kBlack,
    ROOT.TColor.GetColor("#ffa90e"),  # Orange
    ROOT.TColor.GetColor("#94a4a2"),  # Greyish
    ROOT.TColor.GetColor("#832db6"),  # Purple
    ROOT.TColor.GetColor("#3f90da"),  # Blue
    ROOT.TColor.GetColor("#bd1f01"),  # Red
    ROOT.TColor.GetColor("#a96b59"),  # Brownish
    ROOT.TColor.GetColor("#e76300"),  # Deep Orange
    ROOT.TColor.GetColor("#b9ac70"),  # Olive
    ROOT.TColor.GetColor("#717581"),  # Slate
    ROOT.TColor.GetColor("#92dadd"),  # Light Blue
    ROOT.TColor.GetColor("#009B77"),  # Teal Green
    ROOT.TColor.GetColor("#d62728"),  # Strong Red
    ROOT.TColor.GetColor("#17becf"),  # Cyan
    ROOT.TColor.GetColor("#bcbd22"),  # Yellow-green
    ROOT.TColor.GetColor("#9467bd"),  # Soft Purple
    ROOT.TColor.GetColor("#8c564b"),  # Muted Brown
    ROOT.TColor.GetColor("#e377c2"),  # Pink
    ROOT.TColor.GetColor("#7f7f7f"),  # Neutral Grey
    ROOT.TColor.GetColor("#1f77b4"),  # Classic Blue
    ROOT.TColor.GetColor("#2ca02c"),  # Green
    ROOT.TColor.GetColor("#ff7f0e"),  # Bright Orange
    ROOT.TColor.GetColor("#aec7e8"),  # Light Blue
    ROOT.TColor.GetColor("#ffbb78"),  # Light Orange
    ROOT.TColor.GetColor("#98df8a"),  # Light Green
    ROOT.TColor.GetColor("#c5b0d5"),  # Light Purple
    ROOT.TColor.GetColor("#c49c94"),  # Light Brown
    ROOT.TColor.GetColor("#f7b6d2"),  # Light Pink
    ROOT.TColor.GetColor("#dbdb8d"),  # Pale Olive
    ROOT.TColor.GetColor("#9edae5"),  # Pale Cyan
]

fakeMap={
"2lssEE":"2lssEE_LF",
"2lssEM":"2lssEM_LF",
"2lssMM":"2lssMM_LF",
"2lss":"2lss_LF",
"3lonZ":"3lonZ_LLF",
"3loffZhigh":"3loffZhigh_LLF",
"3loffZlow":"3loffZlow_LLF"
}
chargeFlipMap={"2lss":"2los_Weighted", "2lssEE":"2losEE_Weighted", "2lssEM":"2losEM_Weighted"}
bins = array.array( 'd',[0.01,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1.0,1.1,1.2,1.3,1.4,1.5,1.6,1.7,1.8,1.9,2,50] )
binsDic = {
#'2l':array.array( 'd',[0.01,0.3,0.5,0.7,0.9,1.1,1.3,1.5,2,4,50] ),
#'3lonZ':array.array( 'd',[0.01,0.2,0.4,0.8,1.6,3.2,8.4,16.8,50.0] ),
#'3loffZ':array.array( 'd',[0.01,0.1,0.4,1.0,5.0,20,50.0] ),
#'2l':array.array( 'd',[0.01,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1,1.1,1.2,1.3,1.4,1.5,1.6,1.7,1.8,1.9,2,2.5,3,3.5,4,4.5,5,10,15,20,25,30,35,40,45,50] ),
#'3lonZ':array.array( 'd',[0.01,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1,1.1,1.2,1.3,1.4,1.5,1.6,1.7,1.8,1.9,2,2.5,3,3.5,4,4.5,5,10,15,20,25,30,35,40,45,50] ),
#'3loffZ':array.array( 'd',[0.01,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1,1.1,1.2,1.3,1.4,1.5,1.6,1.7,1.8,1.9,2,2.5,3,3.5,4,4.5,5,10,15,20,25,30,35,40,45,50] ),
'2l':{"0b":array.array('d',[0.01, 0.7, 0.8, 0.9, 1.0, 1.2, 50.0]),"1bLj":array.array('d',[0.01, 0.6, 0.8, 1.0, 1.2,1.4 , 50.0]), "1bHj":array.array('d',[0.01, 0.4, 0.6,0.8, 1.0, 1.2, 50.0]),"G1b":array.array('d',[0.01, 0.4, 0.6, 0.8, 1.0, 1.2,1.4, 50.0])},
'3lonZ':{"0b":array.array('d',[0.01, 0.4, 0.6, 0.8, 1.1, 2.5, 50.0]),"1bLj":array.array('d',[0.01, 0.1, 0.2, 0.3, 0.4, 0.6, 0.9, 2, 50.0]), "1bHj":array.array('d',[0.01, 0.1, 0.2, 0.4, 0.6, 0.8, 1.1, 1.4, 2, 50.0]),"G1b":array.array('d',[0.01, 0.1, 0.2, 0.4, 0.6, 0.9, 1.3, 1.8, 50.0])},
'3loffZ':{"0b":array.array('d',[0.01, 0.2, 0.3, 0.5, 0.9, 50.0]),"1bLj":array.array('d',[0.01, 0.2, 0.5, 3, 50.0]), "1bHj":array.array('d',[0.01, 0.1, 0.2, 0.5, 3.5, 50.0]),"G1b":array.array('d',[0.01, 0.1, 0.2, 0.3, 0.5, 3, 50.0])},
}


wc1 = ROOT.WCPoint("EFTrwgt4_cpQM_0.2_cpt_0.2_ctA_0.2_ctZ_0.2_ctG_0.02_cQlM_0.2_cQe_0.2_ctl_0.2_cte_0.2_ctlS_0.2_ctlT_0.1_ctp_2.0")

def mergeYear_histograms(H, new_key, merge_keys, merge_axis="channel"):
    H[new_key] = {}

    # Loop over all samples
    all_samples = set()
    for k in merge_keys:
        all_samples.update(H.get(k, {}).keys())

    for sample in all_samples:
        H[new_key][sample] = {}
        all_hist_keys = set()

        # Get all hist_keys across the merge_keys
        for k in merge_keys:
            all_hist_keys.update(H.get(k, {}).get(sample, {}).keys())

        for hist_key in all_hist_keys:
            merged_hist = None
            for k in merge_keys:
                h = H.get(k, {}).get(sample, {}).get(hist_key)
                if h:
                    if merged_hist is None:
                        merged_hist = h.Clone()
                        merged_hist.SetDirectory(0)
                        merged_hist.SetName(new_key+sample+hist_key)
                    else:
                        merged_hist.Add(h)
            if merged_hist:
                H[new_key][sample][hist_key] = merged_hist

def mergeSample_histograms(H, new_sample, samples_to_merge):
    for year in H:
        H[year][new_sample] = {}
        all_hist_keys = set()

        # Collect all hist_keys from the samples to merge
        all_hist_keys.update(H[year].get(samples_to_merge[0], {}).keys())

        for hist_key in all_hist_keys:
            merged_hist = None
            for sample in samples_to_merge:
                h = H[year].get(sample, {}).get(hist_key)
                if h:
                    if merged_hist is None:
                        merged_hist = h.Clone()
                        merged_hist.SetDirectory(0)
                        merged_hist.SetName(year+new_sample+hist_key)
                    else:
                        merged_hist.Add(h)
            if merged_hist:
                H[year][new_sample][hist_key] = merged_hist

def mergeSampleSys_histograms(H, new_sample, samples_to_merge, sys):
    for year in H:
        if new_sample not in H[year]:
            H[year][new_sample] = {}  # Initialize new_sample dict

        all_hist_keys = set()
        # Collect all histogram keys from the samples to merge
        all_hist_keys.update(H[year].get(samples_to_merge[0], {}).keys())

        for hist_key in all_hist_keys:
            merged_hist = None
            for sample in samples_to_merge:
                h = H[year].get(sample, {}).get(hist_key, {}).get(sys)
                if h:
                    if merged_hist is None:
                        merged_hist = h.Clone()
                        merged_hist.SetDirectory(0)
                        merged_hist.SetName(year+new_sample+hist_key+sys)
                    else:
                        merged_hist.Add(h)

            if merged_hist:
                # Ensure nested structure exists before assignment
                if hist_key not in H[year][new_sample]:
                    H[year][new_sample][hist_key] = {}
                H[year][new_sample][hist_key][sys] = merged_hist


def mergeYear_histograms_sys(H, new_key, merge_keys, merge_axis="channel"):
    H[new_key] = {}

    # Collect all unique samples
    all_samples = set()
    for k in merge_keys:
        all_samples.update(H.get(k, {}).keys())

    for sample in all_samples:
        H[new_key][sample] = {}
        all_hist_keys = set()

        # Collect all unique hist_keys for this sample
        for k in merge_keys:
            all_hist_keys.update(H.get(k, {}).get(sample, {}).keys())

        for hist_key in all_hist_keys:
            H[new_key][sample][hist_key] = {}
            all_sys_keys = set()

            # Collect all unique systematics keys for this hist_key
            for k in merge_keys:
                all_sys_keys.update(H.get(k, {}).get(sample, {}).get(hist_key, {}).keys())

            for sys in all_sys_keys:
                merged_hist = None
                for k in merge_keys:
                    h = H.get(k, {}).get(sample, {}).get(hist_key, {}).get(sys)
                    if h:
                        if merged_hist is None:
                            merged_hist = h.Clone()
                            merged_hist.SetDirectory(0)
                            merged_hist.SetName(new_key+sample+hist_key+sys)
                        else:
                            merged_hist.Add(h)
                if merged_hist:
                    H[new_key][sample][hist_key][sys] = merged_hist

def mergeChReg_histograms(H, year, new_key, merge_keys):
    # Loop over all samples
    all_samples = set()
    all_samples.update(H.get(year, {}).keys())

    for sample in all_samples:
        merged_hist = None
        for hist_key in merge_keys:
            h = H.get(year, {}).get(sample, {}).get(hist_key)
            if h:
                if merged_hist is None:
                    merged_hist = h.Clone()
                    merged_hist.SetDirectory(0)
                    merged_hist.SetName(year+sample+new_key)
                else:
                    merged_hist.Add(h)
        if merged_hist:
#            print year+sample+new_key
            H[year][sample][new_key] = merged_hist

def mergeChRegSys_histograms(H, year, new_key, merge_keys,sys):
    # Loop over all samples
    all_samples = set()
    all_samples.update(H.get(year, {}).keys())

    for sample in all_samples:
        H.setdefault(year, {}).setdefault(sample, {}).setdefault(new_key, {}) 
#        H[year][sample][new_key]={}
        merged_hist = None
#        print year+sample+new_key+sys
        for hist_key in merge_keys:
            h = H.get(year, {}).get(sample, {}).get(hist_key,{}).get(sys)
            if h:
                if merged_hist is None:
                    merged_hist = h.Clone()
                    merged_hist.SetDirectory(0)
                    merged_hist.SetName(year+sample+new_key+sys)
                else:
                    merged_hist.Add(h)
        if merged_hist:
            H[year][sample][new_key][sys] = merged_hist

def EFTtoNormal(H, wc):
    nbins = H.GetNbinsX()
    bin_edges = [H.GetBinLowEdge(i + 1) for i in range(nbins)]
    bin_edges.append(H.GetXaxis().GetBinUpEdge(nbins))
    bin_array = array.array('d', bin_edges)
    hpx = ROOT.TH1F(H.GetName(), H.GetName(), nbins, bin_array)
    r=1
    for b in range(hpx.GetNbinsX()+1):
        content = H.GetBinContent(b+1,wc)
#        if math.isnan(content):
#            print  'bin'+str(b+1)+":"+H.GetName()+"Bin content is NaN"
#        if math.isinf(content):
#            print  H.GetName()+"Bin content is inf"
        hpx.SetBinContent(b+1, H.GetBinContent(b+1,wc))
        hpx.SetBinError(b+1, H.GetBinError(b+1))
    hpx.SetBinContent(hpx.GetXaxis().GetNbins(), hpx.GetBinContent(hpx.GetXaxis().GetNbins()) + hpx.GetBinContent(hpx.GetXaxis().GetNbins()+1))
    hpx.SetBinError(hpx.GetXaxis().GetNbins(), (H.GetBinError(hpx.GetXaxis().GetNbins())**2 + H.GetBinError(hpx.GetXaxis().GetNbins()+1)**2)**0.5)
    hpx.SetBinContent(hpx.GetXaxis().GetNbins()+1,0)
    hpx.SetBinError(hpx.GetXaxis().GetNbins()+1,0)
    hpx.SetLineColor(H.GetLineColor())
    hpx.SetLineStyle(H.GetLineStyle())
#    if hpx.Integral()>0:
#        hpx.Scale(1/hpx.Integral())
    return hpx


def sysEFTtoNormal(H, sys, c):
    wc = ROOT.WCPoint("EFTrwgt4_cnmb_1.0")
    hist = {}
    nbins = H.GetNbinsX()
    bin_edges = [H.GetBinLowEdge(i + 1) for i in range(nbins)]
    bin_edges.append(H.GetXaxis().GetBinUpEdge(nbins))
    bin_array = array.array('d', bin_edges)
    hpx = ROOT.TH1F(H.GetName(), H.GetName(), nbins, bin_array)

    for n, s in enumerate(sys):
        h = hpx.Clone("{}_{}".format(H.GetName(), s))
       # H.GetSumFit().save("a.txt")
        for b in range(0, nbins+2 ):  # include underflow (0) and overflow (nbins + 1)
            if H.GetBinContent(b,wc)==0:
                continue
            fit = H.GetBinFit(b)
            val = fit.getCoefficient(n)
            h.SetBinContent(b, val)
#        h.SetLineColor(c[n]) 
        h.SetBinContent(h.GetXaxis().GetNbins(), h.GetBinContent(h.GetXaxis().GetNbins()) + h.GetBinContent(h.GetXaxis().GetNbins()+1))
        hist[s] = h
    for key, h in hist.items():
        h.SetBinContent(h.GetXaxis().GetNbins()+1,0)
        h.SetBinError(h.GetXaxis().GetNbins()+1,0)

    return hist

def EFTtoNormalNoWC(H):
    nbins = H.GetNbinsX()
    bin_edges = [H.GetBinLowEdge(i + 1) for i in range(nbins)]
    bin_edges.append(H.GetXaxis().GetBinUpEdge(nbins))
    bin_array = array.array('d', bin_edges)
    hpx = ROOT.TH1F(H.GetName(), H.GetName(), nbins, bin_array)
    r=1
    for b in range(hpx.GetNbinsX()+1):
        content = H.GetBinContentNoWC(b+1)
#        if math.isnan(content):
#            print  H.GetName()+"Bin content is NaN"
#        if math.isinf(content):
#            print  H.GetName()+"Bin content is inf"
        hpx.SetBinContent(b+1, H.GetBinContentNoWC(b+1))
        hpx.SetBinError(b+1, H.GetBinError(b+1))
    hpx.SetBinContent(hpx.GetXaxis().GetNbins(), hpx.GetBinContent(hpx.GetXaxis().GetNbins()) + hpx.GetBinContent(hpx.GetXaxis().GetNbins()+1))
    hpx.SetBinError(hpx.GetXaxis().GetNbins(), (H.GetBinError(hpx.GetXaxis().GetNbins())**2 + H.GetBinError(hpx.GetXaxis().GetNbins()+1)**2)**0.5)
    hpx.SetBinContent(hpx.GetXaxis().GetNbins()+1,0)
    hpx.SetBinError(hpx.GetXaxis().GetNbins()+1,0)
    hpx.SetLineColor(H.GetLineColor())
    hpx.SetLineStyle(H.GetLineStyle())
#    if hpx.Integral()>0:
#        hpx.Scale(1/hpx.Integral())
    return hpx

def compareError(histsup,histsdown, sys, folder='sys', ch = "channel", reg = "region", year='2016', var="sample", varname="v", prefix = 'Theory'):
    if not os.path.exists(folder):
       os.makedirs(folder)
    if not os.path.exists(folder +'/'+year):
       os.makedirs(folder +'/'+ year)
    if not os.path.exists(folder +'/'+year + '/' + ch):
       os.makedirs(folder +'/'+year + '/' + ch)
    if not os.path.exists(folder +'/'+year + '/' + ch +'/'+reg):
       os.makedirs(folder +'/'+year + '/' + ch +'/'+reg)

    canvas = ROOT.TCanvas(year+ch+reg+var,year+ch+reg+var,50,50,865,780)
    canvas.SetGrid();
    canvas.cd()

    legend = ROOT.TLegend(0.35,0.7,0.9,0.88)
    legend.SetBorderSize(0)
    legend.SetTextFont(42)
    legend.SetTextSize(0.03)
    legend.SetNColumns(3);

    pad2=ROOT.TPad("pad2", "pad2", 0.0, 0.0, 1, 1 , 0)#used for the ratio plot
    pad2.Draw()
#    pad2.SetGridy()
#    pad2.SetGridx()
    pad2.SetTickx()
    pad2.SetBottomMargin(0.1)
    pad2.SetLeftMargin(0.11)
    pad2.SetRightMargin(0.1)
    pad2.SetFillStyle(0)
    pad2.SetLogx(ROOT.kFALSE)
    if 'MVA' in var:
        pad2.SetLogx(ROOT.kTRUE)
    pad2.cd()
    maxi=0
    for n,G in enumerate(histsup):
        histsup[n].SetLineColor(colors[n])
        histsup[n].SetLineWidth(2)
        histsup[n].SetFillColor(0)
        legend.AddEntry(histsup[n],sys[n],'L')
        if(histsup[n].GetMaximum()>maxi):
            maxi=G.GetMaximum()
        histsdown[n].SetLineColor(colors[n])
        histsdown[n].SetFillColor(0)
        histsdown[n].SetLineWidth(1)
    bin_max_x=0
    if 'MVA' in var:
        for H in range(len(histsup)):
            last_bin = histsup[H].GetNbinsX()
            while last_bin >= 1 and histsup[H].GetBinContent(last_bin) == 0:
                last_bin -= 1
            if last_bin>bin_max_x:
                bin_max_x=last_bin
        xlimit=histsup[0].GetXaxis().GetBinUpEdge(bin_max_x)
        pad2.SetLogx(ROOT.kTRUE)
        histsup[0].GetXaxis().SetRangeUser(0.01, 2*math.ceil(xlimit))
    if bin_max_x>100:
        maxi=100

    histsup[0].SetTitle( '' )
    histsup[0].GetYaxis().SetTitle( 'Uncertainty (%)' )
    histsup[0].GetXaxis().SetTitle(varname)
    histsup[0].GetXaxis().SetLabelSize(0.04)
    histsup[0].GetYaxis().SetLabelSize(0.03)
    histsup[0].GetXaxis().SetTitleSize(0.04)
    histsup[0].GetYaxis().SetTitleSize(0.04)
    histsup[0].GetXaxis().SetTitleOffset(0.95)
    histsup[0].GetYaxis().SetTitleOffset(1)
    histsup[0].GetYaxis().SetNdivisions(804)
    histsup[0].GetXaxis().SetNdivisions(808)
    histsup[0].GetYaxis().SetRangeUser(-1.4*maxi,2*maxi)
#    histsup[0].GetYaxis().SetRangeUser(0.7,1.3)
    histsup[0].Draw('hist')
    for n,G in enumerate(histsup):
        histsup[n].Draw('samehist')
        histsdown[n].Draw('samehist')
    histsup[0].Draw('samehist')
    histsdown[0].Draw('samehist')
    histsup[0].Draw("AXISSAMEY+")
    histsup[0].Draw("AXISSAMEX+")
    Lumi = '137.19'
    if (year == '2016'):
        Lumi = '35.92'
    if (year == '2017'):
        Lumi = '41.53'
    if (year == '2018'):
        Lumi = '59.74'
    label_cms="CMS Simulation Preliminary"
    Label_cms = ROOT.TLatex(0.22,0.92,label_cms)
    Label_cms.SetTextSize(0.035)
    Label_cms.SetNDC()
    Label_cms.SetTextFont(61)
    Label_cms.Draw()
    Label_lumi = ROOT.TLatex(0.65,0.92,Lumi+" fb^{-1} (13 TeV)")
    Label_lumi.SetTextSize(0.035)
    Label_lumi.SetNDC()
    Label_lumi.SetTextFont(42)
    Label_lumi.Draw("same")
    Label_channel = ROOT.TLatex(0.15,0.8,year)
    Label_channel.SetNDC()
    Label_channel.SetTextFont(42)
    Label_channel.Draw("same")

    Label_channel2 = ROOT.TLatex(0.15,0.75,ch+" ("+reg+")")
    Label_channel2.SetNDC()
    Label_channel2.SetTextFont(42)
    Label_channel2.Draw("same")

    legend.Draw("same")
    canvas.Print(folder +'/'+ year + '/' + ch +'/'+reg+'/sysCompact'+ prefix +'_'+var + ".png")
    del canvas
    gc.collect()

def cutFlowTable(hists, samples, regions, ch, year,caption='2016', nsig=6):
    mcSum = list(0 for i in xrange(0,len(regions)))
    for ids, s in enumerate(samples):
        if ids==0:
            continue
        for idr, r in enumerate(regions):
            if ids<nsig:
                mcSum[idr] += hists[year][ids][ch][idr][2].Integral() 
#    table = '\\begin{sidewaystable*}' + "\n"
    table = '\\begin{table*}' + "\n"
    table += '\\centering' + "\n"
    table += '\\caption{' + caption +": Number of expected signal and background events, compared to the event yields in the data, after various selection steps. Percentage event fractions of the MC predictions are given in brackets.}\n"
#    table += '\\resizebox{\\textwidth}{!}{ \n'
    table += '\\begin{tabular}{|l|l|l|l|l|l|l|l|l|l|l|}' + "\n"
    table += '\\hline' + "\n"
    table += 'Samples & ' + ' & '.join(regions) + '\\\\' + "\n"
    table += '\\hline' + "\n"
    for ids, s in enumerate(samples):
        if ids==0:
            continue
        table += s 
        for idr, r in enumerate(regions):
            if ids<nsig:
                table += (' & ' + str(round(hists[year][ids][ch][idr][2].Integral(),2)) + '[' + str(round((100*hists[year][ids][ch][idr][2].Integral())/mcSum[idr],2)) +'\%]')
            else:
                table += (' & ' + str(round(hists[year][ids][ch][idr][2].Integral(),2)))
#            if hists[year][ids][ch][idr][2].Integral()>0:
#                print s+' ***********stat Error:' +str(math.sqrt(hists[year][ids][ch][idr][2].GetSumw2().GetSum())/hists[year][ids][ch][idr][2].Integral()) 
        table += '\\\\' + "\n"    
    table += '\\hline' + "\n"
    table += 'Prediction '
    for idr, r in enumerate(mcSum):
        table += (' & ' + str(round(r,2)))
    table += '\\\\' + "\n"
    table += '\\hline' + "\n"
    table += 'Data '
    for idr, r in enumerate(regions):
        table += (' & ' + str(hists[year][0][ch][idr][2].Integral()))
    table += '\\\\' + "\n"
    table += '\\hline' + "\n"
    table += 'Data$/$Pred. '
    for idr, r in enumerate(mcSum):
        table += (' & ' + str(round(hists[year][0][ch][idr][2].Integral()/r,2)))
    table += '\\\\' + "\n"
    table += '\\hline' + "\n"
    table += '\\end{tabular}' + "\n"
    table += '\\end{table*}' + "\n"
#    table += '\\end{sidewaystable*}' + "\n"
#    print table

def stackPlots(hists, SignalHists, Fnames,FnamesS,errorRatio, folder='folder', ch = "channel", reg = "region", year='2016', var="sample", varname="v"):
    Blinded=False
    if reg in ["2j1t","2j2t"]:
        Blinded=True
    if not os.path.exists(folder):
       os.makedirs(folder)            
    if not os.path.exists(folder +'/'+year):
       os.makedirs(folder +'/'+year)
    if not os.path.exists(folder +'/'+year + '/' + ch):
       os.makedirs(folder +'/'+year + '/' + ch)
    if not os.path.exists(folder +'/'+year + '/' + ch +'/'+reg):
       os.makedirs(folder +'/'+year + '/' + ch +'/'+reg)
    hs = ROOT.THStack("hs","")
    for num in range(1,len(hists)):
        hs.Add(hists[num])
    h_total = hs.GetStack().Last().Clone("h_total")  # Get the top of the stack (total)
    error_total=errorRatio.Clone()

    n_points = errorRatio.GetN()    
    for i in range(n_points):
        x = errorRatio.GetX()[i]             # keep X the same
        y_new = h_total.GetBinContent(i+1)   # modify Y
        exl = error_total.GetErrorXlow(i)     # keep X errors unchanged
        exh = error_total.GetErrorXhigh(i)
        eyl = error_total.GetErrorYlow(i) * y_new   # for example: scale Y low error
        eyh = error_total.GetErrorYhigh(i) * y_new  # scale Y high error
        error_total.SetPoint(i, x, y_new)
        error_total.SetPointError(i, exl, exh, eyl, eyh)

    dummy = hists[0].Clone()
    canvas = ROOT.TCanvas(year+ch+reg+var,year+ch+reg+var,50,50,865,780)
    canvas.SetGrid();
    canvas.SetBottomMargin(0.17)
    canvas.cd()

    legend = ROOT.TLegend(0.7,0.45,0.9,0.88)
    legend.SetBorderSize(0)
    legend.SetTextFont(42)
    legend.SetTextSize(0.035)

    pad1=ROOT.TPad("pad1", "pad1", 0, 0.315, 1, 0.99 , 0)#used for the hist plot
    pad2=ROOT.TPad("pad2", "pad2", 0, 0.0, 1, 0.305 , 0)#used for the ratio plot
    pad1.Draw()
    pad2.Draw() 
    pad2.SetGridy()
    pad2.SetTickx()
    pad1.SetBottomMargin(0.02)
    pad1.SetLeftMargin(0.14)
    pad1.SetRightMargin(0.05)
    pad2.SetTopMargin(0.1)
    pad2.SetBottomMargin(0.4)
    pad2.SetLeftMargin(0.14)
    pad2.SetRightMargin(0.05)
    pad2.SetFillStyle(0)
    pad1.SetFillStyle(0)
    pad1.cd()
    pad1.SetLogx(ROOT.kFALSE)
    pad2.SetLogx(ROOT.kFALSE)
    pad1.SetLogy(ROOT.kFALSE)
    y_min=0
    y_max=1.6*dummy.GetMaximum()
    bin_max_x=0
    if 'MVA' in var:
#        pad1.SetLogy(ROOT.kTRUE)
        y_min=0.1
#        y_max=1000*dummy.GetMaximum()
        for H in range(len(SignalHists)):
            last_bin = SignalHists[H].GetNbinsX()
            while last_bin >= 1 and SignalHists[H].GetBinContent(last_bin) == 0:
                last_bin -= 1
            if last_bin>bin_max_x:
                bin_max_x=last_bin
    xlimit=dummy.GetXaxis().GetBinUpEdge(bin_max_x)
    dummy.SetMarkerStyle(20)
    dummy.SetMarkerSize(1.2)
    dummy.SetTitle("")
    dummy.GetYaxis().SetTitle('Events')
    dummy.GetXaxis().SetLabelSize(0)
    dummy.GetYaxis().SetTitleOffset(0.8)
    dummy.GetYaxis().SetTitleSize(0.07)
    dummy.GetYaxis().SetLabelSize(0.04)
    dummy.GetYaxis().SetRangeUser(y_min,y_max)
    if Blinded:
        dummy.SetMarkerColor(0)
        dummy.SetLineColor(0)
        dummy.SetFillColor(0)
    dummy.Draw("e")
    if 'MVA' in var:
        pad1.SetLogx(ROOT.kTRUE)
        dummy.GetXaxis().SetRangeUser(0.01, 2*math.ceil(xlimit))

    hs.Draw("histSAME")
    for h in range(len(SignalHists)):
        SignalHists[h].SetLineWidth(2)
        SignalHists[h].SetFillColor(0)
        SignalHists[h].SetLineStyle(h+1)
        SignalHists[h].Draw("histSAME")
    if not Blinded:
        dummy.Draw("eSAME")
    dummy.Draw("AXISSAMEY+")
    dummy.Draw("AXISSAMEX+")
    error_total.SetFillColor(13)
    error_total.SetLineColor(13)
    error_total.SetFillStyle(3004)
    error_total.Draw("2same")

    Lumi = '109.95'
    if (year == '2016preVFP'):
        Lumi = '19.52'
    if (year == '2016postVFP'):
        Lumi = '16.81'
    if (year == '2017'):
        Lumi = '41.48'
    if (year == '2018'):
        Lumi = '59.83'
    chText=ch
    if ch=="3loffZlow":
        chText="3lnoZ"
    if ch=="3loffZhigh":
        chText="3loffZ"
    label_cms="CMS Preliminary"
    Label_cms = ROOT.TLatex(0.2,0.92,label_cms)
    Label_cms.SetNDC()
    Label_cms.SetTextFont(61)
    Label_cms.Draw()
    Label_lumi = ROOT.TLatex(0.71,0.92,Lumi+" fb^{-1} (13 TeV)")
    Label_lumi.SetNDC()
    Label_lumi.SetTextFont(42)
    Label_lumi.Draw("same")
    Label_channel = ROOT.TLatex(0.2,0.8,year +" / "+chText+" ("+reg+")")
    Label_channel.SetNDC()
    Label_channel.SetTextFont(42)
    Label_channel.Draw("same")

    if Blinded:
        Label_BL = ROOT.TLatex(0.2,0.68,"SR (Blinded)")
        Label_BL.SetNDC()
        Label_BL.SetTextFont(42)
        Label_BL.Draw("same")

    legend.AddEntry(dummy,Fnames[0],'ep')
    for num in reversed(range(1, len(hists))):
        legend.AddEntry(hists[num],Fnames[num],'F')
    for H in range(len(SignalHists)):
        legend.AddEntry(SignalHists[H], FnamesS[H],'L')
    legend.Draw("same")

    if (hs.GetStack().Last().Integral()>0 and not Blinded):
        Label_DM = ROOT.TLatex(0.2,0.75,"Data/MC = " + str(round(hists[0].Integral()/hs.GetStack().Last().Integral(),2)))
        Label_DM.SetNDC()
        Label_DM.SetTextFont(42)
        Label_DM.Draw("same")

    pad1.Update()

    pad2.cd()
    SumofMC = hs.GetStack().Last()
    dummy_ratio = hists[0].Clone()
    dummy_ratio.SetTitle("")
    dummy_ratio.SetMarkerStyle(20)
    dummy_ratio.SetMarkerSize(1.2)
    dummy_ratio.GetXaxis().SetTitle(varname)
#    dummy_ratio.GetXaxis().CenterTitle()
    dummy_ratio.GetYaxis().CenterTitle()
#    dummy_ratio.GetXaxis().SetMoreLogLabels()
    dummy_ratio.GetXaxis().SetNoExponent()  
    dummy_ratio.GetXaxis().SetTitleSize(0.04/0.3)
    dummy_ratio.GetYaxis().SetTitleSize(0.04/0.3)
    dummy_ratio.GetXaxis().SetTitleFont(42)
    dummy_ratio.GetYaxis().SetTitleFont(42)
    dummy_ratio.GetXaxis().SetTickLength(0.05)
    dummy_ratio.GetYaxis().SetTickLength(0.05)
    dummy_ratio.GetXaxis().SetLabelSize(0.115)
    dummy_ratio.GetYaxis().SetLabelSize(0.089)
    dummy_ratio.GetXaxis().SetLabelOffset(0.02)
    dummy_ratio.GetYaxis().SetLabelOffset(0.01)
    dummy_ratio.GetYaxis().SetTitleOffset(0.42)
    dummy_ratio.GetXaxis().SetTitleOffset(1.1)
    dummy_ratio.GetYaxis().SetNdivisions(504)    
    dummy_ratio.GetYaxis().SetRangeUser(0.5,1.5)
    dummy_ratio.Divide(SumofMC)
    dummy_ratio.SetStats(ROOT.kFALSE)
    dummy_ratio.GetYaxis().SetTitle('Data/Pred.')
    dummy_ratio.Draw("AXISSAMEY")
    dummy_ratio.Draw("AXISSAMEX")
    dummy_ratio.Draw("AXISSAMEY+")
    dummy_ratio.Draw("AXISSAMEX+")
    if Blinded:
        for b in range(dummy_ratio.GetNbinsX()):
            dummy_ratio.SetBinContent(b+1,100)
    dummy_ratio.Draw()
    if 'MVA' in var:
        pad2.SetLogx(ROOT.kTRUE)
        dummy_ratio.GetXaxis().SetRangeUser(0.01, 2*math.ceil(xlimit))
    errorRatio.SetFillColor(13)
    errorRatio.SetLineColor(13)
    errorRatio.SetFillStyle(3004)
    errorRatio.Draw("2same")
    pad2.Update()
    canvas.Print(folder +'/'+year + '/' + ch +'/'+reg+'/'+var + ".png")
    del canvas
    gc.collect()

def Smoothing(AS, merge):
    x = array.array( 'd' )
    source =  array.array( 'd' )
    for i in range(AS.GetNbinsX()):
        x.append(AS.GetBinCenter(i + 1))
        source.append(AS.GetBinContent(i + 1))
    gs = ROOT.TGraphSmooth("normal")
    grin = ROOT.TGraph(AS.GetNbinsX(),x,source);
    grout = gs.SmoothKern(grin,"normal",merge);
    smooth = AS.Clone()
    for i in range(AS.GetNbinsX()):
        smooth.SetBinContent(i + 1,grout.GetY()[i])
    return smooth

def SmoothingVariableBins(hist, merge, edges):
    widths = np.diff(edges)  # bin widths
    median_width = np.median(widths)
    bandwidth = median_width * merge

    nbins = hist.GetNbinsX()

    # Get bin centers and bin widths
    x_vals = array.array('d', [hist.GetBinCenter(i) for i in range(1, nbins + 1)])
    bin_widths = [hist.GetBinWidth(i) for i in range(1, nbins + 1)]

    # Convert bin contents to densities (per unit x) for fair smoothing
    y_density = array.array('d', [
        hist.GetBinContent(i) / bin_widths[i-1] if bin_widths[i-1] > 0 else 0
        for i in range(1, nbins + 1)
    ])

    # Create graph from densities
    smoother = ROOT.TGraphSmooth("normal")
    graph_in = ROOT.TGraph(nbins, x_vals, y_density)

    # Apply kernel smoothing
    graph_out = smoother.SmoothKern(graph_in, "normal", bandwidth)

    # Create a new histogram with smoothed *contents* (convert back from density)
    smooth_hist = hist.Clone(hist.GetName() + "_smooth")
    for i in range(1, nbins + 1):
        smoothed_density = graph_out.GetY()[i-1]
        smooth_hist.SetBinContent(i, smoothed_density * bin_widths[i-1])

    return smooth_hist

def stackPlotsNoSys(hists, SignalHists, Fnames,FnamesS, folder='noSysPlots',ch = "channel", reg = "region", year='2016', var="sample", varname="v"):
    Blinded=False
    if reg in ["2t","1b1t"]:
        Blinded=True

    if not os.path.exists(folder):
       os.makedirs(folder)
    if not os.path.exists(folder+ '/' +year):
       os.makedirs(folder+ '/'+year)
    if not os.path.exists(folder+ '/'+year + '/' + ch):
       os.makedirs(folder+ '/'+year + '/' + ch)
    if not os.path.exists(folder+ '/'+year + '/' + ch +'/'+reg):
       os.makedirs(folder+ '/'+year + '/' + ch +'/'+reg)
    hs = ROOT.THStack("hs","")
    for num in range(1,len(hists)):
        hs.Add(hists[num])
    dummy = hists[0].Clone()
    canvas = ROOT.TCanvas(year+ch+reg+var,year+ch+reg+var,50,50,865,780)
    canvas.SetGrid();
    canvas.SetBottomMargin(0.17)
    canvas.cd()

    legend = ROOT.TLegend(0.7,0.45,0.9,0.88)
    legend.SetBorderSize(0)
    legend.SetTextFont(42)
    legend.SetTextSize(0.035)
    pad1=ROOT.TPad("pad1", "pad1", 0, 0.315, 1, 0.99 , 0)#used for the hist plot
    pad2=ROOT.TPad("pad2", "pad2", 0, 0.0, 1, 0.305 , 0)#used for the ratio plot
    pad1.Draw()
    pad2.Draw()
    pad2.SetGridy()
    pad2.SetTickx()
    pad1.SetBottomMargin(0.02)
    pad1.SetLeftMargin(0.14)
    pad1.SetRightMargin(0.05)
    pad2.SetTopMargin(0.1)
    pad2.SetBottomMargin(0.4)
    pad2.SetLeftMargin(0.14)
    pad2.SetRightMargin(0.05)
    pad2.SetFillStyle(0)
    pad1.SetFillStyle(0)
    pad1.cd()
    pad1.SetLogx(ROOT.kFALSE)
    pad2.SetLogx(ROOT.kFALSE)
    pad1.SetLogy(ROOT.kFALSE)
#    pad1.SetLogy(ROOT.kTRUE)
    y_min=0.1
    y_max=1.6*dummy.GetMaximum()
    bin_max_x=0
    if 'ttM' in var:
        pad1.SetLogy(ROOT.kTRUE)
        y_min=0.1
        y_max=1000*dummy.GetMaximum()
        for H in range(len(SignalHists)):
            last_bin = SignalHists[H].GetNbinsX()
            while last_bin >= 1 and SignalHists[H].GetBinContent(last_bin) == 0:
                last_bin -= 1
            if last_bin>bin_max_x:
                bin_max_x=last_bin
    xlimit=dummy.GetXaxis().GetBinUpEdge(bin_max_x)
    dummy.SetMarkerStyle(20)
    dummy.SetMarkerSize(1.2)
    dummy.SetTitle("")
    dummy.GetYaxis().SetTitle('Events')
    dummy.GetXaxis().SetLabelSize(0)
    dummy.GetYaxis().SetTitleOffset(0.8)
    dummy.GetYaxis().SetTitleSize(0.07)
    dummy.GetYaxis().SetLabelSize(0.04)
    dummy.GetYaxis().SetRangeUser(y_min,y_max)
    if Blinded:
        dummy.SetMarkerColor(0)
        dummy.SetLineColor(0)
        dummy.SetFillColor(0)
    dummy.Draw("e")
    if 'ttM' in var:
        pad1.SetLogx(ROOT.kTRUE)
        dummy.GetXaxis().SetRangeUser(0.01, 2*math.ceil(xlimit))

    hs.Draw("histSAME")
    for h in range(len(SignalHists)):
        SignalHists[h].SetLineWidth(2)
        SignalHists[h].SetFillColor(0)
        SignalHists[h].SetLineStyle(h+1)
        SignalHists[h].Draw("histSAME")
    if not Blinded:
        dummy.Draw("eSAME")
    dummy.Draw("AXISSAMEY+")
    dummy.Draw("AXISSAMEX+")

    Lumi = '109.95'
    if (year == '2016preVFP'):
        Lumi = '19.52'
    if (year == '2016postVFP'):
        Lumi = '16.81'
    if (year == '2017'):
        Lumi = '41.48'
    if (year == '2018'):
        Lumi = '59.83'

    chText=ch
    if ch=="3loffZlow":
        chText="3lnoZ"
    if ch=="3loffZhigh":
        chText="3loffZ"
    label_cms="CMS Preliminary"
    Label_cms = ROOT.TLatex(0.2,0.92,label_cms)
    Label_cms.SetNDC()
    Label_cms.SetTextFont(61)
    Label_cms.Draw()
    Label_lumi = ROOT.TLatex(0.71,0.92,Lumi+" fb^{-1} (13.6 TeV)")
    Label_lumi.SetNDC()
    Label_lumi.SetTextFont(42)
    Label_lumi.Draw("same")
    Label_channel = ROOT.TLatex(0.2,0.8,year +" / "+chText+" ("+reg+")")
    Label_channel.SetNDC()
    Label_channel.SetTextFont(42)
    Label_channel.Draw("same")

    if Blinded:
        Label_BL = ROOT.TLatex(0.2,0.68,"SR (Blinded)")
        Label_BL.SetNDC()
        Label_BL.SetTextFont(42)
        Label_BL.Draw("same")

    legend.AddEntry(dummy,Fnames[0],'ep')
    for num in range(1,len(hists)):
        legend.AddEntry(hists[num],Fnames[num],'F')
    for H in range(len(SignalHists)):
        legend.AddEntry(SignalHists[H], FnamesS[H],'L')
    legend.Draw("same")
    if (hs.GetStack().Last().Integral()>0 and not Blinded):
        Label_DM = ROOT.TLatex(0.2,0.75,"Data/MC = " + str(round(hists[0].Integral()/hs.GetStack().Last().Integral(),2)))
        Label_DM.SetNDC()
        Label_DM.SetTextFont(42)
        Label_DM.Draw("same")

    pad1.Update()

    pad2.cd()
    SumofMC = hs.GetStack().Last()
    dummy_ratio = hists[0].Clone()
    dummy_ratio.SetTitle("")
    dummy_ratio.SetMarkerStyle(20)
    dummy_ratio.SetMarkerSize(1.2)
    dummy_ratio.GetXaxis().SetTitle(varname)
#    dummy_ratio.GetXaxis().CenterTitle()
    dummy_ratio.GetYaxis().CenterTitle()
#    dummy_ratio.GetXaxis().SetMoreLogLabels()
    dummy_ratio.GetXaxis().SetNoExponent()
    dummy_ratio.GetXaxis().SetTitleSize(0.04/0.3)
    dummy_ratio.GetYaxis().SetTitleSize(0.04/0.3)
    dummy_ratio.GetXaxis().SetTitleFont(42)
    dummy_ratio.GetYaxis().SetTitleFont(42)
    dummy_ratio.GetXaxis().SetTickLength(0.05)
    dummy_ratio.GetYaxis().SetTickLength(0.05)
    dummy_ratio.GetXaxis().SetLabelSize(0.115)
    dummy_ratio.GetYaxis().SetLabelSize(0.089)
    dummy_ratio.GetXaxis().SetLabelOffset(0.02)
    dummy_ratio.GetYaxis().SetLabelOffset(0.01)
    dummy_ratio.GetYaxis().SetTitleOffset(0.42)
    dummy_ratio.GetXaxis().SetTitleOffset(1.1)
    dummy_ratio.GetYaxis().SetNdivisions(504)
    dummy_ratio.GetYaxis().SetRangeUser(0.5,1.5)
    dummy_ratio.Divide(SumofMC)
    dummy_ratio.SetStats(ROOT.kFALSE)
    dummy_ratio.GetYaxis().SetTitle('Data/Pred.')
    dummy_ratio.Draw("AXISSAMEY")
    dummy_ratio.Draw("AXISSAMEX")
    dummy_ratio.Draw("AXISSAMEY+")
    dummy_ratio.Draw("AXISSAMEX+")
    if Blinded:
        for b in range(dummy_ratio.GetNbinsX()):
            dummy_ratio.SetBinContent(b+1,100)
    dummy_ratio.Draw()
    if 'ttM' in var:
        pad2.SetLogx(ROOT.kTRUE)
        dummy_ratio.GetXaxis().SetRangeUser(0.01, 2*math.ceil(xlimit))
    canvas.Print(folder+'/'+year + '/' + ch +'/'+reg+'/'+var + ".png")
    del canvas
    gc.collect()


def equal_yield_rebin(hist, nbins_new):
    # Total yield
    total = hist.Integral()
    target = total / nbins_new
    edges = []
    cumulative = 0.0
    # First edge
    edges.append(hist.GetBinLowEdge(1))
    for i in range(1, hist.GetNbinsX() + 1):
        cumulative += hist.GetBinContent(i)
        if cumulative >= target:
            # Add upper edge of this bin
            edges.append(hist.GetBinLowEdge(i+1))
            cumulative = 0.0
    # Ensure last edge is included
    if edges[-1] != hist.GetBinLowEdge(hist.GetNbinsX()+1):
        edges.append(hist.GetBinLowEdge(hist.GetNbinsX()+1))
    # Convert to array (needed by ROOT)
    import array
    edges_array = array.array('d', edges)
    # Rebin
    new_hist = hist.Rebin(len(edges_array)-1, hist.GetName()+"_rebin", edges_array)

    edges = []
    xaxis = new_hist.GetXaxis()
    for i in range(1, xaxis.GetNbins() + 1):
        edges.append(xaxis.GetBinLowEdge(i))
    # add last upper edge
    edges.append(xaxis.GetBinUpEdge(xaxis.GetNbins()))
    print(edges)

    return new_hist

def comparePlot(hists, names, var="sample", varname="v"):
    canvas = ROOT.TCanvas("v", "v", 50, 50, 865, 780)
    canvas.SetGrid()
    canvas.SetBottomMargin(0.17)

    pad1 = ROOT.TPad("pad1", "pad1", 0, 0.0, 1, 0.99, 0)
    pad1.Draw()
    pad1.SetBottomMargin(0.1)
    pad1.SetLeftMargin(0.1)
    pad1.SetRightMargin(0.1)
    pad1.SetFillStyle(0)
    pad1.SetLogx(False)
    pad1.SetLogy(False)
    pad1.cd()

    legend = ROOT.TLegend(0.35, 0.6, 0.7, 0.88)
    legend.SetBorderSize(0)
    legend.SetTextFont(42)
    legend.SetTextSize(0.025)

    # Check whether we are plotting efficiencies
    is_eff = hists[0].InheritsFrom("TEfficiency")

    if is_eff:
        # Draw first efficiency
        hists[0].SetTitle("")
        hists[0].SetLineColor(1)
        hists[0].SetMarkerColor(1)
        hists[0].SetMarkerStyle(20)
        hists[0].Draw("AP")

        ROOT.gPad.Update()

        graph = hists[0].GetPaintedGraph()
        graph.SetTitle("")
        graph.GetXaxis().SetTitle(varname)
        graph.GetYaxis().SetTitle("Efficiency")
        #graph.GetXaxis().SetLimits(0, 1)
        graph.GetYaxis().SetRangeUser(0.2, 1.6)

    else:
        # Draw first histogram
        #pad1.SetLogy(True)
        hists[0].SetTitle("")
        if hists[0].GetMaximum()<2:
            pad1.SetLogy(True)
            hists[0].GetYaxis().SetRangeUser(1e-5, 1)
            for h in hists:
                h.SetFillColor(0)
#        hists[0].GetXaxis().SetRangeUser(0, 1)
        hists[0].GetYaxis().SetTitle("A.U.")
        hists[0].GetXaxis().SetTitle(varname)
        hists[0].SetLineWidth(2)
        hists[0].SetLineColor(1)
        hists[0].Draw("HIST")

    legend.AddEntry(hists[0], names[0], "L")

    # Draw remaining objects
    for i in range(1, len(hists)):
        color = i + 1

        if is_eff:
            hists[i].SetLineColor(color)
            hists[i].SetMarkerColor(color)
            hists[i].SetMarkerStyle(20)
            hists[i].Draw("P SAME")
        else:
            hists[i].SetLineWidth(2)
            hists[i].SetLineColor(color)
            hists[i].Draw("HIST SAME")

        legend.AddEntry(hists[i], names[i], "L")

    legend.Draw()

    if not is_eff:
        hists[0].Draw("AXISSAMEY+")

    canvas.SaveAs(var + ".png")

    del canvas
    gc.collect()




def comparePlotWithRatio(hists, names, var="sample", varname="v"):
    canvas = ROOT.TCanvas("v", "v", 50, 50, 865, 780)
    canvas.SetGrid()
    canvas.SetBottomMargin(0.17)

    pad1 = ROOT.TPad("pad1", "pad1", 0, 0.50, 1, 0.99, 0)
    pad1.Draw()
    pad1.SetBottomMargin(0.1)
    pad1.SetLeftMargin(0.1)
    pad1.SetRightMargin(0.1)
    pad1.SetFillStyle(0)
    pad1.SetLogx(False)
    pad1.SetLogy(False)
    pad2 = ROOT.TPad("pad2", "pad2", 0, 0, 1, 0.48, 0)
    pad2.Draw()    
    pad1.cd()

    legend = ROOT.TLegend(0.75, 0.7, 0.9, 0.88)
    legend.SetBorderSize(0)
    legend.SetTextFont(42)
    legend.SetTextSize(0.045)

    # Check whether we are plotting efficiencies
    is_eff = hists[0].InheritsFrom("TEfficiency")

    if is_eff:
        # Draw first efficiency
        hists[0].SetTitle("")
        hists[0].SetLineColor(1)
        hists[0].SetMarkerColor(1)
        hists[0].SetMarkerStyle(20)
        hists[0].Draw("AP")

        ROOT.gPad.Update()

        graph = hists[0].GetPaintedGraph()
        graph.SetTitle("")
        graph.GetXaxis().SetTitle(varname)
        #graph.GetXaxis().SetLimits(0, 1)
        graph.GetYaxis().SetRangeUser(0.7, 1.3)

    else:
        # Draw first histogram
#        pad1.SetLogy(True)
        hists[0].SetTitle("")
#        hists[0].GetYaxis().SetRangeUser(1e-5, 1)
#        hists[0].GetXaxis().SetRangeUser(0, 1)
        hists[0].GetYaxis().SetTitle("A.U.")
        hists[0].GetXaxis().SetTitle(varname)
        hists[0].SetLineWidth(2)
        hists[0].SetLineColor(1)
        hists[0].SetFillColor(0)
        hists[0].Draw("HIST")

    legend.AddEntry(hists[0], names[0], "L")

    # Draw remaining objects
    for i in range(1, len(hists)):
        color = i + 1

        if is_eff:
            hists[i].SetLineColor(color)
            hists[i].SetMarkerColor(color)
            hists[i].SetMarkerStyle(20)
            hists[i].Draw("P SAME")
        else:
            hists[i].SetLineWidth(2)
            hists[i].SetLineColor(color)
            hists[i].SetFillColor(0)
            hists[i].Draw("HIST SAME")

        legend.AddEntry(hists[i], names[i], "L")

    legend.Draw()

    if not is_eff:
        hists[0].Draw("AXISSAMEY+")
        pad2.cd()
        for i in range(1, len(hists)):
            CP= hists[i].Clone()
            CP.SetTitle("Ratio/SF")
            CP.Divide(hists[0])
            CP.GetYaxis().SetRangeUser(0, 1.2)
            CP.Draw("P SAME")
            CP.Draw("AXISSAMEY+")
    else:
        hists[0].Draw("AXISSAMEY+")
        pad2.cd()
        pEff = getScaleFactor(hists[0],hists[1]);
        pEff.SetLineWidth(2)
        pEff.SetLineColor(2)
        pEff.Draw("E SAME")
        pEff.SetTitle(names[0]+"/"+names[1])
        pEff.GetYaxis().SetRangeUser(0.8, 1.2)
        pEff.Draw("P SAME")
        pEff.Draw("AXISSAMEY+")


    canvas.SaveAs(var + ".png")

    del canvas
    gc.collect()



def get2DScaleFactorAndEfficiencies(h2_data_num, h2_data_den, h2_mc_num, h2_mc_den, name_prefix="eff2D"):
    """
    Calculates 2D efficiencies for Data and MC and generates a Scale Factor TH2D (Data / MC).
    Safely handles weighted MC and avoids TEfficiency null-pointer issues.
    """
    # 1. Clone denominator TH2Ds to guarantee valid output histogram structures
    h2_eff_data = h2_data_den.Clone(f"{name_prefix}_data")
    h2_eff_data.Reset()
    h2_eff_data.SetTitle("Data Efficiency")
    h2_eff_data.SetDirectory(0)

    h2_eff_mc = h2_mc_den.Clone(f"{name_prefix}_mc")
    h2_eff_mc.Reset()
    h2_eff_mc.SetTitle("MC Efficiency")
    h2_eff_mc.SetDirectory(0)

    h2_sf = h2_data_den.Clone(f"{name_prefix}_sf")
    h2_sf.Reset()
    h2_sf.SetTitle("Scale Factor (Data / MC)")
    h2_sf.SetDirectory(0)

    # 2. Safely initialize TEfficiency objects if inputs pass consistency checks
    eff_data = ROOT.TEfficiency(h2_data_num, h2_data_den) if ROOT.TEfficiency.CheckConsistency(h2_data_num, h2_data_den) else None
    eff_mc   = ROOT.TEfficiency(h2_mc_num, h2_mc_den)   if ROOT.TEfficiency.CheckConsistency(h2_mc_num, h2_mc_den)   else None

    nbinsX = h2_sf.GetNbinsX()
    nbinsY = h2_sf.GetNbinsY()

    for ix in range(1, nbinsX + 1):
        for iy in range(1, nbinsY + 1):
            # --- Data Efficiency ---
            if eff_data:
                gbin = eff_data.GetGlobalBin(ix, iy)
                data_eff = eff_data.GetEfficiency(gbin)
                err_data = 0.5 * (eff_data.GetEfficiencyErrorLow(gbin) + eff_data.GetEfficiencyErrorUp(gbin))
            else:
                den = h2_data_den.GetBinContent(ix, iy)
                num = h2_data_num.GetBinContent(ix, iy)
                data_eff = num / den if den > 0 else 0.0
                err_data = (data_eff * (1.0 - data_eff) / den)**0.5 if den > 0 and 0 <= data_eff <= 1 else 0.0

            # --- MC Efficiency ---
            if eff_mc:
                gbin = eff_mc.GetGlobalBin(ix, iy)
                mc_eff = eff_mc.GetEfficiency(gbin)
                err_mc = 0.5 * (eff_mc.GetEfficiencyErrorLow(gbin) + eff_mc.GetEfficiencyErrorUp(gbin))
            else:
                # Fallback for weighted MC where TEfficiency fails
                den = h2_mc_den.GetBinContent(ix, iy)
                num = h2_mc_num.GetBinContent(ix, iy)
                mc_eff = num / den if den > 0 else 0.0
                err_num = h2_mc_num.GetBinError(ix, iy)
                err_den = h2_mc_den.GetBinError(ix, iy)
                err_mc = mc_eff * ((err_num / num)**2 + (err_den / den)**2)**0.5 if num > 0 and den > 0 else 0.0

            # Set efficiency values
            h2_eff_data.SetBinContent(ix, iy, data_eff)
            h2_eff_data.SetBinError(ix, iy, err_data)

            h2_eff_mc.SetBinContent(ix, iy, mc_eff)
            h2_eff_mc.SetBinError(ix, iy, err_mc)

            # --- Scale Factor ---
            if mc_eff > 0 and data_eff > 0:
                sf = data_eff / mc_eff
                err_sf = sf * ((err_data / data_eff)**2 + (err_mc / mc_eff)**2)**0.5
                h2_sf.SetBinContent(ix, iy, sf)
                h2_sf.SetBinError(ix, iy, err_sf)

    return h2_eff_data, h2_eff_mc, h2_sf

def draw2DEfficiencyMaps(h2_data, h2_mc, h2_sf,
                         x_title="p_{T} [GeV]", y_title="#eta",
                         out_name="efficiency_2d_maps", text_format="4.2f"):
    """
    Draws a 3-panel canvas comparing Data Efficiency, MC Efficiency, and Scale Factor in 2D.
    """
    ROOT.gStyle.SetOptStat(0)
    ROOT.gStyle.SetPaintTextFormat(text_format)
    ROOT.gStyle.SetPalette(ROOT.kBird)  # Color palette (kBird, kViridis, or kTemperatureMap)

    canvas = ROOT.TCanvas("c_2d_eff", "2D Efficiency and SF Maps", 1800, 550)
    canvas.Divide(3, 1)

    hists = [h2_data, h2_mc, h2_sf]
    titles = ["Data Efficiency", "MC Efficiency", "Scale Factor (Data / MC)"]
    z_ranges = [(0.5, 1.02), (0.5, 1.02), (0.8, 1.2)]  # Custom Z-axis limits for eff vs SF

    for i in range(3):
        pad = canvas.cd(i + 1)
        pad.SetLeftMargin(0.14)
        pad.SetRightMargin(0.16)  # Margin space for Z-axis colorbar
        pad.SetBottomMargin(0.14)
        pad.SetTopMargin(0.10)
        pad.SetLogx(ROOT.kTRUE)

        h = hists[i]
        h.SetTitle(titles[i])
        h.GetXaxis().SetTitle(x_title)
        h.GetYaxis().SetTitle(y_title)

        # Axis label and title sizing
        for axis in [h.GetXaxis(), h.GetYaxis(), h.GetZaxis()]:
            axis.SetTitleSize(0.045)
            axis.SetLabelSize(0.040)
        h.GetYaxis().SetTitleOffset(1.2)
        h.GetXaxis().SetTitleOffset(1.1)

        # Set Z-axis range
        zmin, zmax = z_ranges[i]
        h.SetMinimum(zmin)
        h.SetMaximum(zmax)

        # "COLZ TEXT" prints heatmap colors with bin values overlaid
        h.Draw("COLZ TEXT")

    canvas.Update()
    canvas.SaveAs(f"{out_name}.png")
    canvas.SaveAs(f"{out_name}.pdf")
    return canvas


import ROOT

def get2DEfficiency(h2_num, h2_den, name="eff2D", title="MC Efficiency"):
    """
    Calculates a single 2D efficiency TH2D from numerator and denominator histograms.
    Safely handles weighted MC and avoids TEfficiency null-pointer issues.
    """
    h2_eff = h2_den.Clone(name)
    h2_eff.Reset()
    h2_eff.SetTitle(title)
    h2_eff.SetDirectory(0)

    eff = (
        ROOT.TEfficiency(h2_num, h2_den)
        if ROOT.TEfficiency.CheckConsistency(h2_num, h2_den)
        else None
    )

    for ix in range(1, h2_eff.GetNbinsX() + 1):
        for iy in range(1, h2_eff.GetNbinsY() + 1):
            if eff:
                gbin = eff.GetGlobalBin(ix, iy)
                val = eff.GetEfficiency(gbin)
                err = 0.5 * (eff.GetEfficiencyErrorLow(gbin) + eff.GetEfficiencyErrorUp(gbin))
            else:
                den = h2_den.GetBinContent(ix, iy)
                num = h2_num.GetBinContent(ix, iy)
                val = num / den if den > 0 else 0.0
                err_num = h2_num.GetBinError(ix, iy)
                err_den = h2_den.GetBinError(ix, iy)
                err = (
                    val * ((err_num / num) ** 2 + (err_den / den) ** 2) ** 0.5
                    if num > 0 and den > 0
                    else 0.0
                )

            h2_eff.SetBinContent(ix, iy, val)
            h2_eff.SetBinError(ix, iy, err)

    return h2_eff


def draw2DEfficiencyMap(h2_eff, title="MC Efficiency",
                        x_title="p_{T} [GeV]", y_title="#eta",
                        z_range=(0.5, 1.02),
                        out_name="efficiency_2d_map", text_format="4.2f"):
    """
    Draws a single 2D efficiency heatmap matching the styling of draw2DEfficiencyMaps.
    """
    ROOT.gStyle.SetOptStat(0)
    ROOT.gStyle.SetPaintTextFormat(text_format)
    ROOT.gStyle.SetPalette(ROOT.kBird)

    # Use a unique canvas name per output to avoid ROOT overwriting warnings in loops
    canvas = ROOT.TCanvas(f"c_{out_name}", title, 750, 600)
    canvas.SetLeftMargin(0.14)
    canvas.SetRightMargin(0.16)
    canvas.SetBottomMargin(0.14)
    canvas.SetTopMargin(0.10)

    h2_eff.SetTitle(title)
    h2_eff.GetXaxis().SetTitle(x_title)
    h2_eff.GetYaxis().SetTitle(y_title)

    for axis in [h2_eff.GetXaxis(), h2_eff.GetYaxis(), h2_eff.GetZaxis()]:
        axis.SetTitleSize(0.045)
        axis.SetLabelSize(0.040)
    h2_eff.GetYaxis().SetTitleOffset(1.2)
    h2_eff.GetXaxis().SetTitleOffset(1.1)

    zmin, zmax = z_range
    h2_eff.SetMinimum(zmin)
    h2_eff.SetMaximum(zmax)

    h2_eff.Draw("COLZ TEXT")

    canvas.Update()
    canvas.SaveAs(f"{out_name}.png")
    canvas.SaveAs(f"{out_name}.pdf")
    return canvas

import ROOT

def getValidHistogramAndBounds(eff_list):
    """
    Finds a non-default total histogram and determines the true X min/max bounds.
    """
    ref_hist = None
    xmin, xmax = 0.0, 10.0

    # 1. Try finding a populated, non-default [0, 10] histogram
    for eff in eff_list:
        h = eff.GetTotalHistogram()
        if h and h.GetNbinsX() > 0:
            h_xmin = h.GetXaxis().GetXmin()
            h_xmax = h.GetXaxis().GetXmax()
            if not (h_xmin == 0.0 and h_xmax == 10.0):
                ref_hist = h
                xmin, xmax = h_xmin, h_xmax
                break

    # 2. Fallback to point coordinates if all histograms use default [0, 10]
    if ref_hist is None:
        all_x = []
        for eff in eff_list:
            gr = eff.CreateGraph()
            for i in range(gr.GetN()):
                all_x.append(gr.GetPointX(i))
        if all_x:
            xmin, xmax = min(all_x), max(all_x)
        ref_hist = eff_list[0].GetTotalHistogram()

    return ref_hist, xmin, xmax


import ROOT

def makeSafeTEfficiency(h_pass, h_total, name="eff"):
    """
    Creates a ROOT.TEfficiency object safely by sanitizing all bins 
    (including underflow bin 0 and overflow bin N+1).
    """
    h_pass_clean = h_pass.Clone(f"{name}_pass_clean")
    h_total_clean = h_total.Clone(f"{name}_total_clean")

    h_pass_clean.SetDirectory(0)
    h_total_clean.SetDirectory(0)

    # Ensure Sumw2 is enabled for weighted histograms
    if h_pass_clean.GetSumw2N() == 0:
        h_pass_clean.Sumw2()
    if h_total_clean.GetSumw2N() == 0:
        h_total_clean.Sumw2()

    # Loop MUST include 0 (underflow) and n_bins + 1 (overflow)
    n_bins = h_total_clean.GetNbinsX()
    for i in range(0, n_bins + 2):
        p = h_pass_clean.GetBinContent(i)
        t = h_total_clean.GetBinContent(i)

        # 1. Reset negative bin contents (common in background-subtracted data)
        if p < 0:
            p = 0.0
            h_pass_clean.SetBinContent(i, 0.0)
            h_pass_clean.SetBinError(i, 0.0)

        if t <= 0:
            h_pass_clean.SetBinContent(i, 0.0)
            h_pass_clean.SetBinError(i, 0.0)
            h_total_clean.SetBinContent(i, 0.0)
            h_total_clean.SetBinError(i, 0.0)
            continue

        # 2. Clamp pass to total if p > t due to weighting or rounding
        if p > t:
            bin_name = "underflow" if i == 0 else ("overflow" if i == n_bins + 1 else f"bin {i}")
            print(f"[FIX] {name} {bin_name}: pass ({p:.2f}) > total ({t:.2f}). Clamping pass to total.")
            h_pass_clean.SetBinContent(i, t)

    # 3. Verify consistency (including weighted check 'w')
    if ROOT.TEfficiency.CheckConsistency(h_pass_clean, h_total_clean, "w"):
        eff = ROOT.TEfficiency(h_pass_clean, h_total_clean)
        eff.SetUseWeightedEvents()
        return eff
    elif ROOT.TEfficiency.CheckConsistency(h_pass_clean, h_total_clean):
        eff = ROOT.TEfficiency(h_pass_clean, h_total_clean)
        return eff
    else:
        # Fallback: force manual copy if strict validation still fails
        print(f"[WARNING] Manual override applied for '{name}'.")
        for i in range(0, n_bins + 2):
            if h_pass_clean.GetBinContent(i) > h_total_clean.GetBinContent(i):
                h_pass_clean.SetBinContent(i, h_total_clean.GetBinContent(i) * 0.999)
        eff = ROOT.TEfficiency(h_pass_clean, h_total_clean)
        eff.SetUseWeightedEvents()
        return eff


def getScaleFactor(effData, effMC, name="hSF"):
    """Computes Scale Factor (Data / MC) using the valid reference histogram binning."""
    # Pick whichever object has a valid binning histogram
    total_hist = effData.GetTotalHistogram()
    if total_hist.GetXaxis().GetXmin() == 0.0 and total_hist.GetXaxis().GetXmax() == 10.0:
        total_hist = effMC.GetTotalHistogram()

    nBins = total_hist.GetNbinsX()
    hSF = total_hist.Clone(name)
    hSF.Reset()
    hSF.SetDirectory(0)

    for i in range(1, nBins + 1):
        data = effData.GetEfficiency(i)
        mc = effMC.GetEfficiency(i)
        if mc <= 0 or data <= 0:
            hSF.SetBinContent(i, 0)
            hSF.SetBinError(i, 0)
            continue
        sf = data / mc
        errData = max(effData.GetEfficiencyErrorLow(i), effData.GetEfficiencyErrorUp(i))
        errMC = max(effMC.GetEfficiencyErrorLow(i), effMC.GetEfficiencyErrorUp(i))
        errSF = sf * ((errData / data)**2 + (errMC / mc)**2)**0.5

        hSF.SetBinContent(i, sf)
        hSF.SetBinError(i, errSF)
    return hSF


def drawEfficiencyPlot(eff_list, names, folder="eff",varname="v", out_name="efficiency_plot", tex="",
                       y_min=0.0, y_max=1.1, sf_min=0.7, sf_max=1.1):

    if not os.path.exists("eff"):
       os.makedirs("eff")    
    if not os.path.exists("eff/"+folder):
       os.makedirs("eff/"+folder)       

    for name, eff in zip(names, eff_list):
        print(f"[DEBUG] Dataset: {name}")
        print(f"  - Total Histogram Entries: {eff.GetTotalHistogram().GetEntries()}")
        gr_test = eff.CreateGraph()
        print(f"  - TGraph Point Count: {gr_test.GetN()}")

    # Retrieve true binning histogram and X limits dynamically
    total_hist, xmin, xmax = getValidHistogramAndBounds(eff_list)

    colors = [ROOT.kBlack, ROOT.kRed + 1, ROOT.kBlue + 1, ROOT.kGreen + 2, ROOT.kMagenta + 1]
    markers = [20, 21, 22, 23, 33]

    canvas = ROOT.TCanvas("c_eff", "Efficiency Canvas", 800, 800)

    # Top Pad (70%)
    pad1 = ROOT.TPad("pad1", "pad1", 0.0, 0.30, 1.0, 1.0)
    pad1.SetBottomMargin(0.02)
    pad1.SetTopMargin(0.08)
    pad1.SetLeftMargin(0.14)
    pad1.SetRightMargin(0.05)
    pad1.SetGrid()
    pad1.Draw()

    # Bottom Pad (30%)
    pad2 = ROOT.TPad("pad2", "pad2", 0.0, 0.0, 1.0, 0.30)
    pad2.SetTopMargin(0.02)
    pad2.SetBottomMargin(0.35)
    pad2.SetLeftMargin(0.14)
    pad2.SetRightMargin(0.05)
    pad2.SetGrid()
    pad2.Draw()

    graphs = []
    legend = ROOT.TLegend(0.2, 0.2, 0.5, 0.5)
    legend.SetBorderSize(0)
    legend.SetFillStyle(0)
    legend.SetTextFont(43)
    legend.SetTextSize(18)

    Label = ROOT.TLatex(0.38,0.53,tex)
    Label.SetTextSize(0.035)
    Label.SetNDC()
    Label.SetTextFont(61)
    Label.Draw()

    for i, eff in enumerate(eff_list):
        gr = eff.CreateGraph()
        color = colors[i % len(colors)]
        marker = markers[i % len(markers)]

        gr.SetLineColor(color)
        gr.SetLineWidth(2)
        gr.SetMarkerColor(color)
        gr.SetMarkerStyle(marker)
        gr.SetMarkerSize(1.2)

        graphs.append(gr)
        legend.AddEntry(gr, names[i], "pe")

    # --- Upper Pad Rendering ---
    pad1.cd()

    h_frame1 = total_hist.Clone("h_frame1")
    h_frame1.Reset("ICESM")
    h_frame1.SetTitle("")
    h_frame1.SetMinimum(y_min)
    h_frame1.SetMaximum(y_max)

    h_frame1.GetYaxis().SetTitle("Efficiency")
    h_frame1.GetYaxis().SetTitleFont(43)
    h_frame1.GetYaxis().SetTitleSize(22)
    h_frame1.GetYaxis().SetTitleOffset(1.6)
    h_frame1.GetYaxis().SetLabelFont(43)
    h_frame1.GetYaxis().SetLabelSize(18)

    h_frame1.GetXaxis().SetLabelSize(0)
    h_frame1.GetXaxis().SetTitleSize(0)

    h_frame1.Draw()
    h_frame1.Draw("AXISSAMEY+")
    h_frame1.Draw("AXISSAMEX+")    

    for gr in graphs:
        gr.Draw("PZ SAME")

    legend.Draw()

    # --- Lower Pad Rendering (Scale Factor) ---
    pad2.cd()

    hSF = getScaleFactor(eff_list[0], eff_list[1], "hSF")
    hSF.SetTitle("")
    hSF.SetLineColor(colors[0])
    hSF.SetMarkerColor(colors[0])
    hSF.SetMarkerStyle(20)
    hSF.SetMarkerSize(1.0)
    hSF.SetLineWidth(2)

    hSF.GetYaxis().SetRangeUser(sf_min, sf_max)
    hSF.GetXaxis().SetLimits(xmin, xmax)
    hSF.GetXaxis().SetRangeUser(xmin, xmax)

    sf_title = f"{names[0]} / {names[1]}" if len(names) >= 2 else "Scale Factor"
    hSF.GetYaxis().SetTitle(sf_title)
    hSF.GetYaxis().SetNdivisions(505)
    hSF.GetYaxis().SetTitleFont(43)
    hSF.GetYaxis().SetTitleSize(20)
    hSF.GetYaxis().SetTitleOffset(1.6)
    hSF.GetYaxis().SetLabelFont(43)
    hSF.GetYaxis().SetLabelSize(18)

    hSF.GetXaxis().SetTitle(varname)
    hSF.GetXaxis().SetTitleFont(43)
    hSF.GetXaxis().SetTitleSize(22)
    hSF.GetXaxis().SetTitleOffset(1.2)
    hSF.GetXaxis().SetLabelFont(43)
    hSF.GetXaxis().SetLabelSize(18)

    hSF.Draw("E0 P")

    ref_line = ROOT.TLine(xmin, 1.0, xmax, 1.0)
    ref_line.SetLineColor(ROOT.kGray + 2)
    ref_line.SetLineStyle(2)
    ref_line.SetLineWidth(2)
    ref_line.Draw("SAME")

    hSF.Draw("E0 P SAME")
    hSF.Draw("AXISSAMEY+")
    hSF.Draw("AXISSAMEX+")    

    pad1.Update()
    pad2.Update()
    canvas.Update()
    canvas.SaveAs(f"eff/{folder}/{out_name}.png")
    canvas.SaveAs(f"eff/{folder}/{out_name}.pdf")

    canvas.h_frame1 = h_frame1
    canvas.graphs = graphs
    canvas.hSF = hSF
    canvas.ref_line = ref_line
    return canvas


def get1DEfficiency(h1_num, h1_den, name="eff1D", title="MC Efficiency"):
    """
    Calculates a 1D efficiency TGraphAsymmErrors from TH1 numerator and denominator.
    Uses TEfficiency for asymmetric binomial errors, with a weighted-MC fallback.
    """
    use_teff = ROOT.TEfficiency.CheckConsistency(h1_num, h1_den)
    if use_teff:
        eff = ROOT.TEfficiency(h1_num, h1_den)
    else:
        # Fallback for NLO weighted MC where negative weights cause num > den in a bin
        h_ratio = h1_num.Clone(f"{name}_tmp")
        h_ratio.SetDirectory(0)
        h_ratio.Sumw2()
        h_ratio.Divide(h1_num, h1_den, 1.0, 1.0, "B")

    xaxis = h1_den.GetXaxis()
    nbins = h1_den.GetNbinsX()
    gr = ROOT.TGraphAsymmErrors(nbins)
    gr.SetName(name)
    gr.SetTitle(title)

    for ix in range(1, nbins + 1):
        x = xaxis.GetBinCenter(ix)
        ex_low = x - xaxis.GetBinLowEdge(ix)
        ex_high = xaxis.GetBinUpEdge(ix) - x

        if use_teff:
            val = eff.GetEfficiency(ix)
            ey_low = eff.GetEfficiencyErrorLow(ix)
            ey_high = eff.GetEfficiencyErrorUp(ix)
        else:
            val = h_ratio.GetBinContent(ix)
            ey_low = h_ratio.GetBinError(ix)
            ey_high = ey_low

        pt_idx = ix - 1  # TGraph points are 0-indexed
        gr.SetPoint(pt_idx, x, val)
        gr.SetPointError(pt_idx, ex_low, ex_high, ey_low, ey_high)

    # Store histogram axis limits so the plot matches the exact pT range
    gr._xmin = xaxis.GetXmin()
    gr._xmax = xaxis.GetXmax()
    return gr

def draw1DEfficiencyPlot(gr_eff, title="MC Efficiency",
                         x_title="p_{T} [GeV]", y_title="Efficiency",
                         y_range=(0.0, 1.12),
                         out_name="efficiency_1d_pt"):
    """
    Draws a publication-style 1D efficiency plot vs. pT.
    """
    ROOT.gStyle.SetOptStat(0)
    ROOT.gStyle.SetGridStyle(3)
    ROOT.gStyle.SetGridColor(ROOT.kGray + 1)

    canvas = ROOT.TCanvas(f"c_{out_name}", title, 800, 620)
    canvas.SetLeftMargin(0.14)
    canvas.SetRightMargin(0.05)
    canvas.SetBottomMargin(0.13)
    canvas.SetTopMargin(0.09)
    canvas.SetGridx()
    canvas.SetGridy()
    canvas.SetTickx(1)
    canvas.SetTicky(1)

    # Marker and line styling
    color = ROOT.kAzure + 2
    gr_eff.SetTitle(title)
    gr_eff.SetMarkerStyle(20)       # Solid circle
    gr_eff.SetMarkerSize(1.2)
    gr_eff.SetMarkerColor(color)
    gr_eff.SetLineColor(color)
    gr_eff.SetLineWidth(2)

    # "APZ": Axis + Points with error bars, no end-caps on bin-width bars
    gr_eff.Draw("APZ")

    # Configure axes
    xaxis = gr_eff.GetXaxis()
    yaxis = gr_eff.GetYaxis()
    xaxis.SetTitle(x_title)
    yaxis.SetTitle(y_title)

    for axis in (xaxis, yaxis):
        axis.SetTitleSize(0.045)
        axis.SetLabelSize(0.040)
    xaxis.SetTitleOffset(1.15)
    yaxis.SetTitleOffset(1.30)

    if hasattr(gr_eff, "_xmin") and hasattr(gr_eff, "_xmax"):
        xaxis.SetLimits(gr_eff._xmin, gr_eff._xmax)

    ymin, ymax = y_range
    yaxis.SetRangeUser(ymin, ymax)

    # Draw a subtle dashed reference line at Efficiency = 1.0
    if ymin < 1.0 <= ymax:
        xmin = xaxis.GetXmin()
        xmax = xaxis.GetXmax()
        line = ROOT.TLine(xmin, 1.0, xmax, 1.0)
        line.SetLineStyle(2)
        line.SetLineColor(ROOT.kGray + 2)
        line.SetLineWidth(1)
        line.Draw("SAME")
        canvas._ref_line = line  # Prevent Python GC from deleting the line

    canvas.Update()
    canvas.SaveAs(f"{out_name}.png")
    canvas.SaveAs(f"{out_name}.pdf")
    return canvas




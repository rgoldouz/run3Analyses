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
from my_utils import *
import ctypes

def eff(h,wp,name):
    total = h.Integral()           # Total integral (excluding under/overflow)
    target = wp * total
    cumulative = 0.0
    bin_num = h.GetNbinsX()
    for i in range(h.GetNbinsX(), 0, -1):
        cumulative += h.GetBinContent(i)
        if cumulative >= target:
            bin_num = i
            break
    
    print(f"Bin number: {bin_num}")
    print(f"Bin low edge: {h.GetBinLowEdge(bin_num)}")
    print(f"Bin center: {h.GetBinCenter(bin_num)}")
    print(f"Tail integral: {cumulative}")


SFhists=[]
nameyear='2024'
leptonEffType=["mu_dxydz","mu_trigger","mu_iso","ele_triggerSeeded","ele_triggerUnseeded","ele_triggerSingle","ele_iso"]
leptonEffName={"mu_dxydz":'Muon dxy+dz eff.', "mu_trigger":'Muon trigger eff.', "mu_iso":'Muon isolation eff.', "ele_triggerSeeded":'Electron trigger eff. (L1 seeded)',"ele_triggerUnseeded":'Electron trigger eff. (L1 unseeded)',"ele_triggerSingle":'Electron trigger eff. (single ele)',"ele_iso":'Electron isolation eff.'}
leptonEffvars = ["leptonEffPt","leptonEffEta"]
fileData = ROOT.TFile.Open(HistAddress + nameyear + '_data.root')
fileMC = ROOT.TFile.Open(HistAddress + nameyear + '_DY.root')
for var in leptonEffvars:
    for eff in leptonEffType:
        effData_num = fileData.Get('leptonEff/'+eff+'_num_'+var)
        effMC_num = fileMC.Get('leptonEff/'+eff+'_num_'+var)
        effData_den = fileData.Get('leptonEff/'+eff+'_den_'+var)
        effMC_den = fileMC.Get('leptonEff/'+eff+'_den_'+var)    
        effMC = ROOT.TEfficiency(effMC_num,effMC_den)
        effData = ROOT.TEfficiency(effData_num,effData_den)
#        comparePlotWithRatio([effData,effMC],["Data", "MC"],eff+"_"+var, var)
        drawEfficiencyPlot([effData,effMC],["Data", "MC"],"lepton",var,nameyear+"_"+eff+"_"+var, leptonEffName[eff])
        mySF=getScaleFactor(effData, effMC, nameyear+"_"+eff+"_"+var)
        SFhists.append(mySF)


for eff in leptonEffType:    
    var='leptonEffPtEta'
    h2_data_num = fileData.Get('leptonEff/'+eff+'_num_'+var)
    h2_mc_num = fileMC.Get('leptonEff/'+eff+'_num_'+var)
    h2_data_den = fileData.Get('leptonEff/'+eff+'_den_'+var)
    h2_mc_den = fileMC.Get('leptonEff/'+eff+'_den_'+var)    
    # 1. Compute 2D efficiencies and Scale Factor
    h2_eff_data, h2_eff_mc, h2_sf = get2DScaleFactorAndEfficiencies(
        h2_data_num, h2_data_den,
        h2_mc_num, h2_mc_den
    )
    h2_sf.SetName(f"{nameyear}_{eff}_sf_2d")
    SFhists.append(h2_sf)
    # 2. Draw 2D efficiency and SF maps side-by-side
    c = draw2DEfficiencyMaps(
        h2_eff_data, h2_eff_mc, h2_sf,
        x_title="p_{T} [GeV]",
        y_title="|#eta|",
        out_name=eff+"_sf_2d"
    )
    
myfile = ROOT.TFile( 'lepSF.root', 'RECREATE')
for H in SFhists:
    H.Write()
myfile.Close()    


os.system('tar -cvf eff.tar eff')

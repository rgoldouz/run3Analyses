import ROOT
ROOT.gROOT.SetBatch(ROOT.kTRUE)
ROOT.gROOT.ProcessLine("gErrorIgnoreLevel = 1;")
ROOT.TH1.AddDirectory(ROOT.kFALSE)
ROOT.gStyle.SetOptStat(0)
from ROOT import TMVA, TFile, TCanvas, TGraph, TH1F, TH2F
import math
import gc
import sys
import numpy as np
import copy
import os
def drawGraph(hist,Fname, ch = "channel", reg = "region", var="sample", varname="v"):
    Fol = 'MVAhists'
    if not os.path.exists(Fol):
       os.makedirs(Fol)
    if not os.path.exists(Fol + '/' + ch):
       os.makedirs(Fol + '/' + ch)
    if not os.path.exists(Fol + '/' + ch +'/'+reg):
       os.makedirs(Fol + '/' + ch +'/'+reg)
    canvas = ROOT.TCanvas(ch+reg+var,ch+reg+var,50,50,865,780)
    canvas.SetGrid();
    canvas.SetBottomMargin(0.17)
    canvas.cd()
    for h in range(len(hist)):
        hist[h].SetLineColor(h+1)
        hist[h].SetFillColor(0)
        hist[h].SetLineWidth(2)
    hist[0].Draw("");
    hist[0].SetTitle("")
    hist[0].GetXaxis().SetTitle('Signal efficiency')
    hist[0].GetYaxis().SetTitle('Background rejection')
    for h in range(len(hist)):
        hist[h].Draw("same");
    legend = ROOT.TLegend(0.2,0.2,0.4,0.4)
    legend.SetBorderSize(0)
    legend.SetTextFont(42)
    legend.SetTextSize(0.03)
    for num in range(0,len(hist)):
        legend.AddEntry(hist[num],Fname[num],'lep')
    legend.Draw("same")
    canvas.Print(Fol + '/' + ch +'/'+reg+'/'+var + ".png")
    del canvas
    gc.collect()

def draw2dHist(hist,Fname, ch = "channel", reg = "region", var="sample", varname="v"):
    Fol = 'MVAhists'
    if not os.path.exists(Fol):
       os.makedirs(Fol)
    if not os.path.exists(Fol + '/' + ch):
       os.makedirs(Fol + '/' + ch)
    if not os.path.exists(Fol + '/' + ch +'/'+reg):
       os.makedirs(Fol + '/' + ch +'/'+reg)
    canvas = ROOT.TCanvas(ch+reg+var,ch+reg+var,50,50,865,780)
    canvas.SetGrid();
    canvas.SetBottomMargin(0.17)
    canvas.cd()
    hist.GetYaxis().SetLabelSize(0.025)
    hist.GetXaxis().SetLabelSize(0.025)
    hist.Draw("colz");
    canvas.Print(Fol + '/' + ch +'/'+reg+'/'+var + ".png")
    del canvas
    gc.collect()

def compareHists(hists,Fnames, ch = "channel", reg = "region", var="sample", varname="v"):
    Fol = 'MVAhists'
    if not os.path.exists(Fol):
       os.makedirs(Fol)
    if not os.path.exists(Fol + '/' + ch):
       os.makedirs(Fol + '/' + ch)
    if not os.path.exists(Fol + '/' + ch +'/'+reg):
       os.makedirs(Fol + '/' + ch +'/'+reg)
    canvas = ROOT.TCanvas(ch+reg+var,ch+reg+var,50,50,865,780)
    canvas.SetGrid();
    canvas.SetBottomMargin(0.17)
    canvas.cd()

    pad1=ROOT.TPad("pad1", "pad1", 0.05, 0.05, 0.85, 0.99 , 0)#used for the hist plot
    pad2=ROOT.TPad("pad2", "pad2", 0.79, 0.2, 0.99, 0.99 , 0)#used for the hist plot
    pad1.Draw()
    pad2.Draw()
    pad1.cd()

    pad1.SetLogx(ROOT.kFALSE)
    pad1.SetLogy(ROOT.kTRUE)
    maxH=0
    for H in range(len(hists)):
        if hists[H].GetMaximum()>maxH:
            maxH=hists[H].GetMaximum()
#        hists[H].SetLineColor(colors[H])
        if 'Dec' in Fnames[H]:
            hists[H].SetLineStyle(2)
    y_min=0.01
    if hists[0].Integral()<2:
        y_min=0.001
    y_max=1.8* maxH
    hists[0].SetTitle("")
    hists[0].GetYaxis().SetTitle('A.U.')
    hists[0].GetXaxis().SetLabelSize(0.03)
    hists[0].GetYaxis().SetTitleOffset(0.8)
    hists[0].GetYaxis().SetTitleSize(0.05)
    hists[0].GetYaxis().SetLabelSize(0.04)
    hists[0].GetYaxis().SetRangeUser(y_min,y_max)
    hists[0].GetXaxis().SetTitle(varname)
    hists[0].Draw("Hist")
    for H in range(1,len(hists)):
        if 'Test' in Fnames[H]:
            hists[H].Draw("histESAME")
        else:
            hists[H].Draw("histSAME")
    hists[0].Draw("AXISSAMEY+")
    hists[0].Draw("AXISSAMEX+")
    label_cms="CMS"
    Label_cms = ROOT.TLatex(0.128,0.92,label_cms)
    Label_cms.SetNDC()
    Label_cms.SetTextSize(0.05)
    Label_cms.Draw()
    Label_cmsprelim = ROOT.TLatex(0.23,0.92,"Simulation")
    Label_cmsprelim.SetNDC()
    Label_cmsprelim.SetTextSize(0.04)
    Label_cmsprelim.SetTextFont(51)
    Label_cmsprelim.Draw()
    Label_lumi = ROOT.TLatex(0.6,0.92,"41.48 fb^{-1} (13 TeV)")
    Label_lumi.SetNDC()
    Label_lumi.SetTextFont(42)
    Label_lumi.SetTextSize(0.035)
    Label_lumi.Draw("same")
    Label_channel = ROOT.TLatex(0.2,0.8,ch+" ("+reg+")")
    Label_channel.SetNDC()
    Label_channel.SetTextFont(42)
#    Label_channel.Draw("same")
    pad1.Update()
    pad2.cd()
    legend = ROOT.TLegend(0.0,0.1,0.7,0.9)
    legend.SetBorderSize(0)
    legend.SetTextFont(42)
    legend.SetTextSize(0.09)
    for num in range(0,len(hists)):
        if 'Test' in Fnames[num]:
            legend.AddEntry(hists[num],Fnames[num],'lep')
        else:
            legend.AddEntry(hists[num],Fnames[num],'F')
    legend.Draw("same")

    pad2.Update()
    canvas.Print(Fol + '/' + ch +'/'+reg+'/'+var + ".png")
    del canvas
    gc.collect()

# Initialize TMVA tools
TMVA.Tools.Instance()
MVAs=["TU","TC"]
MVAs=["topTag_ele","topTag_mu"]
variables=["lepPtOjetPt","globalParT3_TopbWlv","globalParT3_QCD","lepIso","jetSubJet_btagUParTAK4B"]
FCNC2l2q=["ctlS","cte","ctl","ctlT","cQe","cQlM"]
FCNC2l2q=["ltopPb", "ltopPnonb", "lnontopPb", "lnontopPnonb","nonlPb","nonlPnonb"]
for MVA in MVAs:
    file = TFile.Open('tmp_TMVAClassification_'+MVA+'/TMVAOutput_'+MVA+'.root')
    if not file or file.IsZombie():
        print("Error: Cannot open TMVA output file")
        exit()
    #drew probabilities    
    for nn,cc in enumerate(FCNC2l2q):
        HH=[]
        HHname=[]
        for n,c in enumerate(FCNC2l2q):
            hist1 = file.Get('dataset/Method_BDT/BDT/MVA_BDT_Train_'+FCNC2l2q[n]+'_prob_for_'+FCNC2l2q[nn])
            hist1.SetLineColor(n+2)
            hist1.SetFillColorAlpha(n+2, 0.3)
            HH.append(hist1)
            HHname.append('Train_Sig('+FCNC2l2q[n]+')')
            hist1 = file.Get('dataset/Method_BDT/BDT/MVA_BDT_Test_'+FCNC2l2q[n]+'_prob_for_'+FCNC2l2q[nn])
            hist1.SetLineColor(n+2)
            hist1.SetLineWidth(2)
            HH.append(hist1)
            HHname.append('Test_Sig('+FCNC2l2q[n]+')')
        compareHists(HH,HHname, 'topTag',MVA,FCNC2l2q[nn],f"Probability of ({FCNC2l2q[nn]}) predicted class")
    #draw ROC curve
    ROC=[]
    ROCname=[]
    for nn,cc in enumerate(FCNC2l2q):
        for n,c in enumerate(FCNC2l2q):      
            if n==nn:
                continue
            print(f"dataset/Method_BDT/BDT/MVA_BDT_Train_1v1rejBvsS_{FCNC2l2q[n]}_vs_{FCNC2l2q[nn]}")
            hist1 = file.Get(f"dataset/Method_BDT/BDT/MVA_BDT_Train_1v1rejBvsS_{FCNC2l2q[n]}_vs_{FCNC2l2q[nn]}")
            hist1.SetLineColor(ROOT.kBlue+2)
            hist1.SetFillColorAlpha(ROOT.kBlue, 0.3)
            ROC.append(hist1)
            ROCname.append(f"BvsS - [{FCNC2l2q[n]}] vs [{FCNC2l2q[nn]}]")
#        hist1 = file.Get('dataset/CorrelationMatrix'+FCNC2l2q[n])
#        draw2dHist(hist1,'', 'topTag',MVA,'CorrelationMatrix'+FCNC2l2q[n],'')
    drawGraph(ROC,ROCname, 'topTag',MVA,'ROC','ROC')
#        hist1 = file.Get('dataset/CorrelationMatrixBackground')
#        draw2dHist(hist1,'', 'topTag',MVA,'CorrelationMatrixBackground','') 
    colors =  [ROOT.kBlack,ROOT.TColor.GetColor("#3f90da"),ROOT.TColor.GetColor("#ffa90e"), ROOT.TColor.GetColor("#bd1f01"),ROOT.TColor.GetColor("#94a4a2"), ROOT.TColor.GetColor("#832db6"),ROOT.TColor.GetColor("#a96b59"),ROOT.TColor.GetColor("#e76300"),ROOT.TColor.GetColor("#b9ac70"),ROOT.TColor.GetColor("#717581"),ROOT.TColor.GetColor("#92dadd")]
    for numvar, namevar in enumerate(variables):
        print (namevar)
        HH=[]
        HHname=[]
        for n,c in enumerate(FCNC2l2q):
            hist1 = file.Get('dataset/InputVariables_Id/'+namevar+'__'+c+'_Id')
            hist1.Scale(1/hist1.Integral())
            hist1.SetLineColor(colors[n])
            hist1.SetLineWidth(2)
            HH.append(hist1)
            HHname.append(c)
        compareHists(HH,HHname, 'topTag',MVA,'IV_'+namevar,namevar)
os.system('tar -cvf MVAhists.tar MVAhists')

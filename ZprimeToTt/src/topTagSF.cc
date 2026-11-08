#include "MyAnalysis.h"
#include "TH1F.h"

double bPt[]={150, 200, 250, 350, 500,1000};
double bPtM[]={0,15,30,45,60,75,90,110,150, 200, 250, 350};
double bPhi[]={-4,-3.5,-3,-2.5,-2,-1.5,-1,-0.5,0,0.5,1,1.5,2,2.5,3,3.5,4};
double bEta[]={-5,-4,-3,-2.75,-2.5,-2.25,-2,-1.75,-1.5,-1.25,-1,-0.75,-0.5,-0.25,0,0.25,0.5,0.75,1,1.25,1.5,1.75,2,2.25,2.5,2.75,3,4,5};
double bProb[]={0.00, 0.10, 0.20, 0.30, 0.40, 0.50, 0.60, 0.70, 0.80, 0.90, 1.00,1.2,1.4,1.6};
double bDxyDz[]={0,0.002,0.004,0.006,0.008,0.01,0.012,0.014,0.016,0.018,0.02,0.025,0.03,0.04,0.07,0.1,0.20,0.5};
const std::map<TString, std::tuple<int, int, const double*>> MyAnalysis::varsTopTagSF =
{
 {"jetPt",                         {0,       sizeof(bPt)/sizeof(double) - 1, bPt}},
 {"jetPhi",                        {1,       sizeof(bPhi)/sizeof(double) - 1, bPhi}},
 {"jetMass",                       {2,       sizeof(bPtM)/sizeof(double) - 1, bPtM}},    
 {"jetEta",                        {3,       sizeof(bEta)/sizeof(double) - 1, bEta}},
 {"jetLepFrac",                    {4,       sizeof(bProb)/sizeof(double) - 1, bProb}},
 {"lepPtOjetPt",                   {5,       sizeof(bProb)/sizeof(double) - 1, bProb}},
 {"jetMassPtbin1",                 {6,       sizeof(bPtM)/sizeof(double) - 1, bPtM}},
 {"jetMassPtbin2",                 {7,       sizeof(bPtM)/sizeof(double) - 1, bPtM}},
 {"jetMassPtbin3",                 {8,       sizeof(bPtM)/sizeof(double) - 1, bPtM}},
 {"jetMassPtbin4",                 {9,       sizeof(bPtM)/sizeof(double) - 1, bPtM}},
 {"jetTagScore",                   {10,       sizeof(bProb)/sizeof(double) - 1, bProb}}, 
 {"lepDxy",                        {11,       sizeof(bDxyDz)/sizeof(double) - 1, bDxyDz}},
 {"lepDz",                         {12,       sizeof(bDxyDz)/sizeof(double) - 1, bDxyDz}},
};

void MyAnalysis::topTagSF_init(){
  cout<<"Start initiating top tagging SF Histograms"<<endl;
  std::stringstream name;

  HistsTopTagSF.resize(catTopTagSF.size());
  for (int i=0;i<catTopTagSF.size();++i){
    HistsTopTagSF[i].resize(channelsTopTagSF.size());
    for (int k=0;k<channelsTopTagSF.size();++k){
      HistsTopTagSF[i][k].resize(regionsTopTagSF.size());
      for (int n=0;n<regionsTopTagSF.size();++n){
        HistsTopTagSF[i][k][n].resize(varsTopTagSF.size());
      }
    }
  }

  for (int i=0;i<catTopTagSF.size();++i){
    for (int k=0;k<channelsTopTagSF.size();++k){
      for (int n=0;n<regionsTopTagSF.size();++n){
        for( auto it = varsTopTagSF.cbegin() ; it != varsTopTagSF.cend() ; ++it ){	      
          name<<catTopTagSF[i]<<"_"<<channelsTopTagSF[k]<<"_"<<regionsTopTagSF[n]<<"_"<<it->first;
          h_testNormal = new TH1F((name.str()).c_str(),(name.str()).c_str(),std::get<1>(it->second), std::get<2>(it->second));
          h_testNormal->SetDirectory(0);
          h_testNormal->StatOverflows(kTRUE);
         // h_test->Sumw2(kTRUE);
          HistsTopTagSF[i][k][n][std::get<0>(it->second)] = h_testNormal;
          name.str("");
        }
      }
    }
  }  

}

void MyAnalysis::topTagSF_analysis(int cat, int ch, jet_candidate *J, float w, TString year){
  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetPt"),J->pt_,w);
  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetPhi"),J->phi_,w);
  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetMass"),J->mass_,w);
  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetEta"),J->eta_,w);
  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetLepFrac"),FatJet_chEmEF[J->indice_] + FatJet_muEF[J->indice_],w);  
  if(J->lepFlavor_==1) normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"lepPtOjetPt"),Electron_pt[J->lepIndex_]/J->pt_,w);
  if(J->lepFlavor_==10) normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"lepPtOjetPt"),Muon_pt[J->lepIndex_]/J->pt_,w);
  if(J->lepFlavor_==10) normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"lepDxy"),abs(Muon_dxy[J->lepIndex_]),w);
  if(J->lepFlavor_==10) normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"lepDz"),abs(Muon_dz[J->lepIndex_]),w);
  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetTagScore"),J->topTagBDT_,w);
  if(J->pt_>200 && J->pt_<250)  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetMassPtbin1"),J->mass_,w);
  if(J->pt_>250 && J->pt_<350)  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetMassPtbin2"),J->mass_,w);
  if(J->pt_>350 && J->pt_<500)  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetMassPtbin3"),J->mass_,w);
  if(J->pt_>500              )  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,0,vInd(varsTopTagSF,"jetMassPtbin4"),J->mass_,w);
  if(J->istop(J->topTagBDT_,year)){
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetPt"),J->pt_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetPhi"),J->phi_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetMass"),J->mass_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetEta"),J->eta_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetLepFrac"),FatJet_chEmEF[J->indice_] + FatJet_muEF[J->indice_],w);
    if(J->lepFlavor_==1) normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"lepPtOjetPt"),Electron_pt[J->lepIndex_]/J->pt_,w);
    if(J->lepFlavor_==10) normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"lepPtOjetPt"),Muon_pt[J->lepIndex_]/J->pt_,w);
    if(J->lepFlavor_==10) normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"lepDxy"),abs(Muon_dxy[J->lepIndex_]),w);
    if(J->lepFlavor_==10) normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"lepDz"),abs(Muon_dz[J->lepIndex_]),w);    
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetTagScore"),J->topTagBDT_,w);
    if(J->pt_>200 && J->pt_<250)  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetMassPtbin1"),J->mass_,w);
    if(J->pt_>250 && J->pt_<350)  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetMassPtbin2"),J->mass_,w);
    if(J->pt_>350 && J->pt_<500)  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetMassPtbin3"),J->mass_,w);
    if(J->pt_>500              )  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,1,vInd(varsTopTagSF,"jetMassPtbin4"),J->mass_,w);   
  }	  
  if(!J->istop(J->topTagBDT_,year)){
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetPt"),J->pt_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetPhi"),J->phi_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetMass"),J->mass_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetEta"),J->eta_,w);
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetLepFrac"),FatJet_chEmEF[J->indice_] + FatJet_muEF[J->indice_],w);
    if(J->lepFlavor_==1) normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"lepPtOjetPt"),Electron_pt[J->lepIndex_]/J->pt_,w);
    if(J->lepFlavor_==10) normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"lepPtOjetPt"),Muon_pt[J->lepIndex_]/J->pt_,w);
    if(J->lepFlavor_==10) normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"lepDxy"),abs(Muon_dxy[J->lepIndex_]),w);
    if(J->lepFlavor_==10) normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"lepDz"),abs(Muon_dz[J->lepIndex_]),w);    
    normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetTagScore"),J->topTagBDT_,w);
    if(J->pt_>200 && J->pt_<250)  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetMassPtbin1"),J->mass_,w);
    if(J->pt_>250 && J->pt_<350)  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetMassPtbin2"),J->mass_,w);
    if(J->pt_>350 && J->pt_<500)  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetMassPtbin3"),J->mass_,w);
    if(J->pt_>500              )  normalFillD4HistsTopTagSF(HistsTopTagSF,cat,ch,2,vInd(varsTopTagSF,"jetMassPtbin4"),J->mass_,w);   
  }

}


void MyAnalysis::topTagSF_end(){
  for (int i=0;i<catTopTagSF.size();++i){
    for (int k=0;k<channelsTopTagSF.size();++k){
      for (int n=0;n<regionsTopTagSF.size();++n){
        for (int l=0;l<varsTopTagSF.size();++l){	      
        HistsTopTagSF[i][k][n][l]  ->Write("",TObject::kOverwrite);
        delete HistsTopTagSF[i][k][n][l];	
        }
      }
    }
  }
  HistsTopTagSF.clear();
  HistsTopTagSF.shrink_to_fit();
}

void MyAnalysis::normalFillD4HistsTopTagSF(normalD4HistsContainer H4, int v1, int v2, int v3, int v4, float value, float weight){
      H4[v1][v2][v3][v4]->Fill(value, weight);
}

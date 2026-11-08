#include <cstdlib>
#include <iostream>
#include <map>
#include <string>

#include "TChain.h"
#include "TFile.h"
#include "TTree.h"
#include "TString.h"
#include "TObjString.h"
#include "TSystem.h"
#include "TROOT.h"
#include "TH1F.h"
#include "TCut.h"

#include "TMVA/Factory.h"
#include "TMVA/DataLoader.h"
#include "TMVA/Tools.h"
#include "TMVA/TMVAGui.h"

int TMVAClassification_topTag_mu()
{
    // Initialize TMVA
    TMVA::Tools::Instance();
    TFile* outputFile = TFile::Open("TMVAOutput_topTag_mu.root", "RECREATE");
    TMVA::Factory* factory = new TMVA::Factory("TMVAMulticlass_topTag_mu", outputFile,
                                           "!V:!Silent:Color:DrawProgressBar:AnalysisType=Multiclass");
    TMVA::DataLoader* dataloader = new TMVA::DataLoader("dataset");

    // Load the input ROOT file and retrieve the tree
    TFile* inputB1 = TFile::Open( "/groups/mhildret/rgoldouz/run3Analyses/ZprimeToTt/hists/2024_topTagBG.root" );
    TTree *background1 = (TTree*)inputB1->Get("topTag");

    // Define input variables
    dataloader->AddVariable( "lepPtOjetPt", "lepPtOjetPt", "", 'F' );
//    dataloader->AddVariable( "jetMass","jetMass", "GeV", 'F' );
    dataloader->AddVariable( "globalParT3_TopbWlv", "globalParT3_TopbWlv", "", 'F' );
    dataloader->AddVariable( "globalParT3_QCD", "globalParT3_QCD", "", 'F' );
    dataloader->AddVariable( "lepIso", "lepIso_", "", 'F' );
    dataloader->AddVariable( "jetSubJet_btagUParTAK4B", "jetSubJet_btagUParTAK4B", "", 'F' );

    // Create the file to store filtered trees
    TFile* tmpFile = new TFile("tmp.root", "RECREATE");

    const int numClasses = 6;
    TString classNames[numClasses] = {"ltopPb", "ltopPnonb", "lnontopPb", "lnontopPnonb","nonlPb","nonlPnonb"};
    TCut cuts[numClasses] = {
        "jetClass==1  && lepFlavour==10",
        "jetClass==2  && lepFlavour==10",
        "jetClass==3  && lepFlavour==10",
        "jetClass==4  && lepFlavour==10",
        "jetClass==5  && lepFlavour==10",
        "jetClass==6  && lepFlavour==10",
    };

    // Configuration for the pT reweighting histogram
    const int nBins = 50;
    const double ptMin = 0.0;    // Adjust to your jetPt minimum spectrum bound
    const double ptMax = 1000.0; // Adjust to your jetPt maximum spectrum bound

    for (int i = 0; i < numClasses; ++i) {
        // 1. Build a 1D histogram of jetPt for the current class
        TString histName = Form("h_pt_class_%d", i);
        TH1F* h_pt = new TH1F(histName, histName, nBins, ptMin, ptMax);
        h_pt->Sumw2();
        background1->Draw(Form("jetPt >> %s", histName.Data()), cuts[i], "goff");

        // 2. Clone the tree for the specific class selection
        tmpFile->cd();
        TTree* filteredSigTree1 = background1->CopyTree(cuts[i]);
        filteredSigTree1->SetName(classNames[i]);

        // 3. Add a new weight branch to the tree
        float ptWeight = 1.0;
        float jetPt = 0.0;
        TBranch* b_weight = filteredSigTree1->Branch("ptWeight", &ptWeight, "ptWeight/F");
        filteredSigTree1->SetBranchAddress("jetPt", &jetPt);

        Long64_t nEntries = filteredSigTree1->GetEntries();
        for (Long64_t j = 0; j < nEntries; ++j) {
            filteredSigTree1->GetEntry(j);

            int bin = h_pt->FindBin(jetPt);
            double binYield = h_pt->GetBinContent(bin);

            // Assign inverse yield weight to flatten the pT spectrum
            ptWeight = (binYield > 0) ? static_cast<float>(1.0 / binYield) : 0.0f;

            b_weight->Fill();
        }

        filteredSigTree1->Write("", TObject::kOverwrite);

        // 4. Pass tree and assign the event weight branch to TMVA
        dataloader->AddTree(filteredSigTree1, classNames[i], 1.0, "");
        dataloader->SetWeightExpression("ptWeight", classNames[i]);

        delete h_pt;
    }

    // Prepare training and testing
    dataloader->PrepareTrainingAndTestTree("", "SplitMode=Random:NormMode=NumEvents:V");

    // Book a multiclass BDT method
    factory->BookMethod(dataloader, TMVA::Types::kBDT, "BDT",
        "!H:!V"
        ":BoostType=Grad"
        ":Shrinkage=0.03"
        ":NTrees=400"
        ":MaxDepth=4"
        ":nCuts=20"
        ":MinNodeSize=2.5%"
        ":UseBaggedBoost"
        ":BaggedSampleFraction=0.8"
        ":SeparationType=GiniIndex"
    );

    // Train, test, and evaluate the MVA methods
    factory->TrainAllMethods();
    factory->TestAllMethods();
    factory->EvaluateAllMethods();

    // Clean up
    outputFile->Close();
    delete factory;
    delete dataloader;

    return 0;
}


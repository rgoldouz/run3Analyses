#include "MyAnalysis.h"
#include "TChain.h"
#include "TString.h"

#include <exception>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc < 14) {
        std::cerr << "Usage: " << argv[0]
                  << " <fname> <data> <dataset> <year> <Run>"
                  << " <xs> <lumi> <Nevent> <iseft> <nRuns> <onlyGen> <puFrac>"
                  << " <file1> [file2 ...]\n";
        return 1;
    }

    try {
        TString fname    = argv[1];
        TString data     = argv[2];
        TString dataset  = argv[3];
        std::string year = argv[4];
        TString run      = argv[5];

        float xs     = std::stof(argv[6]);
        float lumi   = std::stof(argv[7]);
        float Nevent = std::stof(argv[8]);
        int iseft    = std::stoi(argv[9]);
        int nRuns    = std::stoi(argv[10]);
        int onlyGen  = std::stoi(argv[11]);
        float puFrac = std::stof(argv[12]);

        TChain* ch = new TChain("Events");
        for (int i = 13; i < argc; ++i) {
            std::string fn = argv[i];
            // Strip leading "file:" prefix while keeping URLs like "root://..." intact
            if (fn.rfind("file:", 0) == 0) {
                fn = fn.substr(5);
            }
            std::cout << "Adding file: " << fn << "\n";
            ch->Add(fn.c_str());
        }

        std::cout << "Running MyAnalysis::Analyze("
                  << fname << ", " << data << ", " << dataset << ", "
                  << year << ", " << run << ", " << xs << ", " << lumi << ", "
                  << Nevent << ", " << iseft << ", " << nRuns << ", "
                  << onlyGen << ", " << puFrac << ")\n";

        MyAnalysis* t1 = new MyAnalysis(ch);
        t1->Analyze(fname, data, dataset, year, run,
                    xs, lumi, Nevent, iseft, nRuns, onlyGen, puFrac, t1);
        delete t1;
    } catch (const std::exception& e) {
        std::cerr << "Argument parsing error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
//###include "../include/MyAnalysis.h"
//##int main(){
//##    TChain* ch    = new TChain("Events") ;
//##    MyAnalysis * t1 = new MyAnalysis(ch);
//##//    ch ->Add("/cms/cephfs/data/store/user/rgoldouz/NanoAodPostProcessingUL/UL24/v1/data_UL24_H_Muon1/Muon1/crab_data_UL24_H_Muon1/260603_093722/0000/tree_63.root");
//##//    ch ->Add("/cms/cephfs/data/store/user/rgoldouz/NanoAodPostProcessingUL/UL24/v1/data_UL24_F_Muon1/Muon1/crab_data_UL24_F_Muon1/260603_093711/0000/tree_265.root");
//##//    ch ->Add("/cms/cephfs/data/store/user/rgoldouz/NanoAodPostProcessingUL/UL24/v1/data_UL24_H_EGamma1/EGamma1/crab_data_UL24_H_EGamma1/260603_093640/0000/tree_88.root");
//##//    t1->Analyze("data_UL24_F_EGamma2", "data" , "Muon" , "2024" , "UL24" , 1 , 109 , 1 , 0 , 1 , 0, 0, t1);
//##//
//##//
//##//    ch ->Add("/cms/cephfs/data/store/user/rgoldouz/NanoAodPostProcessingUL/UL24/v1/UL24_Signal_ZPrimeToTTM1000W1p/ZPrimeToTT_Par-M-1000-W-10_TuneCP5_13p6TeV_madgraph-pythia8/crab_UL24_Signal_ZPrimeToTTM1000W1p/260311_111932/0000/tree_31*");
//##//    ch ->Add("/cms/cephfs/data/store/user/rgoldouz/NanoAodPostProcessingUL/UL24/v1/UL24_TT_TTToSemiLeptonic/TTtoLNu2Q_TuneCP5_13p6TeV_powheg-pythia8/crab_UL24_TT_TTToSemiLeptonic/260307_110311/0000/tree_487.root");    
//##    ch ->Add("/cms/cephfs/data/store/user/rgoldouz/NanoAodPostProcessingUL/UL24/v1/UL24_Signal_ZPrimeToTTM4000W1p/ZPrimeToTT_Par-M-4000-W-40_TuneCP5_13p6TeV_madgraph-pythia8/crab_UL24_Signal_ZPrimeToTTM4000W1p/260311_112204/0000/tree_15.root");
//##//    ch ->Add("/cms/cephfs/data/store/user/rgoldouz/NanoAodPostProcessingUL/UL24/v1/UL24_DY_DYto2MuMLL400to800/DYto2Mu_Bin-MLL-400to800_TuneCP5_13p6TeV_powheg-pythia8/crab_UL24_DY_DYto2MuMLL400to800/260307_110505/0000/tree_1*");
//##//    ch ->Add("/cms/cephfs/data/store/user/rgoldouz/NanoAodPostProcessingUL/UL24/v1/UL24_TT_TTTo2L2Nu/TTto2L2Nu_TuneCP5_13p6TeV_powheg-pythia8/crab_UL24_TTTo2L2Nu/260306_111411/0000/tree_258.root");
//##//    ch ->Add("/cms/cephfs/data/store/user/rgoldouz/NanoAodPostProcessingUL/UL24/v1/UL24_TT_TTTo2L2Nu/TTto2L2Nu_TuneCP5_13p6TeV_powheg-pythia8/crab_UL24_TTTo2L2Nu/260306_111411/0000/tree_1**");
//##//    ch ->Add("/cms/cephfs/data/store/user/rgoldouz/FullProduction/fullsim_fullChain/TTto2L2Nu_NanoAOD/GEN-RunIII2024Summer24NanoAODv15-00368_867.root");
//##//    ch ->Add("/cms/cephfs/data/store/user/rgoldouz/NanoAodPostProcessingUL/UL24/v1/UL24_DY_DYto2Mu2JetsMLL50amcatnlo/DYto2Mu-2Jets_Bin-MLL-50_TuneCP5_13p6TeV_amcatnloFXFX-pythia8/crab_UL24_DY_DYto2Mu2JetsMLL50amcatnlo/261101_091431/0000/tree_742.root");
//##//    ch ->Add("/cms/cephfs/data/store/user/rgoldouz/NanoAodPostProcessingUL/UL24/v1/UL24_DY_DYto2E2JetsMLL50amcatnlo/DYto2E-2Jets_Bin-MLL-50_TuneCP5_13p6TeV_amcatnloFXFX-pythia8/crab_UL24_DY_DYto2E2JetsMLL50amcatnlo/261101_091425/0000/tree_89.root");
//##    t1->Analyze("UL24_Signal_ZPrimeToTTM1000W1p", "mc", "none", "2024", "none", 0.01, 109, 1763000.0, 0, 1, 0, 0.1, t1);
//##//    t1->Analyze("UL24_TT_ZPrimeToTTM1000W1p", "mc", "none", "2024", "none", 0.01, 109, 1763000.0, 0, 1, 0, 0.1, t1);
//##    delete t1;
//##}

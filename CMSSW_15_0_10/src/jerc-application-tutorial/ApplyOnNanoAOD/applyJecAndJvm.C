/**
 * @brief Tutorial ROOT macro applying JEC (JES + JER smearing) and Jet Veto Map
 *        on NanoAOD samples, including JES/JER systematics.
 * Usage:
 *   root -b -q applyJecAndJvm.C > outputLog.txt
 */
#if defined(__CLING__)
#pragma cling add_include_path("../corrlib/include")
#pragma cling add_library_path("../corrlib/lib")
#pragma cling load("libcorrectionlib.so")
#endif

#include <TChain.h>
#include <TFile.h>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>
// #include <boost/timer/progress_display.hpp>

// Minimal drop-in replacement for boost::timer::progress_display
class progress_display {
public:
    explicit progress_display(unsigned long expected_count,
                              std::ostream& os = std::cerr)
        : expected_count_(expected_count ? expected_count : 1),
          os_(os),
          count_(0),
          tic_(0),
          finished_(false)
    {
        os_ << "0% 10 20 30 40 50 60 70 80 90 100%\n"
            << "|----|----|----|----|----|----|----|----|----|----|\n"
            << std::flush;
    }

    unsigned long operator++() { return operator+=(1); }

    unsigned long operator+=(unsigned long increment) {
        count_ += increment;
        double frac = static_cast<double>(count_) / expected_count_;
        unsigned int tics_needed = static_cast<unsigned int>(frac * 50.0);
        while (tic_ < tics_needed) {
            os_ << '*' << std::flush;
            ++tic_;
        }
        if (count_ >= expected_count_ && !finished_) {
            if (tic_ < 51) os_ << '*';
            os_ << '\n';
            finished_ = true;
        }
        return count_;
    }

private:
    unsigned long expected_count_;
    std::ostream& os_;
    unsigned long count_;
    unsigned int  tic_;
    bool          finished_;
};


// correctionlib
#include <correction.h>

// Base Reader and Application 
#include "../JecConfigReader.cpp"
#include "../JecApplication.cpp"
#include "../JvmConfigReader.cpp"
#include "../JvmApplication.cpp"

// ApplyOnNanoAOD specific 
#include "InputNanoReader.hpp"
#include "CollectJetMet.hpp"
#include "OutputHistWriter.hpp"
#include "BuildJecSystPass.hpp"
#include "PrintHelper.hpp"
#include "ApplicationHelper.hpp"

using PrintHelper::INDENT_BLOCK;
using PrintHelper::printDebug;

//======================================================================
// Global switches
//======================================================================
// If true, only AK4 or only AK8 jets are corrected. If both false, both run.
bool applyOnlyOnAK4 = false;
bool applyOnlyOnAK8 = false;
bool applyOnBoth    = true;
inline void configureJetCollections() {
    if (applyOnlyOnAK4 || applyOnlyOnAK8) applyOnBoth = false;
    if (applyOnBoth) { applyOnlyOnAK4 = false; applyOnlyOnAK8 = false; }
}
inline bool runAk4Jets() { return applyOnlyOnAK4 || applyOnBoth; }
inline bool runAk8Jets() { return applyOnlyOnAK8 || applyOnBoth; }

// If true, propagate corrections to Type-1 MET (AK4).
bool applyOnMET     = true;

// Since the same NanoAOD_Data.root is used for all years, the code uses 
// dummy run for other years. Users will use different ".root" file so this
// function will not be needed
inline double dummyRunNumber(const InputNanoReader::NanoTree& nanoT,
                                      const std::string& year) {
    if (year == "2016Pre")  return 272007 ;
    if (year == "2016Post")  return 278769 ;
    if (year == "2017")  return 297020 ;
    if (year == "2018")  return 315252 ;
    if (year == "2022Pre")  return 355065.0;
    if (year == "2022Post") return 359022.0;
    if (year == "2023Pre")  return 367080.0;
    if (year == "2023Post") return 369803.0;
    if (year == "2024")     return 379412.0;
    if (year == "2025")     return 392159.0;
    if (year == "2026")     return 401837.0;
    return static_cast<double>(nanoT.run);
}

//======================================================================
// Core event loop for a *single* JES/JER configuration (base for Data/MC)
//======================================================================
/**
 * @brief Process all entries in the chain for one JES/JER configuration.
 *
 * This is now a thin orchestrator that:
 *   - selects AK4/AK8 jets (collectJetsForThisEvent),
 *   - applies nominal JEC (applyJecOnAK4 / applyJecOnAK8),
 *   - applies JES systematics on MC (applyJesSystOnAK4 / applyJesSystOnAK8),
 *   - applies JER smearing on MC (applyJerOnAK4 / applyJerOnAK8),
 *   - recomputes Type-1 MET (applyJecOnMet),
 *   - applies Jet Veto Map (applyJvmOnAK4),
 *   - fills monitoring histograms.
 */
static void processEvents(JecConfigReader::JecConfig& cfg,
                          TChain& chain,
                          InputNanoReader::NanoTree& nanoT,
                          TFile& fout,
                          const std::string& year,
                          bool isData,
                          const std::optional<std::string>& era,
                          const BuildJecSystPass::JesSystPass* jesSystPass,
                          const std::string& jesSystVar,
                          const BuildJecSystPass::JerSystPass* jerSystPass,
                          const std::string& jerVar) {
    // Decide AK4/AK8 configuration from global flags
    configureJetCollections();
    const bool runAk4 = runAk4Jets();
    const bool runAk8 = runAk8Jets();

    // Jet Veto Map
    auto jvm = JvmConfigReader::JvmConfig::defaultInstance().getJvmForYear(year);
    JvmApplication::VetoChecker jvmChecker(jvm.ref, jvm.key);
    const bool useJvm = jvm.use;

    // JES correction refs for systematics
    const std::optional<correction::Correction::Ref> jesSystRefAk4 =
        jesSystPass ? jesSystPass->ak4 : std::optional<correction::Correction::Ref>{};
    const std::optional<correction::Correction::Ref> jesSystRefAk8 =
        jesSystPass ? jesSystPass->ak8 : std::optional<correction::Correction::Ref>{};

    // JER region (if any)
    std::optional<JecConfigReader::JerBin> jerRegion;
    if (jerSystPass) jerRegion = jerSystPass->bin;

    // naming for this pass 
    const bool isNominalPass = (jesSystVar.empty() && jerVar == "nom");
    std::string systSetName, systName;

    if (isNominalPass) {
        systSetName = "Nominal";
        systName    = "Nominal";
    } else if (!jesSystVar.empty() && jesSystPass) {
        systSetName = jesSystPass->systSetName.empty() ? "JES" : jesSystPass->systSetName;
        systName    = jesSystPass->cmsName + "_" + jesSystVar;//e.g. CMS_scale_j_FlavorQCD_Up
    } else if (jerVar != "nom" && jerSystPass) {
        systSetName = jerSystPass->systSetName.empty() ? "JER" : jerSystPass->systSetName;
        systName    = jerSystPass->cmsName + "_" + (jerVar == "up" ? "Up" : "Down");
    } else {
        systSetName = "Other";
        systName    = "Other";
    }

    // Histos for this pass
    OutputHistWriter::Hists H = OutputHistWriter::makeHists(
        fout, year, isData, era, systSetName, systName, /*writeNano=*/isNominalPass);

    const Long64_t nEntries = chain.GetEntries();
    int vetoCount = 0, printCount = 0;
    bool print = false;

    // ---------------- event loop ----------------
    for (Long64_t i = 0; i < nEntries; ++i) {
        if (chain.LoadTree(i) < 0) break;
        chain.GetTree()->GetEntry(i);

        // raw MET monitoring (NanoAOD value)
        OutputHistWriter::fillHist(H.hMET_Nano, nanoT.MET_pt);

        // 0) Jet selection (common)
        std::vector<UInt_t> indicesAk4, indicesAk8;
        CollectJetMet::collectJetsForThisEvent(nanoT, runAk4, runAk8, 
                        applyOnlyOnAK4, applyOnBoth, indicesAk4, indicesAk8, H);

        // enable verbose print for the first event with jets in the collections we run
        const bool haveJetsToPrint =
            (runAk4 && runAk8)
                ? (!indicesAk4.empty() && !indicesAk8.empty())
                : (runAk4 ? !indicesAk4.empty() : !indicesAk8.empty());
        if (haveJetsToPrint && printCount == 0) {
            ++printCount;
            print = true;
        }

        // Per-event JEC appliers (run-based residuals for Data)
        std::optional<double> runNum;
        if (isData && JecApplication::requiresRunBasedResidual(year))
            runNum = dummyRunNumber(nanoT, year);

        auto apAK4 = isData
            ? JecApplication::Applier::DataAK4(cfg, year, era.value_or(""), print, runNum)
            : JecApplication::Applier::McAK4(cfg,   year, print);

        auto apAK8 = isData
            ? JecApplication::Applier::DataAK8(cfg, year, era.value_or(""), print, runNum)
            : JecApplication::Applier::McAK8(cfg,   year, print);

        // raw MET (AK4 path)
        const bool   usePuppi  = JecApplication::usesPuppiMet(year);
        const double metRawPt  = usePuppi ? nanoT.RawPuppiMET_pt  : nanoT.RawMET_pt;
        const double metRawPhi = usePuppi ? nanoT.RawPuppiMET_phi : nanoT.RawMET_phi;

        // 1) Type-1 MET (AK4 path)
        if (applyOnMET && runAk4) {
            ApplicationHelper::applyJecOnMet(nanoT, apAK4, metRawPt, metRawPhi,
                          jesSystRefAk4, jesSystVar, jerVar, jerRegion, H);
        }

        // 2) JES nominal (Data + MC)
        if (runAk8) {
            ApplicationHelper::applyJecOnAK8(nanoT, indicesAk8, apAK8, print);
        }
        if (runAk4) {
            ApplicationHelper::applyJecOnAK4(nanoT, indicesAk4, apAK4, print);
        }

        // 3) JES systematics (MC only)
        if (!isData && !jesSystVar.empty()) {
            if (runAk8) {
                ApplicationHelper::applyJesSystOnAK8(nanoT, indicesAk8, jesSystRefAk8, 
                                    jesSystVar, print);
            }
            if (runAk4) {
                ApplicationHelper::applyJesSystOnAK4(nanoT, indicesAk4, jesSystRefAk4, 
                                    jesSystVar, print);
            }
        }

        // 4) JER smearing (MC only, after JES)
        if (!isData) {
            if (runAk8) {
                ApplicationHelper::applyJerOnAK8(nanoT, indicesAk8, apAK8, jerVar,
                              jerRegion, jesSystRefAk8, jesSystVar, print);
            }
            if (runAk4) {
                ApplicationHelper::applyJerOnAK4(nanoT, indicesAk4, apAK4, jerVar,
                              jerRegion, jesSystRefAk4, jesSystVar, print);
            }
        }

        // 5) Jet pT histos after all corrections
        for (auto idx : indicesAk4) H.hJetPt_AK4->Fill(nanoT.Jet_pt[idx]);
        for (auto idx : indicesAk8) H.hJetPt_AK8->Fill(nanoT.FatJet_pt[idx]);

        // 6) Jet Veto Map at the end (Data + MC)
        if (useJvm && ApplicationHelper::applyJvmOnAK4(jvmChecker, nanoT)) {
            ++vetoCount;
            print = false;
            continue;
        }

        // Only the first interesting event is printed
        print = false;
    }
    std::cout << "\nNumber of events vetoed due to JetVetoMap: " << vetoCount << '\n';
}

//======================================================================
// Pass orchestration (nominal + JES + JER)
//======================================================================
/**
 * @brief Run a *single* pass (nominal / JES var / JER var) over the chain.
 */
static void runSinglePass(JecConfigReader::JecConfig& cfg,
                          TChain& chain, TFile& fout, const std::string& year, bool isData,
                          const std::optional<std::string>& era,
                          const BuildJecSystPass::JesSystPass* jesSystPass,
                          const std::string& jesVar,
                          const BuildJecSystPass::JerSystPass* jerSystPass,
                          const std::string& jerVar,
                          const char* banner,
                          progress_display& progress) {
    if (banner) std::cout << banner << '\n';
    InputNanoReader::NanoTree nanoT;
    setupNanoBranches(&chain, nanoT, isData);
    processEvents(cfg, chain, nanoT, fout, year, isData, era,
                  jesSystPass, jesVar, jerSystPass, jerVar);
    ++progress;
}

/**
 * @brief Base driver: orchestrate all passes for a given (year, isData).
 * Passes:
 *   - Nominal
 *   - For MC: all JES (Up/Down) and all JER (Up/Down) variations.
 */
void processEventsWithNominalOrSyst(JecConfigReader::JecConfig& cfg,
                                    TChain& chain, TFile& fout, const std::string& year,
                                    bool isData,
                                    const std::optional<std::string>& era = std::nullopt) {
    // decide AK4 / AK8 / both
    configureJetCollections();
    const bool runAk4 = runAk4Jets();
    const bool runAk8 = runAk8Jets();

    // -------------------------------
    // Prepare systematic passes (MC only)
    // -------------------------------
    std::vector<BuildJecSystPass::JesSystPass> jesSystPasses;
    std::vector<BuildJecSystPass::JerSystPass> jerSystPasses;

    if (!isData) {
        BuildJecSystPass::buildJesJerSystPasses(cfg, year, isData, runAk4, runAk8,
                                                 jesSystPasses, jerSystPasses);
    }

    // -------------------------------
    // Compute total number of passes
    // -------------------------------
    size_t totalPasses = 1; // nominal always
    if (!isData) {
        // Only count JES passes that we will actually run
        size_t nJesPasses = 0;
        for (const auto& p : jesSystPasses) {
            if (!p.ak4.has_value() && !p.ak8.has_value()) continue;
            nJesPasses += 2; // Up + Down
        }
        size_t nJerPasses = jerSystPasses.size() * 2; // Up + Down for each
        totalPasses += nJesPasses + nJerPasses;
    }


    // -------------------------------
    // Progress bar
    // -------------------------------
    std::string progressPrefix = std::string(isData ? "Data " : "MC ") + year +
                                 (isData && era ? " (" + *era + ")" : "");
    std::cerr << "\n" << progressPrefix << " : running " << totalPasses << " passes...\n";
    progress_display progress(totalPasses, std::cerr);

    // -------------------------------
    // 0) Nominal
    // -------------------------------
    runSinglePass(cfg,  chain, fout, year, isData, era,
                  /*jesSystPass*/nullptr, /*jesVar*/"",
                  /*jerSystPass*/nullptr, /*jerVar*/"nom",
                  " [Nominal]", progress);

    // -------------------------------
    // MC systematics
    // -------------------------------
    if (!isData) {
        // 1) JES systematics
        for (const auto& p : jesSystPasses) {
            if (!p.ak4.has_value() && !p.ak8.has_value()) continue;
            for (const char* dir : {"Up", "Down"}) {
                std::cout << "\n [JES Syst]: " << p.systSetName
                          << " : " << p.cmsName << " " << dir << "\n";
                runSinglePass(cfg, chain, fout, year, isData, era,
                              &p, dir,
                              /*jerSystPass*/nullptr, "nom",
                              /*banner*/nullptr, progress);
            }
        }

        // 2) JER systematics
        for (const auto& jp : jerSystPasses) {
            for (const char* dir : {"Up", "Down"}) {
                const char* jerVar = (dir[0] == 'U' ? "up" : "down");  // keep lowercase for cfg
                std::cout << "\n [JER Syst]: " << jp.systSetName
                          << " : " << jp.cmsName << " " << dir << "\n";
                runSinglePass(cfg, chain, fout, year, isData, era,
                              /*jesSystPass*/nullptr, "",
                              &jp, jerVar,
                              /*banner*/nullptr, progress);
            }
        }
    }//isMC
}


//======================================================================
// Entry point
//======================================================================
void applyJecAndJvm() {
    const std::string fInputData = "NanoAOD_Data.root";
    const std::string fInputMc   = "NanoAOD_MC.root";
    TFile fout("outputHist.root", "RECREATE");

    // ---- set defaults BEFORE first use of defaultInstance() ----
    JecConfigReader::ConfigPaths cfgPaths{};
    cfgPaths.ak4 = "../JecConfigAK4.json";
    cfgPaths.ak8 = "../JecConfigAK8.json";
    JecConfigReader::JecConfig::setDefaultPaths(cfgPaths);
    JecConfigReader::JecConfig::setDefaultJerSmearPath("../jer_smear.json.gz");
    // Now construct/get the singleton with the updated defaults
    JecConfigReader::JecConfig& cfg = JecConfigReader::JecConfig::defaultInstance();

    JvmConfigReader::JvmConfig::setDefaultConfigPath("../JvmConfig.json");

    // MC years shown in the tutorial (students can uncomment more).
    std::vector<std::string> mcYears = {
        "2016Pre", 
        "2016Post", 
        "2017", 
        "2018",
        "2022Pre", "2022Post", 
        "2023Pre", "2023Post", "2024", 
        "2025", "2026"
    };

    // Data configs (year, era). Keep commented for brevity.
    std::vector<std::pair<std::string, std::string>> dataYearsEras = {
     {"2016Pre",  "Era2016PreAll"}, 
     {"2016Post", "Era2016PostAll"},
     {"2017", "Era2017All"}, 
     {"2018", "Era2018All"}, 
     {"2022Pre",  "Era2022PreAll"}, {"2022Post", "Era2022PostAll"}, 
     {"2023Pre",  "Era2023PreAll"}, {"2023Post", "Era2023PostAll"},
     {"2024", "Era2024All"}, 
     {"2025", "Era2025All"},
     {"2026", "Era2026All"}
    };

    // ---- MC ----
    for (const auto& year : mcYears) {
        std::cout << "-----------------\n[MC] : " << year << "\n-----------------\n";
        TChain chain("Events");
        chain.Add(fInputMc.c_str());
        processEventsWithNominalOrSyst(cfg, chain, fout, year, false, std::nullopt);
    }

    // ---- Data ----
    for (const auto& [year, era] : dataYearsEras) {
        std::cout << "-----------------\n[Data] : " << year
                  << " : " << era << "\n-----------------\n";
        TChain chain("Events");
        chain.Add(fInputData.c_str());
        processEventsWithNominalOrSyst(cfg, chain, fout, year, true, era);
    }

    fout.Write();
    fout.Close();
    std::cout << "Wrote output to outputHist.root\n";
}

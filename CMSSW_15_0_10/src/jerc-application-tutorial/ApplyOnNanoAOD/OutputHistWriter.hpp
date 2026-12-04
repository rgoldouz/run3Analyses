
#pragma once

#include <TH1F.h>

namespace OutputHistWriter {
/**
 * Small collection of histograms used to monitor the effect of the
 * corrections.  When running the nominal pass additional histograms containing
 * the uncorrected NanoAOD values can also be filled.
 */
struct Hists {
    TH1F* hJetPt_AK4_Nano{};
    TH1F* hJetPt_AK8_Nano{};
    TH1F* hMET_Nano{};

    TH1F* hJetPt_AK4{};
    TH1F* hJetPt_AK8{};
    TH1F* hMET{};
};

/**
 * Fill a histogram only if the pointer is non-null.  This avoids repeated
 * null checks at the call site and centralises the behaviour in a single
 * function.
 */
inline void fillHist(TH1F* h, double x) {
    if (h) h->Fill(x);
}


static TDirectory* getOrMkdir(TDirectory* parent, const std::string& name) {
    if (!parent) return nullptr;
    if (auto* d = dynamic_cast<TDirectory*>(parent->Get(name.c_str()))) return d;
    return parent->mkdir(name.c_str());
}

/**
 * Create and organise the monitoring histograms in the output file.  The
 * directory structure is `year/type/systematicSet/systematicName`.  For data
 * samples the optional `era` is inserted between `type` and `systematicSet`
 * to avoid histogram name clashes across eras.
 */
static Hists makeHists(TFile& fout,
                       const std::string& year,
                       bool isData,
                       const std::optional<std::string>& era,
                       const std::string& systSetName,
                       const std::string& systName,
                       bool alsoNano = false)
{
    auto* yearDir = dynamic_cast<TDirectory*>(fout.Get(year.c_str()));
    if (!yearDir) yearDir = fout.mkdir(year.c_str());

    TDirectory* typeDir = getOrMkdir(yearDir, isData ? "Data" : "MC");
    if (isData && era) {
        typeDir = getOrMkdir(typeDir, *era);
    }
    auto* setDir  = getOrMkdir(typeDir, systSetName);
    auto* passDir = getOrMkdir(setDir, systName);
    passDir->cd();

    Hists h{};
    if (alsoNano) {
        h.hJetPt_AK4_Nano = new TH1F("hJetPt_AK4_Nano", "", 50, 10, 510);
        h.hJetPt_AK8_Nano = new TH1F("hJetPt_AK8_Nano", "", 50, 10, 510);
        h.hMET_Nano       = new TH1F("hMET_Nano",       "", 50, 10, 510);
    }
    h.hJetPt_AK4 = new TH1F("hJetPt_AK4", "", 50, 10, 510);
    h.hJetPt_AK8 = new TH1F("hJetPt_AK8", "", 50, 10, 510);
    h.hMET       = new TH1F("hMET",       "", 50, 10, 510);
    return h;
}

}//namespace

#pragma once

/**
 * @brief Helper utilities to construct JES/JER systematic "passes"
 *        used by applyJecAndJvm.C.
 */

#include <string>
#include <vector>
#include <optional>
#include <unordered_set>
#include <map>

#include <correction.h>  // for correction::Correction::Ref

#include "../JecConfigReader.h"

namespace BuildJecSystPass{
/**
 * @brief Description of a single JES systematic pass.
 *
 * Example for a reduced set entry:
 *   systSetName = "JesUncertaintySetReduced"
 *   cmsName     = "CMS_scale_j_FlavorQCD"
 *   ak4         = Ref to AK4 regrouped correction (if applicable)
 *   ak8         = Ref to AK8 regrouped correction (if applicable)
 */
struct JesSystPass {
    /// Which JES set this comes from, e.g.
    /// "JesUncertaintySetFull", "JesUncertaintySetReduced", "JesUncertaintySetTotal".
    std::string systSetName;

    /// CMS systematic label, e.g. "CMS_scale_j_FlavorQCD".
    std::string cmsName;

    /// Optional correction objects for AK4 / AK8 (can be empty if that collection is not used).
    std::optional<correction::Correction::Ref> ak4;
    std::optional<correction::Correction::Ref> ak8;
};

/**
 * @brief Description of a single JER systematic pass.
 *
 * Example:
 *   systSetName = "JerUncertaintySetFull"
 *   cmsName     = "CMS_res_j_eta0to1p93_pt0toInf_2025"
 *   bin         = [etaMin, etaMax, ptMin, ptMax] from the JSON.
 */
struct JerSystPass {
    /// Which JER set this comes from, e.g. "JerUncertaintySetFull", "JerUncertaintySetTotal".
    std::string systSetName;

    /// CMS JER label from JSON, e.g. "CMS_res_j_eta0to1p93_pt0toInf_2025".
    std::string cmsName;

    /// The corresponding eta/pt bin.
    JecConfigReader::JerBin bin;
};


/**
 * @brief Helper to add JES passes from a given JSON set into the list.
 *
 * This is factored out so the logic for:
 *   - merging AK4/AK8 keys
 *   - attaching the correct correction::Ref
 * is written once and re-used for "Full", "Reduced" and "Total" sets.
 */
inline void addJesSystPassesFromSet(const std::string& systSetName,
                                const std::map<std::string, correction::Correction::Ref>& uncSetAK4,
                                const std::map<std::string, correction::Correction::Ref>& uncSetAK8,
                                bool runAk4,
                                bool runAk8,
                                std::vector<JesSystPass>& out)
{
    std::unordered_set<std::string> keys;
    if (runAk4) {
        for (const auto& kv : uncSetAK4) keys.insert(kv.first);
    }
    if (runAk8) {
        for (const auto& kv : uncSetAK8) keys.insert(kv.first);
    }

    for (const auto& k : keys) {
        JesSystPass p;
        p.systSetName = systSetName;  // e.g. "JesUncertaintySetReduced"
        p.cmsName     = k;            // e.g. "CMS_scale_j_FlavorQCD"

        if (runAk4) {
            auto it = uncSetAK4.find(k);
            if (it != uncSetAK4.end()) p.ak4 = it->second;
        }
        if (runAk8) {
            auto it = uncSetAK8.find(k);
            if (it != uncSetAK8.end()) p.ak8 = it->second;
        }
        out.push_back(std::move(p));
    }
}

/**
 * @brief Helper to add JER passes from a given JSON set into the list.
 */
inline void addJerSystPassesFromSet(const std::string& systSetName,
                                const std::map<std::string, JecConfigReader::JerBin>& src,
                                std::vector<JerSystPass>& out)
{
    for (const auto& kv : src) {
        JerSystPass p;
        p.systSetName = systSetName;   // e.g. "JerUncertaintySetFull"
        p.cmsName     = kv.first;      // e.g. "CMS_res_j_eta0to1p93_pt0toInf_2025"
        p.bin         = kv.second;     // [etaMin, etaMax, ptMin, ptMax]
        out.push_back(std::move(p));
    }
}

/**
 * @brief Build all JES and JER passes for a given year and data/MC type.
 *
 * This function:
 *   - Queries JecConfigReader::JecConfig for the available sets
 *   - Mirrors AK4 uncertainty sets to AK8 if needed
 *   - Fills the vectors of JesSystPass and JerSystPass that will drive the loops
 *     in processEventsWithNominalOrSyst().
 *
 */
inline void buildJesJerSystPasses(JecConfigReader::JecConfig& cfg,
                              const std::string& year,
                              bool isData,
                              bool runAk4,
                              bool runAk8,
                              std::vector<JesSystPass>& jesPasses,
                              std::vector<JerSystPass>& jerPasses)
{
    jesPasses.clear();
    jerPasses.clear();

    if (isData) {
        // No JES/JER variations for data in this tutorial.
        return;
    }

    // -------- JES sets (AK4 + AK8) -----------------------------------------
    JecConfigReader::JesUncSetRefs jesUncAK4 = cfg.getJesUncSetsMcAK4Ref(year);
    JecConfigReader::JesUncSetRefs jesUncAK8 = cfg.getJesUncSetsMcAK8Ref(year);

    // If AK8 is not defined for that year, mirror AK4.
    if (jesUncAK8.full.empty() && jesUncAK8.reduced.empty() && jesUncAK8.total.empty()) {
        jesUncAK8 = jesUncAK4;
    }

    addJesSystPassesFromSet("JesUncertaintySetFull",
                        jesUncAK4.full,    jesUncAK8.full,
                        runAk4, runAk8, jesPasses);
    addJesSystPassesFromSet("JesUncertaintySetReduced",
                        jesUncAK4.reduced, jesUncAK8.reduced,
                        runAk4, runAk8, jesPasses);
    addJesSystPassesFromSet("JesUncertaintySetTotal",
                        jesUncAK4.total,   jesUncAK8.total,
                        runAk4, runAk8, jesPasses);

    // -------- JER sets (AK4 driver) ----------------------------------------
    JecConfigReader::JerUncSets jerSets = cfg.getJerUncSetsMcAK4(year);

    addJerSystPassesFromSet("JerUncertaintySetFull",  jerSets.full,  jerPasses);
    addJerSystPassesFromSet("JerUncertaintySetTotal", jerSets.total, jerPasses);
}

}//namespace


#pragma once

#include <QString>
#include <vector>
#include "protocol.h"

namespace kdear {

// Per-model capability table. The wire protocol (framing, CRC, opcodes) is
// shared across the whole Nothing/CMF lineup — only the *feature set* and the
// supported ANC modes differ. This registry gates features per model so the UI
// can hide controls a given device doesn't support.
//
// Detection is by Bluetooth device name (available from the scan), matched
// case-insensitively against `nameMatch`. Unknown devices fall back to the
// CMF Buds Pro 2 profile (full features) so nothing regresses.
//
// Contributors: add a row here to support a new model. Feature flags are drawn
// from the ear-web reference (which gates by B-code). Verify ANC modes against
// your hardware.
struct ModelProfile {
    QString id;             // internal key, e.g. "espeon"
    QString displayName;    // shown in the UI
    QString assetPrefix;    // "<prefix>_left/case/right.webp" under assets/
    QString nameMatch;      // lowercase substring matched against the BT name
    bool hasANC;            // any noise-cancellation at all
    bool hasAncStrength;    // Low/Mid/Strong/Adaptive ladder (vs. just On/Off)
    bool hasEQ;             // listening-mode EQ presets (0xF01D)
    bool hasBass;           // enhanced bass (0xF051)
    std::vector<ANCLevel> ancModes;   // subset offered under "On"
};

inline const std::vector<ModelProfile>& modelRegistry() {
    static const std::vector<ANCLevel> fullAnc = {
        ANCLevel::NC_Low, ANCLevel::NC_Mid, ANCLevel::NC_Strong, ANCLevel::NC_Adaptive
    };
    static const std::vector<ModelProfile> reg = {
        // CMF Buds Pro 2 (espeon / B172) — the reference target: full features.
        // nameMatch is specific ("cmf buds pro 2") so it wins over the generic
        // "cmf buds pro" (corsola) for this product's BT name.
        { "espeon", "CMF Buds Pro 2", "espeon_black", "cmf buds pro 2",
          true, true, true, true, fullAnc },
        // CMF Buds 2a — protocol-compatible with espeon, full features.
        { "espeon2a", "CMF Buds 2a", "espeon_black", "cmf buds 2a",
          true, true, true, true, fullAnc },
        // CMF Buds (donphan / B168): NC/Transparency/Off, no strength ladder.
        { "donphan", "CMF Buds", "espeon_black", "cmf buds",
          true, false, true, true, {} },
        // Nothing Ear (entei / B171): ANC + bass, no listening-mode EQ.
        { "entei", "Nothing Ear", "espeon_black", "nothing ear",
          true, true, false, true, fullAnc },
        // Nothing Ear (a) (cleffa / B162).
        { "cleffa", "Nothing Ear (a)", "espeon_black", "nothing ear (a)",
          true, true, false, true, fullAnc },
        // Nothing Ear (2) (B155).
        { "ear2", "Nothing Ear (2)", "espeon_black", "nothing ear (2)",
          true, true, false, false, fullAnc },
        // CMF Buds Pro (corsola / B163).
        { "corsola", "CMF Buds Pro", "espeon_black", "cmf buds pro",
          true, true, false, false, fullAnc },
    };
    return reg;
}

// The fallback profile (full-featured) used when a device isn't recognised.
inline const ModelProfile& defaultProfile() { return modelRegistry().front(); }

// Resolve a profile from a Bluetooth device name. Longest nameMatch wins so
// "cmf buds pro" beats "cmf buds". Falls back to the default profile.
inline const ModelProfile& profileForName(const QString& name) {
    const QString n = name.toLower();
    const ModelProfile* best = &defaultProfile();
    int bestLen = -1;
    for (const auto& p : modelRegistry()) {
        if (!p.nameMatch.isEmpty() && n.contains(p.nameMatch)
            && p.nameMatch.length() > bestLen) {
            best = &p;
            bestLen = p.nameMatch.length();
        }
    }
    return *best;
}

}

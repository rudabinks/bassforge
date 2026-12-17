#pragma once
#include "Params.h"
#include <vector>
#include <utility>

namespace bf
{
struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values; // real (non-normalised) values; anything not listed = default
};

inline const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> presets {
        { "Init", {} },

        { "JU Wobble 1-8", {
            { "aWave", 2.f }, { "bWave", 3.f }, { "bLevel", 0.45f }, { "bOct", -1.f }, { "bFine", 7.f },
            { "subLevel", 0.6f }, { "fType", fLP24 }, { "cutoff", 260.f }, { "reso", 0.45f },
            { "dType", xSoft }, { "drive", 0.35f }, { "l1Div", d1_8 }, { "l1Shape", lSine },
            { "m1Src", sLfo1 }, { "m1Dst", tCutoff }, { "m1Amt", 0.55f },
            { "m2Src", sLfo1 }, { "m2Dst", tAWave }, { "m2Amt", 0.08f },
            { "glide", 0.05f }, { "ott", 0.35f } } },

        { "JU Talking Hoover", {
            { "aWave", 5.f }, { "aWarpMode", wBendP }, { "aWarp", 0.35f }, { "aUnison", 3.f }, { "aDetune", 0.25f },
            { "subLevel", 0.55f }, { "fType", fFormant }, { "vowel", 0.f }, { "cutoff", 1200.f }, { "reso", 0.55f },
            { "dType", xTube }, { "drive", 0.45f }, { "distPost", 1.f },
            { "l1Div", d1_8T }, { "l1Shape", lTri },
            { "m1Src", sLfo1 }, { "m1Dst", tVowel }, { "m1Amt", 0.5f },
            { "m2Src", sModEnv }, { "m2Dst", tAWarp }, { "m2Amt", 0.4f },
            { "glide", 0.06f }, { "ott", 0.45f } } },

        { "Riddim Square Yoi", {
            { "aWave", 3.f }, { "aWarpMode", wSqueeze }, { "aWarp", 0.4f },
            { "bWave", 4.f }, { "bOct", 1.f }, { "bLevel", 0.35f },
            { "subLevel", 0.6f }, { "subShape", 0.f }, { "fType", fFormant }, { "vowel", 1.f }, { "cutoff", 900.f }, { "reso", 0.65f },
            { "dType", xHard }, { "drive", 0.5f }, { "distPost", 1.f },
            { "l1Div", d1_16 }, { "l1Shape", lTri }, { "l2Div", d1_4 }, { "l2Shape", lSquare },
            { "m1Src", sLfo1 }, { "m1Dst", tVowel }, { "m1Amt", 0.45f },
            { "m2Src", sLfo2 }, { "m2Dst", tAWarp }, { "m2Amt", 0.35f },
            { "ott", 0.6f } } },

        { "Riddim Stutter", {
            { "aWave", 2.f }, { "aWarpMode", wSync }, { "aWarp", 0.25f },
            { "subLevel", 0.55f }, { "fType", fLP12 }, { "cutoff", 3500.f }, { "reso", 0.3f },
            { "dType", xFold }, { "drive", 0.35f }, { "dMix", 0.8f },
            { "l1Div", d1_16 }, { "l1Shape", lSquare }, { "l2Div", d1_8T }, { "l2Shape", lSawDown },
            { "m1Src", sLfo1 }, { "m1Dst", tVolume }, { "m1Amt", -1.f },
            { "m2Src", sLfo2 }, { "m2Dst", tAWarp }, { "m2Amt", 0.5f },
            { "ott", 0.5f } } },

        { "Neuro Reese", {
            { "aWave", 2.f }, { "aUnison", 6.f }, { "aDetune", 0.45f },
            { "bWave", 2.f }, { "bLevel", 0.6f }, { "bUnison", 6.f }, { "bDetune", 0.5f }, { "bOct", -1.f },
            { "subLevel", 0.5f }, { "fType", fLP24 }, { "cutoff", 900.f }, { "reso", 0.25f }, { "fDrive", 0.3f },
            { "dType", xTube }, { "drive", 0.4f }, { "l1Div", d1_2 }, { "l1Shape", lSine },
            { "m1Src", sLfo1 }, { "m1Dst", tCutoff }, { "m1Amt", 0.25f },
            { "m2Src", sLfo1 }, { "m2Dst", tDetune }, { "m2Amt", 0.15f },
            { "glide", 0.08f }, { "ott", 0.55f } } },

        { "FM Growl", {
            { "aWave", 7.f }, { "bWave", 0.f }, { "bOct", 1.f }, { "bLevel", 0.f }, { "fm", 0.35f },
            { "subLevel", 0.6f }, { "fType", fBP }, { "cutoff", 700.f }, { "reso", 0.5f },
            { "dType", xFold }, { "drive", 0.4f }, { "distPost", 1.f },
            { "l1Div", d1_8 }, { "l1Shape", lSawDown },
            { "m1Src", sLfo1 }, { "m1Dst", tFM }, { "m1Amt", 0.45f },
            { "m2Src", sLfo1 }, { "m2Dst", tCutoff }, { "m2Amt", 0.35f },
            { "m3Src", sModEnv }, { "m3Dst", tAWave }, { "m3Amt", -0.3f },
            { "ott", 0.6f } } },

        { "Tearout Screech", {
            { "aWave", 2.f }, { "aWarpMode", wSync }, { "aWarp", 0.3f }, { "aUnison", 2.f }, { "aDetune", 0.2f },
            { "subLevel", 0.5f }, { "fType", fCombP }, { "cutoff", 220.f }, { "reso", 0.55f },
            { "dType", xHard }, { "drive", 0.55f }, { "distPost", 1.f },
            { "l1Div", d1_16T }, { "l1Shape", lSawDown },
            { "m1Src", sLfo1 }, { "m1Dst", tAWarp }, { "m1Amt", 0.6f },
            { "m2Src", sLfo1 }, { "m2Dst", tCutoff }, { "m2Amt", 0.3f },
            { "ott", 0.6f } } },

        { "Pure Sub", {
            { "aLevel", 0.f }, { "subLevel", 1.f }, { "subOct", 0.f }, { "fType", fLP12 }, { "cutoff", 400.f },
            { "dType", xSoft }, { "drive", 0.1f }, { "ott", 0.f }, { "m7Amt", 0.f }, { "m8Amt", 0.f } } },

        { "Classic Wub", {
            { "aWave", 2.f }, { "bWave", 3.f }, { "bLevel", 0.5f }, { "bFine", -12.f }, { "aFine", 8.f },
            { "subLevel", 0.6f }, { "fType", fLP24 }, { "cutoff", 180.f }, { "reso", 0.55f }, { "fDrive", 0.4f },
            { "dType", xSoft }, { "drive", 0.45f }, { "distPost", 1.f },
            { "l1Div", d1_4 }, { "l1Shape", lSine },
            { "m1Src", sLfo1 }, { "m1Dst", tCutoff }, { "m1Amt", 0.6f },
            { "ott", 0.3f } } },

        { "Pitch Dive Drop", {
            { "aWave", 3.f }, { "aWarpMode", wBendM }, { "aWarp", 0.3f },
            { "subLevel", 0.6f }, { "fType", fLP24 }, { "cutoff", 1400.f }, { "reso", 0.3f },
            { "dType", xTube }, { "drive", 0.5f }, { "mD", 0.5f },
            { "m1Src", sModEnv }, { "m1Dst", tAPitch }, { "m1Amt", 0.5f },
            { "m2Src", sModEnv }, { "m2Dst", tCutoff }, { "m2Amt", 0.4f },
            { "ott", 0.4f } } },

        { "Metal Bite", {
            { "aWave", 6.f }, { "aWarpMode", wQuant }, { "aWarp", 0.35f },
            { "bWave", 2.f }, { "bLevel", 0.3f }, { "bSemi", 7.f },
            { "subLevel", 0.5f }, { "fType", fBP }, { "cutoff", 1500.f }, { "reso", 0.4f },
            { "dType", xRect }, { "drive", 0.4f }, { "distPost", 1.f },
            { "l1Div", d1_8D }, { "l1Shape", lSH }, { "l2Div", d1_16 }, { "l2Shape", lTri },
            { "m1Src", sLfo1 }, { "m1Dst", tCutoff }, { "m1Amt", 0.35f },
            { "m2Src", sLfo2 }, { "m2Dst", tAWave }, { "m2Amt", 0.12f },
            { "ott", 0.6f } } },

        { "Bitcrush Wob 1-8T", {
            { "aWave", 4.f }, { "aWarpMode", wMirror }, { "aWarp", 0.5f },
            { "subLevel", 0.55f }, { "fType", fLP12 }, { "cutoff", 600.f }, { "reso", 0.5f },
            { "dType", xDown }, { "drive", 0.35f }, { "dMix", 0.7f },
            { "l1Div", d1_8T }, { "l1Shape", lExp },
            { "m1Src", sLfo1 }, { "m1Dst", tCutoff }, { "m1Amt", 0.5f },
            { "m2Src", sLfo1 }, { "m2Dst", tDrive }, { "m2Amt", 0.3f },
            { "ott", 0.45f } } },

        { "Self PM Riddim Lead", {
            { "aWave", 1.f }, { "aWarpMode", wSelfPM }, { "aWarp", 0.6f }, { "aOct", 0.f },
            { "bWave", 3.f }, { "bLevel", 0.25f }, { "bOct", -1.f },
            { "subLevel", 0.55f }, { "fType", fNotch }, { "cutoff", 800.f }, { "reso", 0.3f },
            { "dType", xHard }, { "drive", 0.45f },
            { "l1Div", d1_16 }, { "l1Shape", lSine }, { "l2Div", d1_2 }, { "l2Shape", lTri },
            { "m1Src", sLfo1 }, { "m1Dst", tAWarp }, { "m1Amt", 0.35f },
            { "m2Src", sLfo2 }, { "m2Dst", tCutoff }, { "m2Amt", 0.5f },
            { "ott", 0.55f } } },
    };
    return presets;
}
} // namespace bf

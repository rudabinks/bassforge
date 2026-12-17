#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace bf
{
// ---------- Choice lists (order == enum order) ----------
inline const juce::StringArray warpNames { "Off", "Sync", "Bend +", "Bend -", "Squeeze", "Mirror", "Quantize", "Self PM" };
enum Warp { wOff, wSync, wBendP, wBendM, wSqueeze, wMirror, wQuant, wSelfPM };

inline const juce::StringArray filterNames { "LP 12", "LP 24", "BP", "HP", "Notch", "Formant", "Comb +", "Comb -" };
enum FilterType { fLP12, fLP24, fBP, fHP, fNotch, fFormant, fCombP, fCombM };

inline const juce::StringArray distNames { "Off", "Soft", "Hard", "Fold", "Tube", "Bitcrush", "Downsample", "Rectify" };
enum DistType { xOff, xSoft, xHard, xFold, xTube, xCrush, xDown, xRect };

inline const juce::StringArray lfoShapeNames { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "S&H", "Smooth Rnd", "Exp Down" };
enum LfoShape { lSine, lTri, lSawUp, lSawDown, lSquare, lSH, lSmooth, lExp };

inline const juce::StringArray divNames { "4/1", "2/1", "1/1", "1/2", "1/2T", "1/4D", "1/4", "1/4T",
                                          "1/8D", "1/8", "1/8T", "1/16D", "1/16", "1/16T", "1/32", "1/32T" };
inline const float divBeats[] { 16.f, 8.f, 4.f, 2.f, 4.f / 3.f, 1.5f, 1.f, 2.f / 3.f,
                                0.75f, 0.5f, 1.f / 3.f, 0.375f, 0.25f, 1.f / 6.f, 0.125f, 1.f / 12.f };
enum Div { d4_1, d2_1, d1_1, d1_2, d1_2T, d1_4D, d1_4, d1_4T, d1_8D, d1_8, d1_8T, d1_16D, d1_16, d1_16T, d1_32, d1_32T };

inline const juce::StringArray modSrcNames { "None", "LFO 1", "LFO 2", "Mod Env", "Amp Env", "Velocity", "Mod Wheel",
                                             "Key", "Macro 1", "Macro 2", "Macro 3", "Macro 4", "Note Rnd" };
enum ModSrc { sNone, sLfo1, sLfo2, sModEnv, sAmpEnv, sVel, sWheel, sKey, sM1, sM2, sM3, sM4, sRnd, sNumSrc };

inline const juce::StringArray modDstNames { "None", "A Wave", "A Warp", "A Pitch", "A Level", "B Wave", "B Warp",
                                             "B Pitch", "B Level", "FM", "Sub Level", "Noise", "Cutoff", "Resonance",
                                             "Vowel", "Drive", "Dist Mix", "Detune", "Volume", "Pan" };
enum ModDst { tNone, tAWave, tAWarp, tAPitch, tALevel, tBWave, tBWarp, tBPitch, tBLevel, tFM, tSub, tNoise,
              tCutoff, tReso, tVowel, tDrive, tDistMix, tDetune, tVolume, tPan, tNumDst };

inline const juce::StringArray voiceModeNames { "Poly", "Mono", "Legato" };
enum VoiceMode { vPoly, vMono, vLegato };

inline const juce::StringArray subOctNames { "-1 Oct", "-2 Oct" };
inline const juce::StringArray subShapeNames { "Sine", "Square", "Triangle" };

inline const juce::StringArray waveFrameNames { "Sine", "Triangle", "Saw", "Square", "Pulse", "Yoi", "Metal", "Growl" };

constexpr int numSlots = 8;
constexpr int numWaveFrames = 8;

inline juce::String slotId (int slot, const char* what) { return "m" + juce::String (slot + 1) + what; }

// ---------- Layout ----------
inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;

    auto pct = [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; };
    auto hz  = [] (float v, int) { return v < 1000.f ? String (v, v < 10.f ? 2 : 0) + " Hz" : String (v / 1000.f, 2) + " kHz"; };
    auto sec = [] (float v, int) { return v < 1.f ? String (roundToInt (v * 1000.f)) + " ms" : String (v, 2) + " s"; };
    auto num = [] (float v, int) { return String (v, 2); };

    auto addF = [&] (const String& id, const String& name, NormalisableRange<float> r, float def,
                     std::function<String (float, int)> fmt)
    {
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                                                             AudioParameterFloatAttributes().withStringFromValueFunction (fmt)));
    };
    auto addI = [&] (const String& id, const String& name, int lo, int hi, int def)
    { ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, lo, hi, def)); };
    auto addC = [&] (const String& id, const String& name, const StringArray& c, int def)
    { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, c, def)); };
    auto addB = [&] (const String& id, const String& name, bool def)
    { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };

    auto logR = [] (float lo, float hi) { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (std::sqrt (lo * hi)); return r; };
    auto timeR = [] (float lo, float hi, float centre) { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); return r; };

    // Oscillators
    struct OscDef { const char* pre; const char* nm; float lvl; };
    const OscDef oscDefs[] { { "a", "Osc A", 0.8f }, { "b", "Osc B", 0.0f } };
    for (const auto& od : oscDefs)
    {
        String p (od.pre), n (od.nm);
        const float lvl = od.lvl;
        addF (p + "Wave", n + " Wave", { 0.f, 7.f }, 2.f,
              [] (float v, int) { int i = juce::jlimit (0, 6, (int) v); float f = v - (float) i;
                                  if (v >= 6.999f) return waveFrameNames[7];
                                  return f < 0.02f ? waveFrameNames[i] : waveFrameNames[i] + ">" + waveFrameNames[i + 1] + " " + String (roundToInt (f * 100)) + "%"; });
        addC (p + "WarpMode", n + " Warp Mode", warpNames, 0);
        addF (p + "Warp", n + " Warp", { 0.f, 1.f }, 0.f, pct);
        addI (p + "Oct", n + " Octave", -3, 3, 0);
        addI (p + "Semi", n + " Semi", -12, 12, 0);
        addF (p + "Fine", n + " Fine", { -100.f, 100.f }, 0.f, [] (float v, int) { return String (roundToInt (v)) + " ct"; });
        addI (p + "Unison", n + " Unison", 1, 8, 1);
        addF (p + "Detune", n + " Detune", { 0.f, 1.f }, 0.2f, pct);
        addF (p + "Level", n + " Level", { 0.f, 1.f }, lvl, pct);
    }
    addF ("subLevel", "Sub Level", { 0.f, 1.f }, 0.5f, pct);
    addC ("subOct", "Sub Octave", subOctNames, 0);
    addC ("subShape", "Sub Shape", subShapeNames, 0);
    addF ("noise", "Noise", { 0.f, 1.f }, 0.f, pct);
    addF ("fm", "FM B>A", { 0.f, 1.f }, 0.f, pct);

    // Filter
    addC ("fType", "Filter Type", filterNames, fLP24);
    addF ("cutoff", "Cutoff", logR (20.f, 20000.f), 2000.f, hz);
    addF ("reso", "Resonance", { 0.f, 1.f }, 0.2f, pct);
    addF ("fDrive", "Filter Drive", { 0.f, 1.f }, 0.f, pct);
    addF ("keyTrack", "Key Track", { 0.f, 1.f }, 0.f, pct);
    addF ("vowel", "Vowel", { 0.f, 4.f }, 0.f,
          [] (float v, int) { const char* vs[] { "A", "E", "I", "O", "U" }; return String (vs[juce::jlimit (0, 4, roundToInt (v))]) + " (" + String (v, 2) + ")"; });

    // Distortion
    addC ("dType", "Dist Type", distNames, xSoft);
    addF ("drive", "Drive", { 0.f, 1.f }, 0.2f, pct);
    addF ("dMix", "Dist Mix", { 0.f, 1.f }, 1.f, pct);
    addB ("distPost", "Dist After Filter", false);

    // Envelopes
    addF ("aA", "Amp Attack", timeR (0.001f, 5.f, 0.25f), 0.002f, sec);
    addF ("aD", "Amp Decay", timeR (0.001f, 5.f, 0.5f), 0.3f, sec);
    addF ("aS", "Amp Sustain", { 0.f, 1.f }, 1.f, pct);
    addF ("aR", "Amp Release", timeR (0.001f, 5.f, 0.5f), 0.08f, sec);
    addF ("velSens", "Velocity Sens", { 0.f, 1.f }, 0.3f, pct);
    addF ("mA", "Mod Attack", timeR (0.001f, 5.f, 0.25f), 0.001f, sec);
    addF ("mD", "Mod Decay", timeR (0.001f, 5.f, 0.5f), 0.4f, sec);
    addF ("mS", "Mod Sustain", { 0.f, 1.f }, 0.f, pct);
    addF ("mR", "Mod Release", timeR (0.001f, 5.f, 0.5f), 0.2f, sec);

    // LFOs
    for (int i = 1; i <= 2; ++i)
    {
        String p = "l" + String (i), n = "LFO " + String (i);
        addC (p + "Shape", n + " Shape", lfoShapeNames, lSine);
        addB (p + "Sync", n + " Sync", true);
        addC (p + "Div", n + " Division", divNames, i == 1 ? d1_8 : d1_4);
        addF (p + "Rate", n + " Rate", logR (0.05f, 30.f), 2.f, hz);
        addB (p + "Retrig", n + " Retrig", true);
    }

    // Voice
    addC ("mode", "Voice Mode", voiceModeNames, vLegato);
    addI ("voices", "Poly Voices", 1, 16, 8);
    addF ("glide", "Glide", timeR (0.f, 1.f, 0.15f), 0.f, sec);
    addI ("bend", "Bend Range", 0, 24, 2);

    // Macros
    for (int i = 1; i <= 4; ++i)
        addF ("macro" + String (i), "Macro " + String (i), { 0.f, 1.f }, 0.f, pct);

    // Mod matrix (slots 5-8 pre-routed to macros)
    const int defSrc[] { sNone, sNone, sNone, sNone, sM4, sM3, sM1, sM2 };
    const int defDst[] { tNone, tNone, tNone, tNone, tFM, tAWave, tCutoff, tDrive };
    const float defAmt[] { 0, 0, 0, 0, 0.5f, 0.5f, 0.6f, 0.6f };
    for (int s = 0; s < numSlots; ++s)
    {
        String n = "Mod " + String (s + 1);
        addC (slotId (s, "Src"), n + " Source", modSrcNames, defSrc[s]);
        addC (slotId (s, "Dst"), n + " Dest", modDstNames, defDst[s]);
        addF (slotId (s, "Amt"), n + " Amount", { -1.f, 1.f }, defAmt[s], num);
    }

    // FX / master
    addF ("ott", "OTT Depth", { 0.f, 1.f }, 0.2f, pct);
    addF ("revMix", "Reverb Mix", { 0.f, 1.f }, 0.f, pct);
    addF ("revSize", "Reverb Size", { 0.f, 1.f }, 0.5f, pct);
    addB ("clip", "Soft Clip", true);
    addF ("master", "Master", { -36.f, 6.f }, -6.f, [] (float v, int) { return String (v, 1) + " dB"; });

    return { ps.begin(), ps.end() };
}
} // namespace bf

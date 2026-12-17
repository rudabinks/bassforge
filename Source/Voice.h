#pragma once
#include "Params.h"
#include "Wavetable.h"
#include <array>

namespace bf
{
// Snapshot of all parameters for one block (read once, shared by all voices)
struct SynthParams
{
    float sampleRate = 44100.f;
    float wave[2] {}, warpAmt[2] {}, pitchOff[2] {}, detune[2] {}, level[2] {};
    int warpMode[2] {}, unison[2] { 1, 1 };
    float subLevel = 0, noise = 0, fm = 0;
    int subOct = 0, subShape = 0;
    int fType = 0; float cutoff = 1000, reso = 0, fDrive = 0, keyTrack = 0, vowel = 0;
    int dType = 0; float drive = 0, dMix = 1; bool distPost = false;
    juce::ADSR::Parameters ampEnv, modEnv;
    float velSens = 0.3f;
    int lfoShape[2] {}; float lfoHz[2] { 1, 1 }; bool lfoRetrig[2] { true, true };
    double lfoGlobalPhase[2] {}; double lfoGlobalInc[2] {};
    int mode = 0; float glide = 0, bendRange = 2;
    float macro[4] {}, modWheel = 0, pitchBend = 0;
    int mSrc[numSlots] {}, mDst[numSlots] {}; float mAmt[numSlots] {};
};

// ---------------- helpers ----------------
inline float fracf (float x) noexcept { return x - std::floor (x); }

inline float warpPhase (float ph, int mode, float w) noexcept
{
    switch (mode)
    {
        case wSync:    return fracf (ph * (1.f + 7.f * w));
        case wBendP:   return std::pow (ph, 1.f / (1.f + 4.f * w));
        case wBendM:   return std::pow (ph, 1.f + 4.f * w);
        case wSqueeze: { const float d = 0.5f - 0.48f * w; return ph < d ? ph / d * 0.5f : 0.5f + (ph - d) / (1.f - d) * 0.5f; }
        case wMirror:  { const float m = ph < 0.5f ? ph : 1.f - ph; return ph + w * (m - ph); }
        case wQuant:   { const float steps = 64.f - 61.f * w; return std::floor (ph * steps) / steps; }
        case wSelfPM:  return fracf (ph + w * 0.35f * std::sin (juce::MathConstants<float>::twoPi * ph));
        default:       return ph;
    }
}

inline float warpBandwidth (int mode, float w) noexcept
{
    switch (mode)
    {
        case wSync:   return 1.f + 7.f * w;
        case wBendP:
        case wBendM:  return 1.f + 3.f * w;
        case wSelfPM: return 1.f + 2.f * w;
        default:      return 1.f;
    }
}

inline float distort (float x, int type, float drive, float& hold, int& counter, int holdLen) noexcept
{
    const float g = juce::Decibels::decibelsToGain (drive * 36.f);
    switch (type)
    {
        case xSoft: return std::tanh (g * x);
        case xHard: return juce::jlimit (-1.f, 1.f, g * x);
        case xFold: { const float y = 0.25f * g * x + 0.25f; return 4.f * std::abs (y - std::round (y)) - 1.f; }
        case xTube: { const float b = 0.35f * drive; return (std::tanh (g * x + b) - std::tanh (b)) * 0.9f; }
        case xCrush: { const float levels = std::pow (2.f, 15.f - 13.f * drive); return std::round (x * levels) / levels; }
        case xDown:
            if (--counter <= 0) { hold = x; counter = holdLen; }
            return hold;
        case xRect: { const float y = std::tanh (g * x); return y + 0.75f * (std::abs (y) - y); }
        default: return x;
    }
}

// Cytomic/TPT state variable filter (one channel)
struct SVF
{
    float ic1 = 0, ic2 = 0;
    float g = 0.1f, k = 1.f, a1 = 0, a2 = 0, a3 = 0;
    void set (float cutoff, float sr, float kk) noexcept
    {
        g = std::tan (juce::MathConstants<float>::pi * juce::jlimit (10.f, sr * 0.49f, cutoff) / sr);
        k = kk;
        a1 = 1.f / (1.f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void copyCoefs (const SVF& o) noexcept { g = o.g; k = o.k; a1 = o.a1; a2 = o.a2; a3 = o.a3; }
    inline void tick (float v0, float& lp, float& bp, float& hp) noexcept
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.f * v1 - ic1; ic2 = 2.f * v2 - ic2;
        lp = v2; bp = v1; hp = v0 - k * v1 - v2;
    }
    void reset() noexcept { ic1 = ic2 = 0; }
};

// ---------------- Voice ----------------
class Voice
{
public:
    static constexpr int maxUnison = 8;
    static constexpr int ctrlRate = 16;
    static constexpr int combSize = 8192;

    void prepare (double sr)
    {
        sampleRate = (float) sr;
        ampEnv.setSampleRate (sr);
        modEnv.setSampleRate (sr);
        for (auto& c : comb) c.assign (combSize, 0.f);
        reset();
    }

    void reset()
    {
        ampEnv.reset(); modEnv.reset();
        for (auto& s : svf) for (auto& f : s) f.reset();
        for (auto& s : form) for (auto& f : s) f.reset();
        for (auto& c : comb) std::fill (c.begin(), c.end(), 0.f);
        active = false; held = false; note = -1;
    }

    // retrigger: restart envelopes. jump: snap pitch instantly (no glide)
    void noteOn (int newNote, float vel, bool retrigger, float glideFrom, const SynthParams& p)
    {
        const bool wasActive = active;
        note = newNote; held = true; active = true;
        targetPitch = (float) newNote;
        if (! wasActive || p.glide <= 0.0005f) currentPitch = glideFrom >= 0 ? glideFrom : (float) newNote;
        if (p.glide <= 0.0005f) currentPitch = targetPitch;

        if (retrigger || ! wasActive)
        {
            velocity = vel;
            noteRnd = rng.nextFloat() * 2.f - 1.f;
            ampEnv.setParameters (p.ampEnv); modEnv.setParameters (p.modEnv);
            ampEnv.noteOn(); modEnv.noteOn();
            for (int i = 0; i < 2; ++i)
                if (p.lfoRetrig[i]) { lfoPhase[i] = 0.0; lfoLastFrac[i] = 1.f; }
            if (! wasActive)
            {
                for (int o = 0; o < 2; ++o)
                    for (int j = 0; j < maxUnison; ++j)
                        phase[o][j] = (j == 0) ? 0.f : rng.nextFloat();
                subPhase = 0.f;
                for (auto& s : svf) for (auto& f : s) f.reset();
                for (auto& s : form) for (auto& f : s) f.reset();
                for (auto& c : comb) std::fill (c.begin(), c.end(), 0.f);
            }
        }
        age = ++ageCounter;
    }

    void noteOff() { held = false; ampEnv.noteOff(); modEnv.noteOff(); }
    void setTarget (int newNote) { note = newNote; targetPitch = (float) newNote; age = ++ageCounter; }

    bool isActive() const noexcept { return active; }
    float getCurrentLevel() const noexcept { return lastAmp; }

    int note = -1;
    bool held = false;
    uint64_t age = 0;

    void render (float* outL, float* outR, int startSample, int numSamples, const SynthParams& p)
    {
        if (! active) return;
        ampEnv.setParameters (p.ampEnv);
        modEnv.setParameters (p.modEnv);

        int pos = 0;
        while (pos < numSamples)
        {
            const int n = std::min (ctrlRate, numSamples - pos);
            control (p, startSample + pos, n);
            renderChunk (outL + startSample + pos, outR + startSample + pos, n, p);
            pos += n;
            if (! ampEnv.isActive()) { active = false; held = false; lastAmp = 0; break; }
        }
    }

private:
    const WavetableBank& wt = WavetableBank::get();
    float sampleRate = 44100.f;
    juce::ADSR ampEnv, modEnv;
    juce::Random rng { juce::Time::currentTimeMillis() };
    static inline uint64_t ageCounter = 0;

    bool active = false;
    float velocity = 1.f, noteRnd = 0.f;
    float currentPitch = 60.f, targetPitch = 60.f;
    float phase[2][maxUnison] {};
    float subPhase = 0.f;
    double lfoPhase[2] {};
    float lfoLastFrac[2] { 1.f, 1.f }, lfoRand[2] {}, lfoRandPrev[2] {};
    float modEnvVal = 0.f, ampEnvVal = 0.f, lastAmp = 0.f;

    // per-chunk control values
    float cWave[2] {}, cWarp[2] {}, cLevel[2] {};
    float cInc[2][maxUnison] {}, cPanL[2][maxUnison] {}, cPanR[2][maxUnison] {};
    int cUni[2] { 1, 1 }, cMip[2] {};
    float cUniNorm[2] { 1, 1 };
    float cSubInc = 0, cSub = 0, cNoise = 0, cFm = 0, cDrive = 0, cDistMix = 1, cVol = 1, cPanGL = 1, cPanGR = 1;
    float cFormGain[3] {};
    float cCombDelay = 100.f, cCombFb = 0.f, cFDriveGain = 1.f;
    int cHoldLen = 1;

    SVF svf[2][2];   // [stage][channel]
    SVF form[3][2];  // [formant][channel]
    std::array<std::vector<float>, 2> comb;
    int combWrite = 0;
    float dsHold[2] {}; int dsCount[2] {};

    float lfoValue (int i, float frac, int shape) noexcept
    {
        constexpr float twoPi = juce::MathConstants<float>::twoPi;
        if (frac < lfoLastFrac[i]) { lfoRandPrev[i] = lfoRand[i]; lfoRand[i] = rng.nextFloat() * 2.f - 1.f; }
        lfoLastFrac[i] = frac;
        switch (shape)
        {
            case lSine:    return std::sin (twoPi * frac);
            case lTri:     return 1.f - 4.f * std::abs (frac - 0.5f) ;
            case lSawUp:   return 2.f * frac - 1.f;
            case lSawDown: return 1.f - 2.f * frac;
            case lSquare:  return frac < 0.5f ? 1.f : -1.f;
            case lSH:      return lfoRand[i];
            case lSmooth:  { const float t = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * frac); return lfoRandPrev[i] + t * (lfoRand[i] - lfoRandPrev[i]); }
            case lExp:     return 2.f * std::exp (-5.f * frac) - 1.f;
            default:       return 0.f;
        }
    }

    void control (const SynthParams& p, int blockOffset, int n)
    {
        const float sr = sampleRate;
        // LFOs
        float lfo[2];
        for (int i = 0; i < 2; ++i)
        {
            double ph;
            if (p.lfoRetrig[i]) { ph = lfoPhase[i]; lfoPhase[i] += p.lfoHz[i] / sr * n; }
            else ph = p.lfoGlobalPhase[i] + p.lfoGlobalInc[i] * blockOffset;
            lfo[i] = lfoValue (i, (float) (ph - std::floor (ph)), p.lfoShape[i]);
        }

        // glide
        if (p.glide > 0.0005f)
        {
            const float coef = 1.f - std::exp (-(float) n / (p.glide * 0.4f * sr));
            currentPitch += (targetPitch - currentPitch) * coef;
        }
        else currentPitch = targetPitch;

        // Mod sources
        float src[sNumSrc] {};
        src[sLfo1] = lfo[0]; src[sLfo2] = lfo[1];
        src[sModEnv] = modEnvVal; src[sAmpEnv] = ampEnvVal;
        src[sVel] = velocity; src[sWheel] = p.modWheel;
        src[sKey] = (currentPitch - 60.f) / 48.f;
        for (int m = 0; m < 4; ++m) src[sM1 + m] = p.macro[m];
        src[sRnd] = noteRnd;

        float mod[tNumDst] {};
        for (int s = 0; s < numSlots; ++s)
            if (p.mSrc[s] > sNone && p.mSrc[s] < sNumSrc && p.mDst[s] > tNone && p.mDst[s] < tNumDst)
                mod[p.mDst[s]] += src[p.mSrc[s]] * p.mAmt[s];

        const float bend = p.pitchBend * p.bendRange;
        const float basePitch = currentPitch + bend;
        const float detune = juce::jlimit (0.f, 1.f, 0.f + mod[tDetune]);

        const int dWave[2] { tAWave, tBWave }, dWarp[2] { tAWarp, tBWarp }, dPitch[2] { tAPitch, tBPitch }, dLevel[2] { tALevel, tBLevel };
        for (int o = 0; o < 2; ++o)
        {
            cWave[o]  = juce::jlimit (0.f, 6.9999f + 0.0001f, p.wave[o] + mod[dWave[o]] * 7.f);
            cWave[o]  = std::min (cWave[o], 7.f);
            cWarp[o]  = juce::jlimit (0.f, 1.f, p.warpAmt[o] + mod[dWarp[o]]);
            cLevel[o] = juce::jlimit (0.f, 1.f, p.level[o] + mod[dLevel[o]]);
            const float semis = basePitch + p.pitchOff[o] + mod[dPitch[o]] * 24.f;
            const float freq = 440.f * std::pow (2.f, (semis - 69.f) / 12.f);
            const int uni = p.unison[o];
            cUni[o] = uni;
            cUniNorm[o] = 1.f / std::sqrt ((float) uni);
            const float det = juce::jlimit (0.f, 1.f, p.detune[o] + detune);
            for (int j = 0; j < uni; ++j)
            {
                const float spread = uni > 1 ? ((float) j / (float) (uni - 1)) * 2.f - 1.f : 0.f;
                const float ds = spread * det * det * 0.7f; // up to +-0.7 semitone
                cInc[o][j] = juce::jlimit (0.f, 0.49f, freq * std::pow (2.f, ds / 12.f) / sr);
                const float pan = spread * 0.85f;
                cPanL[o][j] = std::sqrt (0.5f * (1.f - pan));
                cPanR[o][j] = std::sqrt (0.5f * (1.f + pan));
            }
            cMip[o] = WavetableBank::mipFor (freq * warpBandwidth (p.warpMode[o], cWarp[o]) * (o == 0 ? 1.f + 2.f * p.fm : 1.f), sr);
        }

        const float subFreq = 440.f * std::pow (2.f, (basePitch - 69.f) / 12.f) * (p.subOct == 0 ? 0.5f : 0.25f);
        cSubInc = subFreq / sr;
        cSub = juce::jlimit (0.f, 1.f, p.subLevel + mod[tSub]);
        cNoise = juce::jlimit (0.f, 1.f, p.noise + mod[tNoise]);
        cFm = juce::jlimit (0.f, 1.f, p.fm + mod[tFM]);
        cDrive = juce::jlimit (0.f, 1.f, p.drive + mod[tDrive]);
        cDistMix = juce::jlimit (0.f, 1.f, p.dMix + mod[tDistMix]);
        cHoldLen = 1 + (int) (cDrive * cDrive * 40.f);
        cVol = juce::jlimit (0.f, 1.5f, 1.f + mod[tVolume]);
        const float pan = juce::jlimit (-1.f, 1.f, mod[tPan]);
        cPanGL = std::sqrt (1.f - pan) ; cPanGR = std::sqrt (1.f + pan);
        cPanGL = std::min (cPanGL, 1.f); cPanGR = std::min (cPanGR, 1.f);

        // Filter
        float cutoff = p.cutoff * std::pow (2.f, mod[tCutoff] * 8.f + p.keyTrack * (currentPitch - 60.f) / 12.f);
        cutoff = juce::jlimit (20.f, 20000.f, cutoff);
        const float reso = juce::jlimit (0.f, 1.f, p.reso + mod[tReso]);
        cFDriveGain = juce::Decibels::decibelsToGain (p.fDrive * 24.f);
        if (p.fType == fFormant)
        {
            static const float F[5][3] { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 300, 870, 2240 } };
            static const float G[3] { 1.f, 0.6f, 0.35f };
            const float v = juce::jlimit (0.f, 4.f, p.vowel + mod[tVowel] * 4.f);
            const int v0 = std::min (3, (int) v); const float vf = v - (float) v0;
            const float shift = std::pow (2.f, std::log2 (cutoff / 1000.f) * 0.35f);
            const float k = 0.3f * (1.f - reso) + 0.04f;
            for (int f = 0; f < 3; ++f)
            {
                const float fr = (F[v0][f] + vf * (F[v0 + 1][f] - F[v0][f])) * shift;
                form[f][0].set (fr, sr, k); form[f][1].copyCoefs (form[f][0]);
                cFormGain[f] = G[f] * k * 2.5f;
            }
        }
        else if (p.fType == fCombP || p.fType == fCombM)
        {
            cCombDelay = juce::jlimit (2.f, (float) combSize - 4.f, sr / std::max (cutoff, 25.f));
            cCombFb = (p.fType == fCombP ? 1.f : -1.f) * (0.3f + 0.67f * reso);
        }
        else
        {
            const float k = 2.f - 1.96f * reso;
            svf[0][0].set (cutoff, sr, k);
            svf[0][1].copyCoefs (svf[0][0]); svf[1][0].copyCoefs (svf[0][0]); svf[1][1].copyCoefs (svf[0][0]);
        }
    }

    inline float oscSample (int o, int j, float extraPM, const SynthParams& p) noexcept
    {
        float ph = phase[o][j];
        phase[o][j] = fracf (ph + cInc[o][j]);
        ph = fracf (ph + extraPM);
        ph = warpPhase (ph, p.warpMode[o], cWarp[o]);
        return wt.read (cWave[o], cMip[o], ph);
    }

    inline float filterSample (int ch, float x, const SynthParams& p) noexcept
    {
        if (p.fDrive > 0.001f) x = std::tanh (x * cFDriveGain);
        float lp, bp, hp;
        switch (p.fType)
        {
            case fLP12: svf[0][ch].tick (x, lp, bp, hp); return lp;
            case fLP24: svf[0][ch].tick (x, lp, bp, hp); svf[1][ch].tick (lp, lp, bp, hp); return lp;
            case fBP:   svf[0][ch].tick (x, lp, bp, hp); return bp * svf[0][ch].k;
            case fHP:   svf[0][ch].tick (x, lp, bp, hp); return hp;
            case fNotch: svf[0][ch].tick (x, lp, bp, hp); return lp + hp;
            case fFormant:
            {
                float y = 0.f;
                for (int f = 0; f < 3; ++f) { form[f][ch].tick (x, lp, bp, hp); y += bp * cFormGain[f]; }
                return y;
            }
            case fCombP:
            case fCombM:
            {
                auto& buf = comb[(size_t) ch];
                float rp = (float) combWrite - cCombDelay;
                if (rp < 0) rp += (float) combSize;
                const int i0 = (int) rp; const int i1 = (i0 + 1) % combSize; const float t = rp - (float) i0;
                const float d = buf[(size_t) i0] + t * (buf[(size_t) i1] - buf[(size_t) i0]);
                const float y = x + cCombFb * d;
                buf[(size_t) combWrite] = std::tanh (y);
                return y * (1.f - 0.5f * std::abs (cCombFb));
            }
            default: return x;
        }
    }

    void renderChunk (float* L, float* R, int n, const SynthParams& p)
    {
        const float velGain = 1.f - p.velSens * (1.f - velocity);
        const bool useB = cLevel[1] > 0.0001f || cFm > 0.0001f;
        const bool useA = cLevel[0] > 0.0001f;
        const bool useDist = p.dType != xOff;

        for (int i = 0; i < n; ++i)
        {
            float l = 0.f, r = 0.f;

            float bMono = 0.f;
            if (useB)
            {
                for (int j = 0; j < cUni[1]; ++j)
                {
                    const float s = oscSample (1, j, 0.f, p);
                    bMono += s;
                    l += s * cPanL[1][j] * cLevel[1] * cUniNorm[1];
                    r += s * cPanR[1][j] * cLevel[1] * cUniNorm[1];
                }
                bMono /= (float) cUni[1];
            }
            if (useA)
            {
                const float pm = cFm * 1.5f * bMono;
                for (int j = 0; j < cUni[0]; ++j)
                {
                    const float s = oscSample (0, j, pm, p);
                    l += s * cPanL[0][j] * cLevel[0] * cUniNorm[0];
                    r += s * cPanR[0][j] * cLevel[0] * cUniNorm[0];
                }
            }
            else if (cFm > 0) // keep A phase running
                for (int j = 0; j < cUni[0]; ++j) phase[0][j] = fracf (phase[0][j] + cInc[0][j]);

            // Sub (mono, centred)
            if (cSub > 0.0001f)
            {
                const float sp = subPhase; subPhase = fracf (subPhase + cSubInc);
                const float sn = std::sin (juce::MathConstants<float>::twoPi * sp);
                float s = sn;
                if (p.subShape == 1) s = std::tanh (sn * 5.f) * 0.9f;
                else if (p.subShape == 2) s = 1.f - 4.f * std::abs (fracf (sp + 0.25f) - 0.5f);
                l += s * cSub * 0.7071f; r += s * cSub * 0.7071f;
            }
            if (cNoise > 0.0001f)
            {
                l += (rng.nextFloat() * 2.f - 1.f) * cNoise * 0.5f;
                r += (rng.nextFloat() * 2.f - 1.f) * cNoise * 0.5f;
            }

            float ch[2] { l, r };
            for (int c = 0; c < 2; ++c)
            {
                float x = ch[c];
                if (useDist && ! p.distPost) x += cDistMix * (distort (x, p.dType, cDrive, dsHold[c], dsCount[c], cHoldLen) - x);
                x = filterSample (c, x, p);
                if (useDist && p.distPost) x += cDistMix * (distort (x, p.dType, cDrive, dsHold[c], dsCount[c], cHoldLen) - x);
                ch[c] = x;
            }
            combWrite = (combWrite + 1) % combSize;

            ampEnvVal = ampEnv.getNextSample();
            modEnvVal = modEnv.getNextSample();
            const float amp = ampEnvVal * velGain * cVol * 0.5f;
            lastAmp = ampEnvVal;
            L[i] += ch[0] * amp * cPanGL;
            R[i] += ch[1] * amp * cPanGR;
        }
    }
};
} // namespace bf

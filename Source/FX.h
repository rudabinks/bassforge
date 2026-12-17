#pragma once
#include <juce_dsp/juce_dsp.h>

namespace bf
{
// 3-band upward/downward compressor in the spirit of "OTT"
class OTT
{
public:
    void prepare (double sr, int blockSize)
    {
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) std::max (1, blockSize), 2 };
        using T = juce::dsp::LinkwitzRileyFilterType;
        lp1.setType (T::lowpass);  lp1.setCutoffFrequency (120.f);
        hp1.setType (T::highpass); hp1.setCutoffFrequency (120.f);
        lp2.setType (T::lowpass);  lp2.setCutoffFrequency (2500.f);
        hp2.setType (T::highpass); hp2.setCutoffFrequency (2500.f);
        for (auto* f : { &lp1, &hp1, &lp2, &hp2 }) { f->prepare (spec); f->reset(); }
        atk = 1.f - std::exp (-1.f / (0.003f * (float) sr));
        rel = 1.f - std::exp (-1.f / (0.09f * (float) sr));
        for (auto& e : env) e = 0.f;
    }

    void process (float* L, float* R, int n, float depth)
    {
        if (depth < 0.001f)
            return;
        static const float thresh[3] { -22.f, -20.f, -24.f };
        static const float makeup[3] { 2.f, 3.f, 3.f };
        for (int i = 0; i < n; ++i)
        {
            float bands[3][2];
            const float x[2] { L[i], R[i] };
            for (int c = 0; c < 2; ++c)
            {
                const float low = lp1.processSample (c, x[c]);
                const float rest = hp1.processSample (c, x[c]);
                bands[0][c] = low;
                bands[1][c] = lp2.processSample (c, rest);
                bands[2][c] = hp2.processSample (c, rest);
            }
            float wet[2] {}, dry[2] {};
            for (int b = 0; b < 3; ++b)
            {
                const float lvl = std::max (std::abs (bands[b][0]), std::abs (bands[b][1]));
                env[b] += (lvl > env[b] ? atk : rel) * (lvl - env[b]);
                const float eDb = juce::Decibels::gainToDecibels (env[b] + 1.0e-9f, -120.f);
                float gDb;
                if (eDb > thresh[b]) gDb = (thresh[b] - eDb) * (1.f - 1.f / 8.f);
                else gDb = std::min ((thresh[b] - eDb) * (1.f - 1.f / 3.f), 18.f) * juce::jlimit (0.f, 1.f, (eDb + 70.f) / 15.f);
                const float g = juce::Decibels::decibelsToGain (gDb + makeup[b]);
                for (int c = 0; c < 2; ++c) { wet[c] += bands[b][c] * g; dry[c] += bands[b][c]; }
            }
            L[i] = dry[0] + depth * (wet[0] - dry[0]);
            R[i] = dry[1] + depth * (wet[1] - dry[1]);
        }
    }

private:
    juce::dsp::LinkwitzRileyFilter<float> lp1, hp1, lp2, hp2;
    float env[3] {};
    float atk = 0.01f, rel = 0.001f;
};

struct DCBlocker
{
    float x1 = 0, y1 = 0;
    inline float process (float x) noexcept { const float y = x - x1 + 0.997f * y1; x1 = x; y1 = y; return y; }
};

inline float softClip (float x) noexcept
{
    const float a = std::abs (x);
    if (a < 0.8f) return x;
    return std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f), x);
}
} // namespace bf

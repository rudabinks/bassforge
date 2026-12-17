#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>

// Band-limited morphing wavetable bank: 8 frames x 11 mip-maps (one per octave).
struct WavetableBank
{
    static constexpr int order = 11;
    static constexpr int N = 1 << order; // 2048 samples per cycle
    static constexpr int numFrames = 8;
    static constexpr int numMips = 11;   // 1023, 512, 256 ... 1 harmonics

    WavetableBank() { build(); }

    static const WavetableBank& get()
    {
        static WavetableBank bank;
        return bank;
    }

    const float* table (int frame, int mip) const noexcept
    {
        return data.data() + (size_t) (frame * numMips + mip) * (N + 1);
    }

    static int mipFor (float freq, float sampleRate) noexcept
    {
        const float allowed = 0.45f * sampleRate / std::max (freq, 1.0f);
        if (allowed >= 1023.f) return 0;
        if (allowed <= 1.f) return numMips - 1;
        return juce::jlimit (0, numMips - 1, (int) std::ceil (std::log2 (1024.0f / allowed)));
    }

    // pos in [0, numFrames-1], phase in [0,1)
    inline float read (float pos, int mip, float phase) const noexcept
    {
        const int f0 = juce::jlimit (0, numFrames - 1, (int) pos);
        const int f1 = std::min (f0 + 1, numFrames - 1);
        const float ff = pos - (float) f0;
        const float idx = phase * (float) N;
        int i = (int) idx;
        i = juce::jlimit (0, N - 1, i);
        const float t = idx - (float) i;
        const float* a = table (f0, mip);
        const float va = a[i] + t * (a[i + 1] - a[i]);
        if (ff < 1.0e-4f || f0 == f1) return va;
        const float* b = table (f1, mip);
        const float vb = b[i] + t * (b[i + 1] - b[i]);
        return va + ff * (vb - va);
    }

private:
    std::vector<float> data;

    static float gauss (float x, float mu, float sigma) { const float d = (x - mu) / sigma; return std::exp (-0.5f * d * d); }

    void spectrum (int frame, std::vector<float>& amp, std::vector<float>& ph)
    {
        const int H = N / 2;
        amp.assign ((size_t) H, 0.f);
        ph.assign ((size_t) H, 0.f);
        juce::Random rnd (1337 + frame * 7919);
        constexpr float pi = juce::MathConstants<float>::pi;
        for (int h = 1; h < H; ++h)
        {
            const float fh = (float) h;
            float a = 0.f, p = -pi * 0.5f; // sine phase by default
            switch (frame)
            {
                case 0: a = (h == 1) ? 1.f : 0.f; break;                                        // Sine
                case 1: a = (h % 2) ? 1.f / (fh * fh) * ((((h - 1) / 2) % 2) ? -1.f : 1.f) : 0.f; break; // Triangle
                case 2: a = 1.f / fh; break;                                                   // Saw
                case 3: a = (h % 2) ? 1.f / fh : 0.f; break;                                     // Square
                case 4: a = std::sin (pi * fh * 0.25f) / fh; p = 0.f; break;                     // Pulse 25%
                case 5: a = (0.25f + 3.0f * gauss (fh, 6.f, 2.f) + 2.0f * gauss (fh, 14.f, 3.f)  // "Yoi" vocal formants
                             + 1.2f * gauss (fh, 30.f, 6.f)) / fh; break;
                case 6: a = std::pow (fh, -0.75f) * (0.3f + rnd.nextFloat()); p = rnd.nextFloat() * 2.f * pi; break; // Metal
                case 7: a = (1.f + 0.9f * std::sin (fh * 0.9f)) / fh                              // Growl comb-spectrum
                            * (1.f + 1.5f * gauss (fh, 3.f, 1.f)); p = (h % 3 == 0) ? pi * 0.5f : -pi * 0.5f; break;
                default: break;
            }
            amp[(size_t) h] = a;
            ph[(size_t) h] = p;
        }
    }

    void build()
    {
        data.assign ((size_t) numFrames * numMips * (N + 1), 0.f);
        juce::dsp::FFT fft (order);
        std::vector<float> buf ((size_t) N * 2);
        std::vector<float> amp, ph;

        for (int f = 0; f < numFrames; ++f)
        {
            spectrum (f, amp, ph);
            float peak = 0.f;
            for (int m = 0; m < numMips; ++m)
            {
                const int maxH = std::min (1023, 1024 >> m);
                std::fill (buf.begin(), buf.end(), 0.f);
                for (int h = 1; h <= maxH; ++h)
                {
                    buf[(size_t) (2 * h)]     = amp[(size_t) h] * std::cos (ph[(size_t) h]);
                    buf[(size_t) (2 * h + 1)] = amp[(size_t) h] * std::sin (ph[(size_t) h]);
                }
                fft.performRealOnlyInverseTransform (buf.data());

                float* t = data.data() + (size_t) (f * numMips + m) * (N + 1);
                double mean = 0.0;
                for (int i = 0; i < N; ++i) mean += buf[(size_t) i];
                mean /= N;
                for (int i = 0; i < N; ++i) t[i] = buf[(size_t) i] - (float) mean;
                t[N] = t[0];
                if (m == 0)
                    for (int i = 0; i < N; ++i) peak = std::max (peak, std::abs (t[i]));
            }
            const float g = peak > 0.f ? 1.f / peak : 1.f;
            for (int m = 0; m < numMips; ++m)
            {
                float* t = data.data() + (size_t) (f * numMips + m) * (N + 1);
                for (int i = 0; i <= N; ++i) t[i] *= g;
            }
        }
    }
};

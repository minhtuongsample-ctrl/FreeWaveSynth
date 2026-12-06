#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>

// Bộ wavetable tự sinh: 64 khung hình, mỗi khung có 11 mức mipmap (giới hạn hài)
// để tránh aliasing khi chơi nốt cao. Các khung được nội suy giữa 6 dạng sóng gốc:
// sine -> triangle -> saw -> square -> pulse 25% -> formant.
class WavetableBank
{
public:
    static constexpr int tableSize = 2048;
    static constexpr int numFrames = 64;
    static constexpr int numLevels = 11;

    WavetableBank() { build(); }

    const float* get (int level, int frame) const
    {
        return data.data() + ((size_t) level * numFrames + (size_t) frame) * (tableSize + 1);
    }

    // inc = tần số / sampleRate
    static int levelForIncrement (float inc)
    {
        const float x = (float) tableSize * inc;
        if (x <= 1.0f) return 0;
        return juce::jlimit (0, numLevels - 1, (int) std::ceil (std::log2 (x)));
    }

    // phase 0..1, wt 0..1
    float read (int level, float phase, float wt) const
    {
        const float fpos = juce::jlimit (0.0f, 1.0f, wt) * (float) (numFrames - 1);
        const int f0 = (int) fpos;
        const int f1 = juce::jmin (f0 + 1, numFrames - 1);
        const float ft = fpos - (float) f0;

        const float p = phase * (float) tableSize;
        const int i = (int) p;
        const float fr = p - (float) i;

        const float* a = get (level, f0);
        const float* b = get (level, f1);
        const float sa = a[i] + fr * (a[i + 1] - a[i]);
        const float sb = b[i] + fr * (b[i + 1] - b[i]);
        return sa + ft * (sb - sa);
    }

private:
    static float proto (int type, int h)
    {
        const float fh = (float) h;
        switch (type)
        {
            case 0: return h == 1 ? 1.0f : 0.0f;                                       // sine
            case 1: return (h & 1) ? ((((h - 1) / 2) % 2 == 0) ? 1.0f : -1.0f) / (fh * fh) : 0.0f; // triangle
            case 2: return 1.0f / fh;                                                  // saw
            case 3: return (h & 1) ? 1.0f / fh : 0.0f;                                 // square
            case 4: return std::sin (fh * juce::MathConstants<float>::pi * 0.25f) / fh; // pulse 25%
            default:
            {
                const float d = (fh - 8.0f) / 2.5f;                                    // formant
                return (1.0f / fh) * (1.0f + 2.5f * std::exp (-d * d));
            }
        }
    }

    static void spectrumForFrame (float t, std::vector<float>& amps)
    {
        const float seg = juce::jlimit (0.0f, 1.0f, t) * 5.0f;
        const int i = juce::jmin ((int) seg, 4);
        const float f = seg - (float) i;
        for (int h = 1; h <= tableSize / 2; ++h)
            amps[(size_t) h] = proto (i, h) * (1.0f - f) + proto (i + 1, h) * f;
    }

    void build()
    {
        data.assign ((size_t) numLevels * numFrames * (tableSize + 1), 0.0f);

        juce::dsp::FFT fft (11); // 2^11 = 2048
        std::vector<float> amps ((size_t) tableSize / 2 + 1, 0.0f);
        std::vector<float> buf ((size_t) tableSize * 2, 0.0f);

        for (int frame = 0; frame < numFrames; ++frame)
        {
            spectrumForFrame ((float) frame / (float) (numFrames - 1), amps);
            float gain = 1.0f;

            for (int level = 0; level < numLevels; ++level)
            {
                const int maxH = juce::jmax (1, (tableSize / 2 - 1) >> level);
                std::fill (buf.begin(), buf.end(), 0.0f);

                for (int h = 1; h <= maxH; ++h)
                {
                    // cửa sổ sigma (Lanczos) để giảm gợn Gibbs
                    const float x = juce::MathConstants<float>::pi * (float) h / (float) (maxH + 1);
                    const float sigma = (maxH > 1) ? std::sin (x) / x : 1.0f;
                    buf[(size_t) (2 * h + 1)] = -amps[(size_t) h] * sigma;
                }

                fft.performRealOnlyInverseTransform (buf.data());

                if (level == 0)
                {
                    float peak = 1.0e-6f;
                    for (int s = 0; s < tableSize; ++s) peak = juce::jmax (peak, std::abs (buf[(size_t) s]));
                    gain = 0.9f / peak;
                }

                float* dst = data.data() + ((size_t) level * numFrames + (size_t) frame) * (tableSize + 1);
                for (int s = 0; s < tableSize; ++s) dst[s] = buf[(size_t) s] * gain;
                dst[tableSize] = dst[0];
            }
        }
    }

    std::vector<float> data;
};

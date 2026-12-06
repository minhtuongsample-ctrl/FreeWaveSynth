#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "Wavetable.h"

struct SynthParams
{
    struct Osc
    {
        float wt = 0.0f, level = 0.7f, fine = 0.0f, detune = 0.2f;
        int oct = 0, semi = 0, uni = 1;
    } osc[2];

    float subLevel = 0.0f, noiseLevel = 0.0f;
    int subShape = 0;   // 0 sine, 1 square
    int subOct = -1;    // -2..0

    int fType = 0;      // 0 LP, 1 HP, 2 BP
    float cutoff = 8000.0f, res = 0.2f, drive = 0.0f, fEnvAmt = 0.0f;

    juce::ADSR::Parameters ampEnv { 0.005f, 0.2f, 0.8f, 0.25f };
    juce::ADSR::Parameters fltEnv { 0.005f, 0.3f, 0.4f, 0.25f };

    struct Lfo { float rate = 2.0f, depth = 0.0f; int shape = 0, dest = 0; } lfo[2];
    // dest: 0 none, 1 pitch, 2 cutoff, 3 WT A, 4 WT B, 5 amp

    float master = 0.5f;
    float pitchBend = 0.0f; // semitone
};

class SynthVoice
{
public:
    static constexpr int maxUnison = 7;
    static constexpr int ctrlRate = 32; // cập nhật điều khiển mỗi 32 mẫu

    void prepare (double sr)
    {
        sampleRate = sr;
        ampEnv.setSampleRate (sr);
        fltEnv.setSampleRate (sr);
        juce::dsp::ProcessSpec spec { sr, 512, 2 };
        filter.prepare (spec);
        filter.reset();
    }

    bool isActive() const { return ampEnv.isActive(); }

    void noteOn (int n, float vel, const SynthParams& p, uint64_t newAge)
    {
        note = n;
        velocity = vel;
        age = newAge;
        held = true;
        pendingRelease = false;

        for (int o = 0; o < 2; ++o)
            for (int u = 0; u < maxUnison; ++u)
                phase[o][u] = rng.nextFloat();
        subPhase = 0.0f;
        lfoPhase[0] = lfoPhase[1] = 0.0f;
        lastFlt = 0.0f;
        filter.reset();

        ampEnv.setParameters (p.ampEnv);
        fltEnv.setParameters (p.fltEnv);
        ampEnv.noteOn();
        fltEnv.noteOn();
        ctrlCounter = 0;
    }

    void noteOff()
    {
        held = false;
        ampEnv.noteOff();
        fltEnv.noteOff();
    }

    int note = -1;
    bool held = false;
    bool pendingRelease = false; // chờ nhả pedal sustain
    uint64_t age = 0;

    void render (float* L, float* R, int n, const SynthParams& p, const WavetableBank& bank)
    {
        int i = 0;
        while (i < n)
        {
            if (ctrlCounter <= 0)
            {
                updateControl (p, bank);
                ctrlCounter = ctrlRate;
            }

            const int todo = juce::jmin (n - i, ctrlCounter);
            for (int s = 0; s < todo; ++s)
            {
                const float envA = ampEnv.getNextSample();
                lastFlt = fltEnv.getNextSample();
                if (! ampEnv.isActive()) { return; }

                float l = 0.0f, r = 0.0f;
                for (int o = 0; o < 2; ++o)
                {
                    for (int u = 0; u < nUni[o]; ++u)
                    {
                        const float smp = bank.read (lvl[o][u], phase[o][u], wtNow[o]);
                        l += smp * gainL[o][u];
                        r += smp * gainR[o][u];
                        phase[o][u] += inc[o][u];
                        if (phase[o][u] >= 1.0f) phase[o][u] -= 1.0f;
                    }
                }

                if (p.subLevel > 0.0f)
                {
                    float sub = (p.subShape == 0)
                        ? std::sin (juce::MathConstants<float>::twoPi * subPhase)
                        : (subPhase < 0.5f ? 0.7f : -0.7f);
                    sub *= p.subLevel * 0.7f;
                    l += sub; r += sub;
                    subPhase += subInc;
                    if (subPhase >= 1.0f) subPhase -= 1.0f;
                }

                if (p.noiseLevel > 0.0f)
                {
                    const float nz = (rng.nextFloat() * 2.0f - 1.0f) * p.noiseLevel * 0.5f;
                    l += nz; r += nz;
                }

                if (p.drive > 0.0f)
                {
                    const float g = 1.0f + p.drive * 5.0f;
                    l = std::tanh (l * g) / std::tanh (g);
                    r = std::tanh (r * g) / std::tanh (g);
                }

                l = filter.processSample (0, l);
                r = filter.processSample (1, r);

                const float g = envA * velocity * ampMod * p.master;
                L[i + s] += l * g;
                R[i + s] += r * g;
            }
            i += todo;
            ctrlCounter -= todo;
        }
    }

private:
    static float lfoShape (int shape, float ph)
    {
        switch (shape)
        {
            case 0: return std::sin (juce::MathConstants<float>::twoPi * ph);
            case 1: return 4.0f * std::abs (ph - 0.5f) - 1.0f;      // triangle
            case 2: return 2.0f * ph - 1.0f;                        // saw
            default: return ph < 0.5f ? 1.0f : -1.0f;               // square
        }
    }

    void updateControl (const SynthParams& p, const WavetableBank& bank)
    {
        const float dt = (float) ctrlRate / (float) sampleRate;
        float pitchMod = 0.0f, cutMod = 0.0f, wtMod[2] = { 0.0f, 0.0f };
        ampMod = 1.0f;

        for (int k = 0; k < 2; ++k)
        {
            lfoPhase[k] += p.lfo[k].rate * dt;
            lfoPhase[k] -= std::floor (lfoPhase[k]);
            const float v = lfoShape (p.lfo[k].shape, lfoPhase[k]) * p.lfo[k].depth;
            switch (p.lfo[k].dest)
            {
                case 1: pitchMod += v * 12.0f; break;
                case 2: cutMod   += v * 4.0f;  break;
                case 3: wtMod[0] += v * 0.5f;  break;
                case 4: wtMod[1] += v * 0.5f;  break;
                case 5: ampMod   *= 1.0f - 0.5f * (p.lfo[k].depth - v); break;
                default: break;
            }
        }

        ampEnv.setParameters (p.ampEnv);
        fltEnv.setParameters (p.fltEnv);

        // filter
        const float maxHz = juce::jmin (20000.0f, (float) sampleRate * 0.45f);
        float cut = p.cutoff * std::pow (2.0f, p.fEnvAmt * 5.0f * lastFlt + cutMod);
        cut = juce::jlimit (20.0f, maxHz, cut);
        filter.setType (p.fType == 0 ? juce::dsp::StateVariableTPTFilterType::lowpass
                       : p.fType == 1 ? juce::dsp::StateVariableTPTFilterType::highpass
                                      : juce::dsp::StateVariableTPTFilterType::bandpass);
        filter.setCutoffFrequency (cut);
        filter.setResonance (0.707f + p.res * p.res * 11.0f);

        // oscillators
        for (int o = 0; o < 2; ++o)
        {
            const auto& op = p.osc[o];
            wtNow[o] = juce::jlimit (0.0f, 1.0f, op.wt + wtMod[o]);
            nUni[o] = (op.level > 0.0f) ? juce::jlimit (1, maxUnison, op.uni) : 0;

            const float base = (float) note + (float) (op.oct * 12 + op.semi) + op.fine / 100.0f
                             + p.pitchBend + pitchMod;
            const float norm = op.level / std::sqrt ((float) juce::jmax (1, nUni[o]));

            for (int u = 0; u < nUni[o]; ++u)
            {
                const float pos = (nUni[o] == 1) ? 0.0f : ((float) u / (float) (nUni[o] - 1)) * 2.0f - 1.0f;
                const float semis = base + pos * op.detune * 0.6f;
                const float hz = 440.0f * std::pow (2.0f, (semis - 69.0f) / 12.0f);
                inc[o][u] = juce::jlimit (0.0f, 0.49f, hz / (float) sampleRate);
                lvl[o][u] = WavetableBank::levelForIncrement (inc[o][u]);

                const float pan = pos * 0.8f;                    // -0.8..0.8
                const float ang = (pan * 0.5f + 0.5f) * juce::MathConstants<float>::halfPi;
                gainL[o][u] = norm * std::cos (ang) * 1.414f;
                gainR[o][u] = norm * std::sin (ang) * 1.414f;
            }
        }

        const float subSemis = (float) note + (float) (p.subOct * 12) + p.pitchBend + pitchMod;
        subInc = juce::jlimit (0.0f, 0.49f, 440.0f * std::pow (2.0f, (subSemis - 69.0f) / 12.0f) / (float) sampleRate);
        juce::ignoreUnused (bank);
    }

    double sampleRate = 44100.0;
    juce::ADSR ampEnv, fltEnv;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::Random rng;

    float velocity = 1.0f, lastFlt = 0.0f, ampMod = 1.0f;
    float lfoPhase[2] = { 0.0f, 0.0f };
    float phase[2][maxUnison] {}, inc[2][maxUnison] {}, gainL[2][maxUnison] {}, gainR[2][maxUnison] {};
    int lvl[2][maxUnison] {};
    int nUni[2] = { 1, 0 };
    float wtNow[2] = { 0.0f, 0.0f };
    float subPhase = 0.0f, subInc = 0.0f;
    int ctrlCounter = 0;
};

#include "FX.h"
#include <cmath>

namespace sc::fx
{
    namespace { constexpr float kPi = juce::MathConstants<float>::pi; }

    void fadeEdges (juce::AudioBuffer<float>& b, int fade)
    {
        const int n = b.getNumSamples();
        fade = juce::jmin (fade, n / 2);
        for (int c = 0; c < b.getNumChannels(); ++c)
        {
            float* d = b.getWritePointer (c);
            for (int i = 0; i < fade; ++i)
            {
                const float g = (float) i / (float) fade;
                d[i] *= g; d[n - 1 - i] *= g;
            }
        }
    }

    void applyGain (juce::AudioBuffer<float>& b, float gain) { b.applyGain (gain); }

    float peak (const juce::AudioBuffer<float>& b)
    {
        float p = 0.f;
        for (int c = 0; c < b.getNumChannels(); ++c) p = juce::jmax (p, b.getMagnitude (c, 0, b.getNumSamples()));
        return p;
    }

    void phone (juce::AudioBuffer<float>& b, double sr)
    {
        const float gHp = std::tan (kPi * 400.f / (float) sr), gLp = std::tan (kPi * 3200.f / (float) sr);
        for (int c = 0; c < b.getNumChannels(); ++c)
        {
            Svf hp1, hp2, lp1, lp2;
            float* d = b.getWritePointer (c);
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                float lp, bp, hp, x = d[i];
                hp1.tick (x, gHp, 1.2f, lp, bp, hp); x = hp;
                hp2.tick (x, gHp, 1.2f, lp, bp, hp); x = hp;
                lp1.tick (x, gLp, 1.2f, lp, bp, hp); x = lp;
                lp2.tick (x, gLp, 1.2f, lp, bp, hp); x = lp;
                d[i] = std::tanh (x * 2.0f) * 0.7f;
            }
        }
    }

    void chorus (juce::AudioBuffer<float>& b, double sr, float amount)
    {
        const int n = b.getNumSamples();
        const int len = (int) (sr * 0.05) + 4;
        for (int c = 0; c < b.getNumChannels(); ++c)
        {
            std::vector<float> line ((size_t) len, 0.f);
            int w = 0;
            float* d = b.getWritePointer (c);
            for (int i = 0; i < n; ++i)
            {
                const float t = (float) i / (float) sr;
                const float ph = 2.f * kPi * (0.8f * t + (c == 0 ? 0.f : 0.5f));
                const float delay = (float) sr * (0.012f + 0.004f * std::sin (ph));
                line[(size_t) w] = d[i];
                float rp = (float) w - delay; if (rp < 0.f) rp += (float) len;
                const int i0 = (int) rp, i1 = (i0 + 1) % len; const float fr = rp - (float) i0;
                const float wet = line[(size_t) i0] * (1.f - fr) + line[(size_t) i1] * fr;
                d[i] = d[i] * (1.f - 0.4f * amount) + wet * (0.7f * amount);
                w = (w + 1) % len;
            }
        }
    }

    void tremolo (juce::AudioBuffer<float>& b, double sr, float amount, double bpm)
    {
        const double hz = juce::jmax (20.0, bpm) / 60.0 * 2.0;   // 1/8-Noten
        for (int c = 0; c < b.getNumChannels(); ++c)
        {
            float* d = b.getWritePointer (c);
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                const float lfo = 0.5f - 0.5f * std::cos (2.0 * kPi * (float) (hz * (double) i / sr));
                d[i] *= 1.f - amount * lfo;
            }
        }
    }

    void reverb (juce::AudioBuffer<float>& b, double sr, float amount)
    {
        juce::Reverb rv;
        rv.setSampleRate (sr);
        juce::Reverb::Parameters p;
        p.roomSize = 0.55f; p.damping = 0.45f; p.wetLevel = 0.33f * amount; p.dryLevel = 1.f - 0.3f * amount; p.width = 1.f;
        rv.setParameters (p);
        if (b.getNumChannels() >= 2) rv.processStereo (b.getWritePointer (0), b.getWritePointer (1), b.getNumSamples());
        else rv.processMono (b.getWritePointer (0), b.getNumSamples());
    }

    void pulse (juce::AudioBuffer<float>& b, double sr, double periodSec)
    {
        if (periodSec <= 0.0) return;
        const float smooth = 1.f - std::exp (-1.f / (0.003f * (float) sr));
        float g = 1.f;
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double ph = std::fmod ((double) i / sr, periodSec) / periodSec;
            const float target = ph < 0.5 ? 1.f : 0.f;
            g += (target - g) * smooth;
            for (int c = 0; c < b.getNumChannels(); ++c) b.getWritePointer (c)[i] *= g;
        }
    }
}

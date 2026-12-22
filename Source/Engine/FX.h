#pragma once
#include "../Common.h"

namespace sc::fx
{
    // Kurze Ein-/Ausblendung gegen Klicks
    void fadeEdges (juce::AudioBuffer<float>& b, int fadeSamples);
    void applyGain (juce::AudioBuffer<float>& b, float gain);
    float peak (const juce::AudioBuffer<float>& b);

    // Zusatzeffekte
    void phone (juce::AudioBuffer<float>& b, double sr);
    void chorus (juce::AudioBuffer<float>& b, double sr, float amount);
    void tremolo (juce::AudioBuffer<float>& b, double sr, float amount, double bpm);
    void reverb (juce::AudioBuffer<float>& b, double sr, float amount);
    // rhythmisches Gate: periodSec = Dauer eines Zyklus (An + Aus)
    void pulse (juce::AudioBuffer<float>& b, double sr, double periodSec);

    // Einfaches TPT-State-Variable-Filter
    struct Svf
    {
        float ic1 = 0.f, ic2 = 0.f;
        void reset() { ic1 = ic2 = 0.f; }
        void tick (float v0, float g, float k, float& lp, float& bp, float& hp)
        {
            const float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
            const float v3 = v0 - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.f * v1 - ic1; ic2 = 2.f * v2 - ic2;
            lp = v2; bp = v1; hp = v0 - k * v1 - v2;
        }
    };
}

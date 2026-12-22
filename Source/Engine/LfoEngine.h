#pragma once
#include "../Common.h"
#include <array>

namespace sc
{
    constexpr int kCustomShapePoints = 64;
    using CustomShape = std::array<float, kCustomShapePoints>;   // Werte -1..1

    enum class LfoTarget { Filter = 0, Volume = 1, Pan = 2, Pitch = 3 };
    enum class LfoShape  { Sine = 0, Triangle = 1, Saw = 2, Square = 3, Custom = 4 };

    struct LfoParams
    {
        LfoTarget target = LfoTarget::Filter;
        LfoShape shape = LfoShape::Sine;
        double rateHz = 4.0;       // schon aus Sync/BPM berechnet
        float depth = 0.7f;
        float phase = 0.f;         // 0..1
        float rise = 0.f;          // Rate-Anstieg zum Ende (0 = aus, 1 = 4x)
        CustomShape custom {};
    };

    float lfoValue (LfoShape s, float phase01, const CustomShape& custom);

    // src wird bei Bedarf wiederholt, bis outLen erreicht ist.
    juce::AudioBuffer<float> renderLfo (const juce::AudioBuffer<float>& src, double sr, const LfoParams& p, int outLen);
}

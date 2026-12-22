#pragma once
#include "../Common.h"

namespace sc
{
    struct StutterParams
    {
        double sliceSeconds = 0.125;  // Dauer eines Repeats (aus Rate und BPM)
        int repeats = 8;
        bool fit = true;              // Anzahl der Repeats passt sich an outLen an
        float fadeIn = 0.5f;          // 0 = alle gleich laut, 1 = beginnt bei Stille
        float pan = 0.4f;
        bool reverseSwell = false;    // jeder 2. Repeat rückwärts
    };

    // 'before' = Audio direkt VOR der Pause; es wird der letzte Abschnitt (eine Rate-Länge) wiederholt.
    juce::AudioBuffer<float> renderStutter (const juce::AudioBuffer<float>& before, double sr, const StutterParams& p, int outLen);
}

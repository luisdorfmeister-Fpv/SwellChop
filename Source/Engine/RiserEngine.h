#pragma once
#include "../Common.h"

namespace sc
{
    struct RiserParams
    {
        float size = 0.8f;    // Raumgröße / Länge des Halls
        float tone = 0.6f;    // 0 = dunkel, 1 = hell
        float width = 1.0f;
        float mix = 1.0f;     // 1 = nur Hall-Anstieg, <1 = zusätzlich das rückwärts-rückwärts-Wort
    };

    // Reverse-Reverb: Quelle (= nächstes Wort) wird rückwärts verhallt und wieder umgedreht.
    // Das Ergebnis (outLen Samples) endet exakt am Beginn des Quellwortes.
    juce::AudioBuffer<float> renderRiser (const juce::AudioBuffer<float>& word, double sr, const RiserParams& p, int outLen);
}

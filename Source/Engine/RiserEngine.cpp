#include "RiserEngine.h"
#include "FX.h"

namespace sc
{
    juce::AudioBuffer<float> renderRiser (const juce::AudioBuffer<float>& word, double sr, const RiserParams& p, int outLen)
    {
        juce::AudioBuffer<float> out (2, juce::jmax (1, outLen));
        out.clear();
        const int n = word.getNumSamples();
        if (n < 8 || outLen < 8) return out;

        const int total = juce::jmax (outLen, n) + (int) (0.05 * sr);
        juce::AudioBuffer<float> dry (2, total), wet (2, total);
        dry.clear(); wet.clear();
        for (int c = 0; c < 2; ++c)
        {
            const float* s = word.getReadPointer (juce::jmin (c, word.getNumChannels() - 1));
            float* d = dry.getWritePointer (c);
            for (int i = 0; i < n; ++i) d[i] = s[n - 1 - i];          // Wort rückwärts
        }
        wet.makeCopyOf (dry);

        juce::Reverb rv;
        rv.setSampleRate (sr);
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.55f + 0.45f * p.size;
        rp.damping = 1.f - 0.9f * p.tone;
        rp.wetLevel = 0.5f; rp.dryLevel = 0.f; rp.width = p.width; rp.freezeMode = 0.f;
        rv.setParameters (rp);
        rv.processStereo (wet.getWritePointer (0), wet.getWritePointer (1), total);

        // Wet/Dry in der umgedrehten Zeitachse mischen
        const float dryGain = 1.f - p.mix;
        for (int c = 0; c < 2; ++c)
        {
            float* w = wet.getWritePointer (c);
            const float* d = dry.getReadPointer (c);
            for (int i = 0; i < total; ++i) w[i] = w[i] * p.mix + d[i] * dryGain;
        }

        // Rückwärts: die ersten outLen Samples der Wet-Zeitachse, umgedreht -> Ende = Wortanfang
        for (int c = 0; c < 2; ++c)
        {
            const float* w = wet.getReadPointer (c);
            float* o = out.getWritePointer (c);
            for (int i = 0; i < outLen; ++i) o[outLen - 1 - i] = w[i];
        }

        const float pk = fx::peak (out);
        if (pk > 1e-6f) out.applyGain (0.7f / pk);
        fx::fadeEdges (out, juce::jmin (outLen / 4, (int) (0.02 * sr)));
        return out;
    }
}

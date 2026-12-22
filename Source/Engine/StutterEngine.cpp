#include "StutterEngine.h"
#include "FX.h"

namespace sc
{
    juce::AudioBuffer<float> renderStutter (const juce::AudioBuffer<float>& before, double sr, const StutterParams& p, int outLen)
    {
        const int n = before.getNumSamples();
        const int slice = juce::jlimit (16, juce::jmax (16, n), (int) std::round (p.sliceSeconds * sr));
        if (n < 16 || outLen < 16)
        {
            juce::AudioBuffer<float> e (2, juce::jmax (1, outLen)); e.clear(); return e;
        }
        const int sliceLen = juce::jmin (slice, n);
        const int count = p.fit ? juce::jmax (1, outLen / sliceLen) : juce::jlimit (1, 64, p.repeats);
        const int totalLen = p.fit ? outLen : count * sliceLen;

        juce::AudioBuffer<float> out (2, totalLen);
        out.clear();
        const int edge = juce::jmin (sliceLen / 2, juce::jmax (8, (int) (0.002 * sr)));
        const float fadeLevel = 1.f - juce::jlimit (0.f, 1.f, p.fadeIn);

        for (int k = 0; k < count; ++k)
        {
            const float prog = count > 1 ? (float) k / (float) (count - 1) : 1.f;
            const float gain = fadeLevel + (1.f - fadeLevel) * prog * prog;
            const float pos = (k % 2 == 0 ? -1.f : 1.f) * p.pan;                 // -1..1
            const float ang = (pos + 1.f) * juce::MathConstants<float>::pi * 0.25f;
            const float gl = std::cos (ang) * 1.41421356f, gr = std::sin (ang) * 1.41421356f;
            const bool rev = p.reverseSwell && (k % 2 == 1);
            const int dst = k * sliceLen;
            for (int c = 0; c < 2; ++c)
            {
                const float* s = before.getReadPointer (juce::jmin (c, before.getNumChannels() - 1)) + (n - sliceLen);
                float* o = out.getWritePointer (c);
                const float side = c == 0 ? gl : gr;
                for (int i = 0; i < sliceLen && dst + i < totalLen; ++i)
                {
                    float e = 1.f;
                    if (i < edge) e = (float) i / (float) edge;
                    else if (i >= sliceLen - edge) e = (float) (sliceLen - 1 - i) / (float) edge;
                    o[dst + i] += s[rev ? sliceLen - 1 - i : i] * gain * side * e;
                }
            }
        }
        return out;
    }
}

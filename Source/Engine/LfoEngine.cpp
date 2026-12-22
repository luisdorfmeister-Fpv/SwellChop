#include "LfoEngine.h"
#include "FX.h"

namespace sc
{
    namespace { constexpr float kPi = juce::MathConstants<float>::pi; }

    float lfoValue (LfoShape s, float ph, const CustomShape& custom)
    {
        ph -= std::floor (ph);
        switch (s)
        {
            case LfoShape::Sine:     return std::sin (2.f * kPi * ph);
            case LfoShape::Triangle: return ph < 0.5f ? 4.f * ph - 1.f : 3.f - 4.f * ph;
            case LfoShape::Saw:      return 2.f * ph - 1.f;
            case LfoShape::Square:   return ph < 0.5f ? 1.f : -1.f;
            case LfoShape::Custom:
            {
                const float x = ph * (float) kCustomShapePoints;
                const int i0 = (int) x % kCustomShapePoints, i1 = (i0 + 1) % kCustomShapePoints;
                const float f = x - std::floor (x);
                return custom[(size_t) i0] * (1.f - f) + custom[(size_t) i1] * f;
            }
        }
        return 0.f;
    }

    juce::AudioBuffer<float> renderLfo (const juce::AudioBuffer<float>& src, double sr, const LfoParams& p, int outLen)
    {
        juce::AudioBuffer<float> out (2, juce::jmax (1, outLen));
        out.clear();
        const int n = src.getNumSamples();
        if (n < 8 || outLen < 8) return out;

        const int delayLen = (int) (sr * 0.04) + 4;
        std::vector<float> line[2] { std::vector<float> ((size_t) delayLen, 0.f), std::vector<float> ((size_t) delayLen, 0.f) };
        int wr = 0;
        fx::Svf svf[2];
        double phase = (double) p.phase;

        for (int i = 0; i < outLen; ++i)
        {
            const double t01 = (double) i / (double) outLen;
            const double rate = p.rateHz * (1.0 + 3.0 * (double) p.rise * t01 * t01);
            phase += rate / sr;
            const float lfo = lfoValue (p.shape, (float) phase, p.custom);
            float l = src.getReadPointer (0)[i % n];
            float r = src.getReadPointer (juce::jmin (1, src.getNumChannels() - 1))[i % n];

            switch (p.target)
            {
                case LfoTarget::Filter:
                {
                    const float fc = juce::jlimit (40.f, 0.45f * (float) sr, 900.f * std::pow (2.f, p.depth * lfo * 3.6f));
                    const float g = std::tan (kPi * fc / (float) sr);
                    float lp, bp, hp;
                    svf[0].tick (l, g, 0.5f, lp, bp, hp); l = lp;
                    svf[1].tick (r, g, 0.5f, lp, bp, hp); r = lp;
                    break;
                }
                case LfoTarget::Volume:
                {
                    const float gain = 1.f - p.depth * (0.5f - 0.5f * lfo);
                    l *= gain; r *= gain;
                    break;
                }
                case LfoTarget::Pan:
                {
                    const float pos = juce::jlimit (-1.f, 1.f, p.depth * lfo);
                    const float ang = (pos + 1.f) * kPi * 0.25f;
                    const float gl = std::cos (ang) * 1.41421356f, gr = std::sin (ang) * 1.41421356f;
                    const float m = 0.5f * (l + r);
                    l = m * gl; r = m * gr;
                    break;
                }
                case LfoTarget::Pitch:
                {
                    line[0][(size_t) wr] = l; line[1][(size_t) wr] = r;
                    const float delay = (float) sr * (0.012f + 0.010f * p.depth * lfo);
                    float rp = (float) wr - delay; if (rp < 0.f) rp += (float) delayLen;
                    const int i0 = (int) rp, i1 = (i0 + 1) % delayLen; const float fr = rp - (float) i0;
                    l = line[0][(size_t) i0] * (1.f - fr) + line[0][(size_t) i1] * fr;
                    r = line[1][(size_t) i0] * (1.f - fr) + line[1][(size_t) i1] * fr;
                    wr = (wr + 1) % delayLen;
                    break;
                }
            }
            out.getWritePointer (0)[i] = l;
            out.getWritePointer (1)[i] = r;
        }
        return out;
    }
}

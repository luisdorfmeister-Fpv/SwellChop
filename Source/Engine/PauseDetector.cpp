#include "PauseDetector.h"
#include <algorithm>
#include <cmath>

namespace sc
{
    std::vector<Pause> detectPauses (const Clip& clip, const DetectorSettings& s, float* usedThresholdDb)
    {
        std::vector<Pause> result;
        const int n = clip.length();
        if (n < 16 || clip.sr <= 0) return result;

        const int hop = juce::jmax (1, (int) (0.005 * clip.sr));
        const int win = juce::jmax (hop, (int) (0.020 * clip.sr));
        const int frames = (n + hop - 1) / hop;
        std::vector<float> db ((size_t) frames, -120.f);

        const float* l = clip.audio.getReadPointer (0);
        const float* r = clip.audio.getNumChannels() > 1 ? clip.audio.getReadPointer (1) : l;
        for (int f = 0; f < frames; ++f)
        {
            const int a = f * hop, b = juce::jmin (n, a + win);
            double sum = 0.0;
            for (int i = a; i < b; ++i) { const double m = 0.5 * ((double) l[i] + (double) r[i]); sum += m * m; }
            const double rms = std::sqrt (sum / (double) juce::jmax (1, b - a));
            db[(size_t) f] = (float) (20.0 * std::log10 (rms + 1e-9));
        }

        float thr = s.thresholdDb;
        if (s.autoMode)
        {
            std::vector<float> sorted (db);
            std::sort (sorted.begin(), sorted.end());
            const float lo = sorted[(size_t) (sorted.size() * 0.10)];
            const float hi = sorted[(size_t) (sorted.size() * 0.95)];
            thr = juce::jlimit (-80.f, -20.f, juce::jmax (lo + 6.f, lo + 0.30f * (hi - lo)));
        }
        if (usedThresholdDb != nullptr) *usedThresholdDb = thr;

        // Stille-Abschnitte sammeln
        const double frameSec = (double) hop / clip.sr;
        const double minFrames = (double) s.minLenSec / frameSec;
        int runStart = -1;
        for (int f = 0; f <= frames; ++f)
        {
            const bool silent = f < frames && db[(size_t) f] < thr;
            if (silent && runStart < 0) runStart = f;
            if (! silent && runStart >= 0)
            {
                // Stille am Anfang/Ende ist keine Pause zwischen zwei Wörtern -> ignorieren
                if (runStart > 0 && f < frames && (double) (f - runStart) >= minFrames)
                {
                    Pause p;
                    p.start = (double) runStart * frameSec;
                    p.end = juce::jmin (clip.seconds(), (double) f * frameSec);
                    result.push_back (p);
                }
                runStart = -1;
            }
        }
        return result;
    }
}

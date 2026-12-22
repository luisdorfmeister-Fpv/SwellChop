#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <memory>
#include <vector>

namespace sc
{
    constexpr double kMaxClipSeconds = 20.0;   // maximale Länge von Clip / Capture
    constexpr double kViewSeconds    = 10.0;   // Wellenform zeigt immer genau 10 Sekunden

    // Audio-Clip (immer stereo), unveränderlich sobald veröffentlicht
    struct Clip
    {
        juce::AudioBuffer<float> audio;
        double sr = 44100.0;
        int length() const noexcept { return audio.getNumSamples(); }
        double seconds() const noexcept { return sr > 0 ? (double) length() / sr : 0.0; }
    };
    using ClipPtr = std::shared_ptr<const Clip>;

    struct Pause
    {
        double start = 0.0, end = 0.0;
        double len() const noexcept { return end - start; }
    };

    enum class Effect { Riser = 0, Stutter = 1, Lfo = 2 };

    // Parameter-IDs
    namespace ID
    {
        constexpr auto thr = "thr", autoThr = "autoThr", minLen = "minLen", pause = "pause", effect = "effect",
                       srcLen = "srcLen", fit = "fit", effLen = "effLen", loop = "loop", chain = "chain", out = "out",
                       rsSize = "rsSize", rsTone = "rsTone", rsWidth = "rsWidth", rsMix = "rsMix",
                       stRepeats = "stRepeats", stRate = "stRate", stFade = "stFade", stPan = "stPan", stRev = "stRev",
                       lfoTarget = "lfoTarget", lfoShape = "lfoShape", lfoSync = "lfoSync", lfoHz = "lfoHz",
                       lfoDepth = "lfoDepth", lfoPhase = "lfoPhase", lfoRise = "lfoRise", lfoSide = "lfoSide",
                       pulse = "pulse", pulseHz = "pulseHz",
                       fxPhone = "fxPhone", fxChorus = "fxChorus", fxTrem = "fxTrem", fxRev = "fxRev",
                       chorusAmt = "chorusAmt", tremAmt = "tremAmt", revAmt = "revAmt", preset = "preset";
    }

    inline const juce::StringArray& stutterRateNames()
    { static const juce::StringArray n { "1/4", "1/4T", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T" }; return n; }
    inline double stutterRateFraction (int i)   // Bruchteil einer ganzen Note
    {
        static const double f[] = { 0.25, 0.25 * 2.0 / 3.0, 0.125, 0.125 * 2.0 / 3.0, 0.0625, 0.0625 * 2.0 / 3.0, 0.03125, 0.03125 * 2.0 / 3.0 };
        return f[juce::jlimit (0, 7, i)];
    }
    inline const juce::StringArray& lfoSyncNames()
    { static const juce::StringArray n { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/4T", "1/8T", "1/16T", "FREE" }; return n; }
    inline double lfoSyncFraction (int i)       // negativ = frei
    {
        static const double f[] = { 1.0, 0.5, 0.25, 0.125, 0.0625, 0.03125, 0.25 * 2.0 / 3.0, 0.125 * 2.0 / 3.0, 0.0625 * 2.0 / 3.0 };
        return i >= 0 && i < 9 ? f[i] : -1.0;
    }
    inline const juce::StringArray& pulseNames()
    { static const juce::StringArray n { "OFF", "FREE", "1/4", "1/8", "1/16", "1/32" }; return n; }
    inline double pulseFraction (int i)
    { static const double f[] = { 0.0, -1.0, 0.25, 0.125, 0.0625, 0.03125 }; return f[juce::jlimit (0, 5, i)]; }

    inline double secondsPerWholeNote (double bpm) { return 4.0 * 60.0 / juce::jmax (20.0, bpm); }
    inline double secondsToBars (double sec, double bpm, int beatsPerBar = 4)
    { return sec * juce::jmax (20.0, bpm) / 60.0 / (double) beatsPerBar; }
}

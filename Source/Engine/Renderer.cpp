#include "Renderer.h"
#include "FX.h"

namespace sc
{
    juce::String effectName (Effect e)
    {
        switch (e) { case Effect::Riser: return "RISER"; case Effect::Stutter: return "STUTTER"; default: return "LFO"; }
    }

    static juce::AudioBuffer<float> extract (const Clip& c, double a, double b)
    {
        const int s0 = juce::jlimit (0, c.length(), (int) std::floor (a * c.sr));
        const int s1 = juce::jlimit (s0, c.length(), (int) std::floor (b * c.sr));
        juce::AudioBuffer<float> out (2, juce::jmax (0, s1 - s0));
        for (int ch = 0; ch < 2; ++ch)
            if (s1 > s0) out.copyFrom (ch, 0, c.audio, juce::jmin (ch, c.audio.getNumChannels() - 1), s0, s1 - s0);
        return out;
    }

    RenderOutput renderForPause (const Clip& clip, const Pause& pause, int pauseIndex1, const RenderSettings& s)
    {
        RenderOutput ro;
        ro.pauseStart = pause.start; ro.pauseEnd = pause.end; ro.pauseIndex = pauseIndex1;
        ro.effectName = effectName (s.effect);

        const double sr = clip.sr;
        const int outLen = juce::jmax (0, (int) std::round ((s.fit ? pause.len() : (double) s.effLen) * sr));
        if (outLen < 16) return ro;

        const bool after = (s.effect == Effect::Riser) || (s.effect == Effect::Lfo && s.lfoSourceAfter);
        double a, b;
        if (after) { a = pause.end; b = pause.end + (double) s.srcLen; }
        else       { a = pause.start - (double) s.srcLen; b = pause.start; }
        a = juce::jmax (0.0, a); b = juce::jmin (clip.seconds(), b);
        ro.sourceStart = a; ro.sourceEnd = b;

        auto src = extract (clip, a, b);
        if (src.getNumSamples() < 16) return ro;

        auto srcClip = std::make_shared<Clip>();
        srcClip->sr = sr; srcClip->audio.makeCopyOf (src);
        ro.source = srcClip;

        juce::AudioBuffer<float> out;
        switch (s.effect)
        {
            case Effect::Riser:
                out = renderRiser (src, sr, s.riser, outLen);
                break;
            case Effect::Stutter:
            {
                StutterParams sp = s.stutter;
                sp.fit = s.fit;
                out = renderStutter (src, sr, sp, outLen);
                if (s.chain)       // Stutter -> Riser: das Stutter-Ergebnis wird verhallt und anschwellend umgedreht
                {
                    auto chained = renderRiser (out, sr, s.riser, out.getNumSamples());
                    out = std::move (chained);
                }
                break;
            }
            case Effect::Lfo:
                out = renderLfo (src, sr, s.lfo, outLen);
                break;
        }

        // Zusatzeffekte
        if (s.phone) fx::phone (out, sr);
        if (s.chorus) fx::chorus (out, sr, s.chorusAmt);
        if (s.trem) fx::tremolo (out, sr, s.tremAmt, s.bpm);
        if (s.pulse > 0)
        {
            const double f = pulseFraction (s.pulse);
            const double period = f < 0.0 ? 1.0 / juce::jmax (0.1, (double) s.pulseHz) : f * secondsPerWholeNote (s.bpm);
            fx::pulse (out, sr, period);
        }
        if (s.rev) fx::reverb (out, sr, s.revAmt);

        out.applyGain (juce::Decibels::decibelsToGain (s.outGainDb));
        fx::fadeEdges (out, juce::jmax (8, (int) (0.002 * sr)));

        auto res = std::make_shared<Clip>();
        res->sr = sr; res->audio = std::move (out);
        ro.result = res;
        return ro;
    }

    juce::String makeFileName (const RenderOutput& r)
    {
        return "SwellChop_" + r.effectName + "_P" + juce::String (r.pauseIndex).paddedLeft ('0', 2)
             + "_at_" + juce::String (r.pauseStart, 3) + "s.wav";
    }

    bool writeWav24 (const juce::File& f, const Clip& c)
    {
        f.getParentDirectory().createDirectory();
        f.deleteFile();
        auto stream = std::make_unique<juce::FileOutputStream> (f);
        if (stream->failedToOpen()) return false;
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (stream.get(), c.sr, 2, 24, {}, 0));
        if (w == nullptr) return false;
        stream.release();   // Writer besitzt den Stream
        const bool ok = w->writeFromAudioSampleBuffer (c.audio, 0, c.length());
        w.reset();
        return ok;
    }
}

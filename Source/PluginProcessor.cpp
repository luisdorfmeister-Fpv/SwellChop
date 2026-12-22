#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;
using namespace sc;

namespace
{
    struct PresetDef { const char* name; std::vector<std::pair<const char*, float>> v; };

    const std::vector<PresetDef>& presets()
    {
        static const std::vector<PresetDef> p = {
            { "Init", {} },
            { "Riser Classic",   { { ID::effect, 0 }, { ID::rsSize, 0.85f }, { ID::rsTone, 0.6f }, { ID::rsMix, 1.f }, { ID::srcLen, 1.2f } } },
            { "Riser Dark Wash", { { ID::effect, 0 }, { ID::rsSize, 1.f }, { ID::rsTone, 0.25f }, { ID::rsWidth, 1.f }, { ID::srcLen, 2.f }, { ID::fxRev, 1 }, { ID::revAmt, 0.4f } } },
            { "Stutter 1/16",    { { ID::effect, 1 }, { ID::stRate, 4 }, { ID::stFade, 0.3f }, { ID::stPan, 0.35f }, { ID::srcLen, 0.5f } } },
            { "Stutter Triplet", { { ID::effect, 1 }, { ID::stRate, 5 }, { ID::stFade, 0.6f }, { ID::stPan, 0.5f }, { ID::stRev, 1 }, { ID::srcLen, 0.5f } } },
            { "Stutter to Riser",{ { ID::effect, 1 }, { ID::stRate, 6 }, { ID::stFade, 0.5f }, { ID::chain, 1 }, { ID::rsSize, 0.9f }, { ID::srcLen, 0.5f } } },
            { "LFO Wobble",      { { ID::effect, 2 }, { ID::lfoTarget, 0 }, { ID::lfoShape, 0 }, { ID::lfoSync, 3 }, { ID::lfoDepth, 0.8f }, { ID::lfoRise, 0.5f }, { ID::srcLen, 1.f } } },
            { "Gate 1/8",        { { ID::effect, 2 }, { ID::lfoTarget, 1 }, { ID::lfoShape, 3 }, { ID::lfoSync, 3 }, { ID::lfoDepth, 1.f }, { ID::pulse, 3 }, { ID::srcLen, 1.f } } },
            { "Phone Riser",     { { ID::effect, 0 }, { ID::rsSize, 0.8f }, { ID::fxPhone, 1 }, { ID::fxChorus, 1 }, { ID::chorusAmt, 0.4f }, { ID::srcLen, 1.f } } },
            { "Auto Pan Rise",   { { ID::effect, 2 }, { ID::lfoTarget, 2 }, { ID::lfoShape, 1 }, { ID::lfoSync, 4 }, { ID::lfoDepth, 0.9f }, { ID::lfoRise, 1.f }, { ID::srcLen, 1.f } } },
        };
        return p;
    }

    const StringArray kEffects { "RISER", "STUTTER", "LFO" };
    const StringArray kTargets { "FILTER", "VOLUME", "PAN", "PITCH" };
    const StringArray kShapes { "SINE", "TRIANGLE", "SAW", "SQUARE", "CUSTOM" };
    const StringArray kSides { "AFTER", "BEFORE" };
}

int SwellChopProcessor::numPresets() { return (int) presets().size(); }
String SwellChopProcessor::presetName (int i) { return presets()[(size_t) jlimit (0, numPresets() - 1, i)].name; }

//==============================================================================
AudioProcessorValueTreeState::ParameterLayout SwellChopProcessor::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    auto pid = [] (const char* s) { return ParameterID { s, 1 }; };
    auto fl = [&] (const char* id, const char* name, NormalisableRange<float> r, float def, const char* unit = "")
    { l.add (std::make_unique<AudioParameterFloat> (pid (id), name, r, def, AudioParameterFloatAttributes().withLabel (unit))); };
    auto bl = [&] (const char* id, const char* name, bool def) { l.add (std::make_unique<AudioParameterBool> (pid (id), name, def)); };
    auto ch = [&] (const char* id, const char* name, StringArray s, int def) { l.add (std::make_unique<AudioParameterChoice> (pid (id), name, s, def)); };
    auto skew = [] (float a, float b, float mid) { NormalisableRange<float> r (a, b); r.setSkewForCentre (mid); return r; };

    // Pausen-Erkennung
    fl (ID::thr, "Threshold", { -80.f, -10.f }, -45.f, " dB");
    bl (ID::autoThr, "Auto Threshold", true);
    fl (ID::minLen, "Min Pause", skew (0.1f, 3.f, 0.5f), 0.35f, " s");
    l.add (std::make_unique<AudioParameterInt> (pid (ID::pause), "Pause", 1, 64, 1));

    // Allgemein
    ch (ID::effect, "Effect", kEffects, 0);
    fl (ID::srcLen, "Source Length", skew (0.1f, 5.f, 1.f), 1.f, " s");
    bl (ID::fit, "Fit To Pause", true);
    fl (ID::effLen, "Effect Length", skew (0.25f, 20.f, 3.f), 2.f, " s");
    bl (ID::loop, "Loop", false);
    bl (ID::chain, "Chain Stutter > Riser", false);
    fl (ID::out, "Output", { -24.f, 12.f }, 0.f, " dB");

    // Riser
    fl (ID::rsSize, "Riser Size", { 0.f, 1.f }, 0.8f);
    fl (ID::rsTone, "Riser Tone", { 0.f, 1.f }, 0.6f);
    fl (ID::rsWidth, "Riser Width", { 0.f, 1.f }, 1.f);
    fl (ID::rsMix, "Riser Mix", { 0.f, 1.f }, 1.f);

    // Stutter
    l.add (std::make_unique<AudioParameterInt> (pid (ID::stRepeats), "Repeats", 1, 32, 8));
    ch (ID::stRate, "Stutter Rate", stutterRateNames(), 4);
    fl (ID::stFade, "Fade In", { 0.f, 1.f }, 0.3f);
    fl (ID::stPan, "Stutter Pan", { 0.f, 1.f }, 0.35f);
    bl (ID::stRev, "Reverse Swell", false);

    // LFO
    ch (ID::lfoTarget, "LFO Target", kTargets, 0);
    ch (ID::lfoShape, "LFO Shape", kShapes, 0);
    ch (ID::lfoSync, "LFO Sync", lfoSyncNames(), 3);
    fl (ID::lfoHz, "LFO Rate", skew (0.1f, 30.f, 3.f), 4.f, " Hz");
    fl (ID::lfoDepth, "LFO Depth", { 0.f, 1.f }, 0.7f);
    fl (ID::lfoPhase, "LFO Phase", { 0.f, 1.f }, 0.f);
    fl (ID::lfoRise, "LFO Rise", { 0.f, 1.f }, 0.f);
    ch (ID::lfoSide, "LFO Source", kSides, 0);

    // Pulse + Zusatzeffekte
    ch (ID::pulse, "Pulse", pulseNames(), 0);
    fl (ID::pulseHz, "Pulse Rate", skew (0.5f, 30.f, 6.f), 6.f, " Hz");
    bl (ID::fxPhone, "Phone", false);
    bl (ID::fxChorus, "Chorus", false);
    bl (ID::fxTrem, "Tremolo", false);
    bl (ID::fxRev, "Reverb", false);
    fl (ID::chorusAmt, "Chorus Amount", { 0.f, 1.f }, 0.5f);
    fl (ID::tremAmt, "Tremolo Amount", { 0.f, 1.f }, 0.5f);
    fl (ID::revAmt, "Reverb Amount", { 0.f, 1.f }, 0.5f);

    {
        StringArray n;
        for (int i = 0; i < numPresets(); ++i) n.add (presetName (i));
        ch (ID::preset, "Preset", n, 1);
    }
    return l;
}

//==============================================================================
SwellChopProcessor::SwellChopProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "SWELLCHOP", createLayout())
{
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (p))
            apvts.addParameterListener (r->paramID, this);

    for (int i = 0; i < kCustomShapePoints; ++i)
        customShape[(size_t) i] = std::sin (2.f * MathConstants<float>::pi * (float) i / (float) kCustomShapePoints);

    renderThread.startThread();
    startTimerHz (20);
}

SwellChopProcessor::~SwellChopProcessor()
{
    stopTimer();
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (p))
            apvts.removeParameterListener (r->paramID, this);
    exportThread.stopThread (20000);
    renderThread.signalThreadShouldExit();
    renderEvent.signal();
    renderThread.stopThread (20000);
}

bool SwellChopProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo()
        && l.getMainInputChannelSet() == AudioChannelSet::stereo();
}

void SwellChopProcessor::prepareToPlay (double rate, int)
{
    hostSr = rate;
    if (capState.load() == 1) capState = 0;
    capSampleRate = rate;
    capLen = (int) (kMaxClipSeconds * rate);
    capBuf.setSize (2, capLen);
    capBuf.clear();
    capPos = 0;
}

void SwellChopProcessor::parameterChanged (const String& id, float)
{
    paramDirty = true;
    if (id == ID::thr || id == ID::autoThr || id == ID::minLen)
        detectDirty = true;
}

//==============================================================================
void SwellChopProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2) return;

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) lastBpm.store (*b);
            if (auto ts = pos->getTimeSignature()) beatsPerBar.store (jmax (1, ts->numerator));
        }

    // --- Capture: Eingang aufnehmen (der Eingang läuft unverändert weiter) ---
    if (capState.load() == 1)
    {
        int pos = capPos.load();
        const int take = jmin (n, capLen - pos);
        for (int c = 0; c < 2; ++c)
            if (take > 0) capBuf.copyFrom (c, pos, buffer, c, 0, take);
        pos += take;
        capPos.store (pos);
        if (pos >= capLen) capState.store (2);   // 20 Sekunden voll -> automatisch stoppen
    }

    // --- Vorhören ---
    if (seenVersion != pubVersion.load())
    {
        const SpinLock::ScopedTryLockType lk (playLock);
        if (lk.isLocked()) { aSrc = pubSrc; aRes = pubRes; seenVersion = pubVersion.load(); }
    }

    const int mode = playMode.load();
    if (mode != 0)
    {
        if (playReset.exchange (false)) playPos = 0.0;
        const Clip* c = (mode == 1 ? aSrc : aRes).get();
        if (c == nullptr || c->length() < 2)
        {
            playMode.store (0);
        }
        else
        {
            buffer.clear();                                   // Eingang stumm, während vorgehört wird
            const double inc = c->sr / hostSr;
            const int len = c->length();
            float* L = buffer.getWritePointer (0);
            float* R = buffer.getWritePointer (1);
            const float* sl = c->audio.getReadPointer (0);
            const float* sr_ = c->audio.getReadPointer (jmin (1, c->audio.getNumChannels() - 1));
            for (int i = 0; i < n; ++i)
            {
                if (playPos >= (double) (len - 1))
                {
                    if (apvts.getRawParameterValue (ID::loop)->load() > 0.5f) playPos = 0.0;
                    else { playMode.store (0); break; }
                }
                const int i0 = (int) playPos; const float fr = (float) (playPos - (double) i0);
                L[i] = sl[i0] + (sl[i0 + 1] - sl[i0]) * fr;
                R[i] = sr_[i0] + (sr_[i0 + 1] - sr_[i0]) * fr;
                playPos += inc;
            }
            playPosSec.store (playPos / c->sr);
        }
    }
}

//==============================================================================
RenderSettings SwellChopProcessor::makeSettings() const
{
    auto P = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    RenderSettings s;
    s.bpm = lastBpm.load();
    s.effect = (Effect) jlimit (0, 2, (int) P (ID::effect));
    s.srcLen = P (ID::srcLen);
    s.fit = P (ID::fit) > 0.5f;
    s.effLen = P (ID::effLen);
    s.chain = P (ID::chain) > 0.5f;
    s.outGainDb = P (ID::out);
    s.riser.size = P (ID::rsSize); s.riser.tone = P (ID::rsTone); s.riser.width = P (ID::rsWidth); s.riser.mix = P (ID::rsMix);
    s.stutter.sliceSeconds = stutterRateFraction ((int) P (ID::stRate)) * secondsPerWholeNote (s.bpm);
    s.stutter.repeats = (int) P (ID::stRepeats);
    s.stutter.fadeIn = P (ID::stFade); s.stutter.pan = P (ID::stPan); s.stutter.reverseSwell = P (ID::stRev) > 0.5f;
    s.lfo.target = (LfoTarget) jlimit (0, 3, (int) P (ID::lfoTarget));
    s.lfo.shape = (LfoShape) jlimit (0, 4, (int) P (ID::lfoShape));
    const double frac = lfoSyncFraction ((int) P (ID::lfoSync));
    s.lfo.rateHz = frac > 0.0 ? 1.0 / (frac * secondsPerWholeNote (s.bpm)) : (double) P (ID::lfoHz);
    s.lfo.depth = P (ID::lfoDepth); s.lfo.phase = P (ID::lfoPhase); s.lfo.rise = P (ID::lfoRise);
    s.lfoSourceAfter = (int) P (ID::lfoSide) == 0;
    {
        const std::lock_guard<std::mutex> g (dataMutex);
        s.lfo.custom = customShape;
    }
    s.pulse = (int) P (ID::pulse); s.pulseHz = P (ID::pulseHz);
    s.phone = P (ID::fxPhone) > 0.5f; s.chorus = P (ID::fxChorus) > 0.5f; s.trem = P (ID::fxTrem) > 0.5f; s.rev = P (ID::fxRev) > 0.5f;
    s.chorusAmt = P (ID::chorusAmt); s.tremAmt = P (ID::tremAmt); s.revAmt = P (ID::revAmt);
    s.detector.thresholdDb = P (ID::thr); s.detector.autoMode = P (ID::autoThr) > 0.5f; s.detector.minLenSec = P (ID::minLen);
    s.selectedPause = (int) P (ID::pause);
    return s;
}

ClipPtr SwellChopProcessor::getClip() const { const std::lock_guard<std::mutex> g (dataMutex); return clip; }
std::vector<Pause> SwellChopProcessor::getPauses() const { const std::lock_guard<std::mutex> g (dataMutex); return pauses; }
RenderOutput SwellChopProcessor::getResult() const { const std::lock_guard<std::mutex> g (dataMutex); return result; }
File SwellChopProcessor::getResultFile() const { const std::lock_guard<std::mutex> g (dataMutex); return lastResultFile; }

CustomShape SwellChopProcessor::getCustomShape() const { const std::lock_guard<std::mutex> g (dataMutex); return customShape; }
void SwellChopProcessor::setCustomShape (const CustomShape& s)
{
    { const std::lock_guard<std::mutex> g (dataMutex); customShape = s; }
    paramDirty = true;
}

void SwellChopProcessor::setClip (ClipPtr c)
{
    { const std::lock_guard<std::mutex> g (dataMutex); clip = c; pauses.clear(); result = {}; }
    detectDirty = true;
    paramDirty = true;
    setPlayMode (0);
    sendChangeMessage();
}

void SwellChopProcessor::clearClip() { setClip (nullptr); }

//==============================================================================
double SwellChopProcessor::probeFileSeconds (const File& f, String& error)
{
    AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr || r->sampleRate <= 0) { error = "Datei konnte nicht gelesen werden (WAV oder MP3 verwenden)."; return -1.0; }
    return (double) r->lengthInSamples / r->sampleRate;
}

String SwellChopProcessor::loadFile (const File& f, double startSec)
{
    AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr || r->sampleRate <= 0) return "Datei konnte nicht gelesen werden (WAV oder MP3 verwenden).";

    const int64 start = jlimit<int64> (0, jmax<int64> (0, r->lengthInSamples - 1), (int64) std::floor (startSec * r->sampleRate));
    const int64 maxLen = (int64) (kMaxClipSeconds * r->sampleRate);
    const int len = (int) jmin<int64> (maxLen, r->lengthInSamples - start);
    if (len < 64) return "Die Datei ist zu kurz.";

    auto c = std::make_shared<Clip>();
    c->sr = r->sampleRate;
    c->audio.setSize (2, len);
    AudioBuffer<float> tmp ((int) jmax<unsigned> (1u, r->numChannels), len);
    r->read (&tmp, 0, len, start, true, true);
    c->audio.copyFrom (0, 0, tmp, 0, 0, len);
    c->audio.copyFrom (1, 0, tmp, tmp.getNumChannels() > 1 ? 1 : 0, 0, len);
    setClip (c);
    return {};
}

//==============================================================================
void SwellChopProcessor::startCapture()
{
    if (capLen <= 0) return;
    capPos = 0;
    capBuf.clear();
    capState = 1;
    sendChangeMessage();
}

void SwellChopProcessor::stopCapture()
{
    if (capState.load() == 1) capState = 2;
}

void SwellChopProcessor::finalizeCapture()
{
    const int len = capPos.load();
    capState = 0;
    if (len < 256) { sendChangeMessage(); return; }
    auto c = std::make_shared<Clip>();
    c->sr = capSampleRate;
    c->audio.setSize (2, len);
    for (int ch = 0; ch < 2; ++ch) c->audio.copyFrom (ch, 0, capBuf, ch, 0, len);
    setClip (c);
}

//==============================================================================
void SwellChopProcessor::setPlayMode (int m)
{
    if (m != 0)
    {
        const auto r = getResult();
        {
            const SpinLock::ScopedLockType lk (playLock);
            pubSrc = r.source; pubRes = r.result;
            pubVersion.fetch_add (1);
        }
    }
    playReset = true;
    playMode.store (m);
}

//==============================================================================
void SwellChopProcessor::timerCallback()
{
    if (capState.load() == 2) finalizeCapture();

    const double bpm = lastBpm.load();
    if (std::abs (bpm - lastRenderedBpm) > 0.01) { lastRenderedBpm = bpm; paramDirty = true; }

    if (paramDirty.exchange (false)) requestRender();
}

void SwellChopProcessor::doRender()
{
    ClipPtr c = getClip();
    const RenderSettings s = makeSettings();

    if (c == nullptr)
    {
        { const std::lock_guard<std::mutex> g (dataMutex); pauses.clear(); result = {}; }
        sendChangeMessage();
        return;
    }

    std::vector<Pause> ps;
    if (detectDirty.exchange (false))
    {
        float used = s.detector.thresholdDb;
        ps = detectPauses (*c, s.detector, &used);
        usedThr = used;
        const std::lock_guard<std::mutex> g (dataMutex);
        pauses = ps;
    }
    else
        ps = getPauses();

    RenderOutput out;
    if (! ps.empty())
    {
        const int idx = jlimit (1, (int) ps.size(), s.selectedPause);
        out = renderForPause (*c, ps[(size_t) (idx - 1)], idx, s);
        if (out.result != nullptr)
        {
            const File dir = File::getSpecialLocation (File::tempDirectory).getChildFile ("SwellChop");
            const File f = dir.getChildFile (makeFileName (out));
            if (writeWav24 (f, *out.result)) out.file = f;
        }
    }

    File old;
    {
        const std::lock_guard<std::mutex> g (dataMutex);
        old = lastResultFile;
        result = out;
        lastResultFile = out.file;
    }
    if (old != File() && old != out.file) old.deleteFile();

    // Vorhören mit dem neuen Ergebnis aktualisieren
    {
        const SpinLock::ScopedLockType lk (playLock);
        pubSrc = out.source; pubRes = out.result;
        pubVersion.fetch_add (1);
    }
    sendChangeMessage();
}

bool SwellChopProcessor::saveResultTo (const File& f) const
{
    const auto r = getResult();
    return r.result != nullptr && writeWav24 (f, *r.result);
}

void SwellChopProcessor::renderAllAsync (const File& dir, std::function<void (int, int)> progress,
                                         std::function<void (int, const String&)> finished)
{
    if (exportThread.isThreadRunning()) return;
    ClipPtr c = getClip();
    const auto ps = getPauses();
    const RenderSettings s = makeSettings();
    exportThread.job = [c, ps, s, dir, progress, finished]
    {
        int written = 0;
        String err;
        if (c == nullptr || ps.empty()) err = "Keine Pausen vorhanden.";
        for (size_t i = 0; i < ps.size() && c != nullptr; ++i)
        {
            auto r = renderForPause (*c, ps[i], (int) i + 1, s);
            if (r.result != nullptr)
            {
                if (writeWav24 (dir.getChildFile (makeFileName (r)), *r.result)) ++written;
                else err = "Konnte nicht in den Ordner schreiben.";
            }
            if (progress) progress ((int) i + 1, (int) ps.size());
        }
        if (finished) finished (written, err);
    };
    exportThread.startThread();
}

//==============================================================================
void SwellChopProcessor::applyPreset (int idx)
{
    idx = jlimit (0, numPresets() - 1, idx);
    undoManager.beginNewTransaction ("Preset");
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (p))
        {
            const String id = r->paramID;
            if (id == ID::preset || id == ID::thr || id == ID::autoThr || id == ID::minLen || id == ID::pause || id == ID::out)
                continue;
            r->setValueNotifyingHost (r->getDefaultValue());
        }
    for (auto& kv : presets()[(size_t) idx].v)
        if (auto* r = apvts.getParameter (kv.first))
            r->setValueNotifyingHost (r->convertTo0to1 (kv.second));
    if (auto* r = apvts.getParameter (ID::preset))
        r->setValueNotifyingHost (r->convertTo0to1 ((float) idx));
}

//==============================================================================
// Zustand: Parameter (XML) + LFO-Kurve + Vocal-Clip (verlustfrei als FLAC) im FL-Projekt
void SwellChopProcessor::getStateInformation (MemoryBlock& dest)
{
    MemoryOutputStream out (dest, false);
    out.writeInt (0x53574331);   // "SWC1"

    String xmlText;
    if (auto xml = apvts.copyState().createXml()) xmlText = xml->toString (XmlElement::TextFormat().singleLine());
    out.writeString (xmlText);

    String shape;
    for (float v : getCustomShape()) shape << String (v, 4) << " ";
    out.writeString (shape);

    MemoryBlock flacData;
    double sr = 0.0;
    if (auto c = getClip())
    {
        sr = c->sr;
        FlacAudioFormat flac;
        auto* mos = new MemoryOutputStream (flacData, false);
        std::unique_ptr<AudioFormatWriter> w (flac.createWriterFor (mos, c->sr, 2, 24, {}, 0));
        if (w != nullptr) { w->writeFromAudioSampleBuffer (c->audio, 0, c->length()); w.reset(); }
        else delete mos;
    }
    out.writeDouble (sr);
    out.writeInt64 ((int64) flacData.getSize());
    out.write (flacData.getData(), flacData.getSize());
}

void SwellChopProcessor::setStateInformation (const void* data, int size)
{
    MemoryInputStream in (data, (size_t) size, false);
    if (size < 8 || in.readInt() != 0x53574331) return;

    const String xmlText = in.readString();
    if (auto xml = parseXML (xmlText))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (ValueTree::fromXml (*xml));

    const String shape = in.readString();
    {
        StringArray t; t.addTokens (shape, " ", "");
        t.removeEmptyStrings();
        CustomShape cs = getCustomShape();
        for (int i = 0; i < kCustomShapePoints && i < t.size(); ++i) cs[(size_t) i] = jlimit (-1.f, 1.f, t[i].getFloatValue());
        const std::lock_guard<std::mutex> g (dataMutex);
        customShape = cs;
    }

    const double sr = in.readDouble();
    const int64 flacSize = in.readInt64();
    if (sr > 0 && flacSize > 0 && flacSize <= (int64) (in.getTotalLength() - in.getPosition()))
    {
        MemoryBlock flacData;
        in.readIntoMemoryBlock (flacData, (ssize_t) flacSize);
        FlacAudioFormat flac;
        std::unique_ptr<AudioFormatReader> r (flac.createReaderFor (new MemoryInputStream (flacData.getData(), flacData.getSize(), true), true));
        if (r != nullptr && r->lengthInSamples > 0)
        {
            const int len = (int) jmin<int64> (r->lengthInSamples, (int64) (kMaxClipSeconds * sr) + 4096);
            auto c = std::make_shared<Clip>();
            c->sr = r->sampleRate;
            c->audio.setSize (2, len);
            AudioBuffer<float> tmp ((int) jmax<unsigned> (1u, r->numChannels), len);
            r->read (&tmp, 0, len, 0, true, true);
            c->audio.copyFrom (0, 0, tmp, 0, 0, len);
            c->audio.copyFrom (1, 0, tmp, tmp.getNumChannels() > 1 ? 1 : 0, 0, len);
            setClip (c);
            return;
        }
    }
    clearClip();
}

AudioProcessorEditor* SwellChopProcessor::createEditor() { return new SwellChopEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SwellChopProcessor(); }

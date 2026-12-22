#include "PluginEditor.h"

using namespace juce;
using namespace sc;

namespace
{
    constexpr int kW = 1060, kH = 790;

    // Dialog zum Wählen eines 20-Sekunden-Ausschnitts bei längeren Dateien
    class ExcerptComponent : public Component
    {
    public:
        ExcerptComponent (const File& f, double totalSec, std::function<void (double)> done) : total (totalSec), onDone (std::move (done))
        {
            AudioFormatManager fm; fm.registerBasicFormats();
            if (std::unique_ptr<AudioFormatReader> r { fm.createReaderFor (f) })
            {
                const int cols = 640;
                peaks.assign ((size_t) cols, 0.f);
                AudioBuffer<float> buf (jmax (1, (int) r->numChannels), 16384);
                const int64 per = jmax<int64> (1, r->lengthInSamples / cols);
                for (int c = 0; c < cols; ++c)
                {
                    const int64 a = c * per;
                    float mx = 0.f;
                    for (int64 pos = a; pos < a + per && pos < r->lengthInSamples; pos += 16384 * 8)
                    {
                        const int n = (int) jmin<int64> (2048, r->lengthInSamples - pos);
                        r->read (&buf, 0, n, pos, true, true);
                        mx = jmax (mx, buf.getMagnitude (0, 0, n));
                    }
                    peaks[(size_t) c] = mx;
                }
            }
            ok.setButtonText ("OK"); cancel.setButtonText ("Abbrechen");
            ok.onClick = [this] { finish (start); };
            cancel.onClick = [this] { finish (-1.0); };
            addAndMakeVisible (ok); addAndMakeVisible (cancel);
            setSize (680, 250);
        }
        void paint (Graphics& g) override
        {
            g.fillAll (Sw::panel);
            g.setColour (Sw::text); g.setFont (Sw::font (14.f, true));
            g.drawText ("Die Datei ist " + String (total, 1) + " s lang. Maximal 20 s sind erlaubt - Ausschnitt wählen:", 20, 10, getWidth() - 40, 22, Justification::left);
            auto area = Rectangle<float> (20.f, 44.f, (float) getWidth() - 40.f, 120.f);
            g.setColour (Sw::bg); g.fillRoundedRectangle (area, 8.f);
            g.setColour (Sw::dim);
            for (size_t i = 0; i < peaks.size(); ++i)
            {
                const float h = peaks[i] * area.getHeight() * 0.9f;
                g.fillRect (area.getX() + area.getWidth() * (float) i / (float) peaks.size(), area.getCentreY() - h * 0.5f, 1.f, jmax (1.f, h));
            }
            const float x0 = area.getX() + area.getWidth() * (float) (start / total);
            const float x1 = area.getX() + area.getWidth() * (float) (jmin (total, start + kMaxClipSeconds) / total);
            g.setColour (Sw::teal.withAlpha (0.25f)); g.fillRect (x0, area.getY(), x1 - x0, area.getHeight());
            g.setColour (Sw::teal); g.drawRect (Rectangle<float> (x0, area.getY(), x1 - x0, area.getHeight()), 2.f);
            g.setColour (Sw::text);
            g.drawText ("Ausschnitt: " + String (start, 1) + " s - " + String (jmin (total, start + kMaxClipSeconds), 1) + " s  (zum Verschieben klicken/ziehen)",
                        20, 172, getWidth() - 40, 22, Justification::left);
        }
        void resized() override { ok.setBounds (getWidth() - 220, getHeight() - 44, 90, 30); cancel.setBounds (getWidth() - 120, getHeight() - 44, 100, 30); }
        void mouseDown (const MouseEvent& e) override { move (e); }
        void mouseDrag (const MouseEvent& e) override { move (e); }
    private:
        void move (const MouseEvent& e)
        {
            const double t = ((double) e.x - 20.0) / (double) jmax (1, getWidth() - 40) * total;
            start = jlimit (0.0, jmax (0.0, total - kMaxClipSeconds), t - kMaxClipSeconds * 0.5);
            repaint();
        }
        void finish (double v)
        {
            auto cb = onDone;
            if (auto* dw = findParentComponentOfClass<DialogWindow>()) dw->exitModalState (0);
            if (cb) cb (v);
        }
        double total, start = 0.0;
        std::vector<float> peaks;
        TextButton ok, cancel;
        std::function<void (double)> onDone;
    };
}

struct SwellChopEditor::Root : public Component
{
    void paint (Graphics& g) override
    {
        g.fillAll (Sw::bg);
        g.setColour (Sw::panel); g.fillRect (0, 0, getWidth(), 52);
        g.setColour (Sw::line); g.drawHorizontalLine (52, 0.f, (float) getWidth());
        g.setFont (Sw::font (24.f, true));
        g.setGradientFill (ColourGradient (Sw::teal, 16.f, 0.f, Sw::violet, 120.f, 0.f, false));
        g.drawText ("SWELLCHOP", 16, 0, 200, 52, Justification::centredLeft);
        g.setColour (Sw::orange); g.fillRoundedRectangle (150.f, 33.f, 30.f, 3.f, 1.5f);
        g.setColour (Sw::dim); g.setFont (Sw::font (10.f, true));
        g.drawText ("RISER / STUTTER / LFO", 16, 34, 200, 14, Justification::centredLeft);

        g.setColour (Sw::panel);
        g.fillRoundedRectangle (16.f, 502.f, 1028.f, 176.f, 12.f);
        g.fillRoundedRectangle (16.f, 686.f, 1028.f, 90.f, 12.f);
        g.setColour (Sw::line);
        g.drawRoundedRectangle (16.5f, 502.5f, 1027.f, 175.f, 12.f, 1.f);
        g.drawRoundedRectangle (16.5f, 686.5f, 1027.f, 89.f, 12.f, 1.f);
        g.setColour (Sw::dim); g.setFont (Sw::font (10.f, true));
        g.drawText ("ZUSATZ-EFFEKTE", 30, 690, 200, 14, Justification::left);
    }
};

//==============================================================================
void SwellChopEditor::label (Label& l, const String& t, Justification j, float size, bool bold)
{
    l.setText (t, dontSendNotification);
    l.setJustificationType (j);
    l.setFont (Sw::font (size, bold));
    l.setColour (Label::textColourId, Sw::dim);
    l.setInterceptsMouseClicks (false, false);
    root->addAndMakeVisible (l);
}

Slider& SwellChopEditor::knob (const char* id, const String& text, std::vector<Component*>& group, bool bipolar)
{
    auto& it = knobs[id];
    it.s = std::make_unique<Slider> (Slider::RotaryHorizontalVerticalDrag, Slider::TextBoxBelow);
    it.s->setTextBoxStyle (Slider::TextBoxBelow, false, 74, 16);
    it.s->setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    if (bipolar) it.s->getProperties().set ("bipolar", true);
    it.l = std::make_unique<Label> ("", text);
    it.l->setJustificationType (Justification::centred);
    it.l->setFont (Sw::font (10.f, true));
    it.l->setColour (Label::textColourId, Sw::dim);
    it.l->setInterceptsMouseClicks (false, false);
    root->addAndMakeVisible (*it.s); root->addAndMakeVisible (*it.l);
    it.a = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, *it.s);

    auto* rp = proc.apvts.getParameter (id);
    it.s->textFromValueFunction = [rp] (double v)
    {
        auto t = rp->getText (rp->convertTo0to1 ((float) v), 8);
        if (t.containsChar ('.')) { const double a = std::abs (v); t = String (v, a >= 100.0 ? 0 : (a >= 10.0 ? 1 : 2)); }
        return t + rp->getLabel();
    };
    it.s->valueFromTextFunction = [rp] (const String& t) { return (double) rp->convertFrom0to1 (rp->getValueForText (t)); };
    it.s->updateText();
    it.s->setDoubleClickReturnValue (true, rp->convertFrom0to1 (rp->getDefaultValue()));
    group.push_back (it.s.get()); group.push_back (it.l.get());
    return *it.s;
}

void SwellChopEditor::placeKnob (const char* id, int x, int y)
{
    auto it = knobs.find (id);
    if (it == knobs.end()) return;
    it->second.s->setBounds (x, y, 84, 92);
    it->second.l->setBounds (x, y + 92, 84, 14);
}

TextButton& SwellChopEditor::toggle (const String& text, const char* paramId, std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment>& att)
{
    TextButton* b = nullptr;
    const String pid (paramId);
    if (pid == String (ID::autoThr)) b = &tAuto;
    else if (pid == String (ID::fit)) b = &tFit;
    else if (pid == String (ID::loop)) b = &tLoop;
    else if (pid == String (ID::chain)) b = &tChain;
    else if (pid == String (ID::stRev)) b = &tRev;
    else if (pid == String (ID::fxPhone)) b = &tPhone;
    else if (pid == String (ID::fxChorus)) b = &tChorus;
    else if (pid == String (ID::fxTrem)) b = &tTrem;
    else b = &tReverb;
    b->setButtonText (text);
    b->setClickingTogglesState (true);
    root->addAndMakeVisible (*b);
    att = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, paramId, *b);
    return *b;
}

//==============================================================================
SwellChopEditor::SwellChopEditor (SwellChopProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);
    root = std::make_unique<Root>();
    addAndMakeVisible (*root);

    // --- Kopfzeile ---
    for (auto* b : { &btnPrev, &btnNext, &btnUndo, &btnRedo, &btnLoad, &btnCapture })
        root->addAndMakeVisible (*b);
    for (int i = 0; i < SwellChopProcessor::numPresets(); ++i) presetBox.addItem (SwellChopProcessor::presetName (i), i + 1);
    presetBox.setSelectedId ((int) p.apvts.getRawParameterValue (ID::preset)->load() + 1, dontSendNotification);
    presetBox.onChange = [this] { proc.applyPreset (presetBox.getSelectedId() - 1); };
    root->addAndMakeVisible (presetBox);
    btnPrev.onClick = [this] { const int n = SwellChopProcessor::numPresets(); const int i = (presetBox.getSelectedId() - 2 + n) % n; presetBox.setSelectedId (i + 1, sendNotificationSync); };
    btnNext.onClick = [this] { const int n = SwellChopProcessor::numPresets(); const int i = presetBox.getSelectedId() % n; presetBox.setSelectedId (i + 1, sendNotificationSync); };
    btnUndo.onClick = [this] { proc.undoManager.undo(); };
    btnRedo.onClick = [this] { proc.undoManager.redo(); };
    btnLoad.onClick = [this] { doLoad(); };
    btnCapture.onClick = [this] { if (proc.isCapturing()) proc.stopCapture(); else proc.startCapture(); };
    label (lblBpm, "", Justification::centredRight, 12.f);

    // --- Wellenform ---
    root->addAndMakeVisible (wave);
    root->addAndMakeVisible (scroll);
    scroll.addListener (this);
    scroll.setAutoHide (false);
    wave.onFileDropped = [this] (const File& f) { handleFile (f); };
    wave.onSelectPause = [this] (int idx) { selectPause (idx, false); };
    wave.onViewChanged = [this] (double s) { scroll.setCurrentRangeStart (s, dontSendNotification); };
    wave.onSourceEdgeDragged = [this] (double pos)
    {
        const auto ps = proc.getPauses();
        const int idx = jlimit (1, jmax (1, (int) ps.size()), (int) proc.apvts.getRawParameterValue (ID::pause)->load());
        if (ps.empty()) return;
        const auto& pz = ps[(size_t) (idx - 1)];
        const bool after = (int) proc.apvts.getRawParameterValue (ID::effect)->load() == 0
                        || ((int) proc.apvts.getRawParameterValue (ID::effect)->load() == 2 && (int) proc.apvts.getRawParameterValue (ID::lfoSide)->load() == 0);
        const double len = after ? pos - pz.end : pz.start - pos;
        if (auto* q = proc.apvts.getParameter (ID::srcLen)) q->setValueNotifyingHost (q->convertTo0to1 ((float) jlimit (0.1, 5.0, len)));
    };

    // --- Erkennung ---
    std::vector<Component*> grpDet;
    knob (ID::thr, "THRESHOLD", grpDet);
    knob (ID::minLen, "MIN PAUSE", grpDet);
    knob (ID::srcLen, "QUELLE", grpDet);
    toggle ("AUTO", ID::autoThr, aAuto);
    root->addAndMakeVisible (pauseViewport);
    pauseHolder = std::make_unique<Component>();
    pauseViewport.setViewedComponent (pauseHolder.get(), false);
    pauseViewport.setScrollBarsShown (false, true);
    label (lblInfo, "", Justification::topLeft, 12.f, false);

    // --- Ergebnis ---
    root->addAndMakeVisible (resultView);
    for (auto* b : { &btnPlayWord, &btnPreview, &btnSave, &btnRenderAll, (TextButton*) &btnDrag }) root->addAndMakeVisible (*b);
    btnDrag.setButtonText ("DRAG WAV");
    btnDrag.getFile = [this] { return proc.getResultFile(); };
    btnPlayWord.onClick = [this] { proc.setPlayMode (proc.getPlayMode() == 1 ? 0 : 1); };
    btnPreview.onClick = [this] { proc.setPlayMode (proc.getPlayMode() == 2 ? 0 : 2); };
    btnSave.onClick = [this] { doSave(); };
    btnRenderAll.onClick = [this] { doRenderAll(); };
    toggle ("LOOP", ID::loop, aLoop);
    label (lblStatus, "", Justification::centredLeft, 11.f, false);

    // --- Effekt-Tabs ---
    rowEffect = std::make_unique<ChoiceRow> (*p.apvts.getParameter (ID::effect), StringArray { "RISER", "STUTTER", "LFO" });
    root->addAndMakeVisible (*rowEffect);
    toggle ("FIT TO PAUSE", ID::fit, aFit);

    // Riser
    knob (ID::effLen, "LENGTH", grpRiser); knob (ID::rsSize, "SIZE", grpRiser); knob (ID::rsTone, "TONE", grpRiser);
    knob (ID::rsWidth, "WIDTH", grpRiser); knob (ID::rsMix, "MIX", grpRiser);
    // Stutter
    knob (ID::stRepeats, "REPEATS", grpStutter); knob (ID::stRate, "RATE", grpStutter); knob (ID::stFade, "FADE IN", grpStutter);
    knob (ID::stPan, "PAN", grpStutter);
    toggle ("REVERSE SWELL", ID::stRev, aRev); grpStutter.push_back (&tRev);
    // LFO
    rowTarget = std::make_unique<ChoiceRow> (*p.apvts.getParameter (ID::lfoTarget), StringArray { "FILTER", "VOLUME", "PAN", "PITCH" });
    rowShape = std::make_unique<ChoiceRow> (*p.apvts.getParameter (ID::lfoShape), StringArray { "SINE", "TRI", "SAW", "SQUARE", "DRAW" });
    rowSide = std::make_unique<ChoiceRow> (*p.apvts.getParameter (ID::lfoSide), StringArray { "WORT DANACH", "WORT DAVOR" });
    for (auto* c : { (Component*) rowTarget.get(), (Component*) rowShape.get(), (Component*) rowSide.get() })
    { root->addAndMakeVisible (*c); grpLfo.push_back (c); }
    for (int i = 0; i < lfoSyncNames().size(); ++i) syncBox.addItem (lfoSyncNames()[i], i + 1);
    root->addAndMakeVisible (syncBox); grpLfo.push_back (&syncBox);
    aSync = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, ID::lfoSync, syncBox);
    knob (ID::lfoHz, "RATE (FREE)", grpLfo); knob (ID::lfoDepth, "DEPTH", grpLfo); knob (ID::lfoPhase, "PHASE", grpLfo);
    knob (ID::lfoRise, "RATE RISE", grpLfo);
    root->addAndMakeVisible (shapeEditor); grpLfo.push_back (&shapeEditor);
    shapeEditor.shape = p.getCustomShape();
    shapeEditor.onChange = [this] (const CustomShape& s) { proc.setCustomShape (s); };
    knob (ID::out, "OUTPUT", grpAll, true);

    // --- Zusatz-Effekte ---
    toggle ("PHONE", ID::fxPhone, aPhone);
    toggle ("CHORUS", ID::fxChorus, aChorus);
    toggle ("TREMOLO", ID::fxTrem, aTrem);
    toggle ("REVERB", ID::fxRev, aReverb);
    toggle ("CHAIN: STUTTER > RISER", ID::chain, aChain);
    knob (ID::chorusAmt, "AMOUNT", grpAll); knob (ID::tremAmt, "AMOUNT", grpAll); knob (ID::revAmt, "AMOUNT", grpAll);
    for (int i = 0; i < pulseNames().size(); ++i) pulseBox.addItem (pulseNames()[i], i + 1);
    root->addAndMakeVisible (pulseBox);
    aPulse = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, ID::pulse, pulseBox);
    knob (ID::pulseHz, "PULSE FREE", grpAll);
    label (lblPulse, "PULSE (GATE)", Justification::centredLeft, 10.f);
    label (lblSync, "SYNC", Justification::centredLeft, 10.f);

    proc.addChangeListener (this);
    setResizable (true, true);
    setResizeLimits (795, 592, 2120, 1580);
    getConstrainer()->setFixedAspectRatio ((double) kW / (double) kH);
    setSize (kW, kH);
    refreshAll();
    startTimerHz (20);
}

SwellChopEditor::~SwellChopEditor()
{
    stopTimer();
    proc.removeChangeListener (this);
    scroll.removeListener (this);
    setLookAndFeel (nullptr);
}

//==============================================================================
void SwellChopEditor::resized()
{
    const float s = (float) getWidth() / (float) kW;
    root->setBounds (0, 0, kW, kH);
    root->setTransform (AffineTransform::scale (s));

    // Kopfzeile
    btnPrev.setBounds (270, 12, 28, 28); presetBox.setBounds (302, 12, 210, 28); btnNext.setBounds (516, 12, 28, 28);
    btnUndo.setBounds (560, 12, 56, 28); btnRedo.setBounds (620, 12, 56, 28);
    btnLoad.setBounds (700, 12, 70, 28); btnCapture.setBounds (776, 12, 120, 28);
    lblBpm.setBounds (904, 12, 140, 28);

    wave.setBounds (16, 60, 1028, 150);
    scroll.setBounds (16, 214, 1028, 12);

    // Erkennungs-Zeile (Knöpfe sind 84x106 groß; hier kompakt in einer Reihe)
    placeKnob (ID::thr, 16, 232);
    placeKnob (ID::minLen, 104, 232);
    placeKnob (ID::srcLen, 192, 232);
    tAuto.setBounds (284, 240, 60, 26);
    lblInfo.setBounds (356, 236, 688, 40);
    pauseViewport.setBounds (284, 280, 760, 56);

    resultView.setBounds (16, 346, 640, 104);
    const int bx = 672, bw = 120, bh = 32;
    btnPlayWord.setBounds (bx, 346, bw, bh); btnPreview.setBounds (bx + bw + 8, 346, bw, bh); tLoop.setBounds (bx + 2 * (bw + 8), 346, 120, bh);
    btnDrag.setBounds (bx, 346 + bh + 8, bw, bh); btnSave.setBounds (bx + bw + 8, 346 + bh + 8, bw, bh);
    btnRenderAll.setBounds (bx + 2 * (bw + 8), 346 + bh + 8, 120, bh);
    lblStatus.setBounds (bx, 346 + 2 * (bh + 8), 372, 22);

    // Tabs
    rowEffect->setBounds (16, 458, 360, 34);
    tFit.setBounds (392, 460, 130, 30);
    tChain.setBounds (532, 460, 200, 30);

    // Panelinhalt
    const int ky = 510, x0 = 28;
    placeKnob (ID::effLen, x0, ky); placeKnob (ID::rsSize, x0 + 96, ky); placeKnob (ID::rsTone, x0 + 192, ky);
    placeKnob (ID::rsWidth, x0 + 288, ky); placeKnob (ID::rsMix, x0 + 384, ky);

    placeKnob (ID::stRepeats, x0 + 96, ky); placeKnob (ID::stRate, x0 + 192, ky); placeKnob (ID::stFade, x0 + 288, ky);
    placeKnob (ID::stPan, x0 + 384, ky);
    tRev.setBounds (x0 + 490, ky + 30, 150, 34);

    rowTarget->setBounds (28, 514, 330, 28); rowShape->setBounds (28, 552, 420, 28); rowSide->setBounds (28, 590, 220, 28);
    lblSync.setBounds (262, 576, 60, 12); syncBox.setBounds (262, 590, 90, 28);
    placeKnob (ID::lfoHz, 470, ky); placeKnob (ID::lfoDepth, 566, ky); placeKnob (ID::lfoPhase, 662, ky); placeKnob (ID::lfoRise, 758, ky);
    shapeEditor.setBounds (470, 622, 360, 50);

    placeKnob (ID::out, 940, ky);
    placeKnob (ID::effLen, x0, ky);
    // (LENGTH ist bei LFO ebenfalls sichtbar, siehe showTab)

    // Zusatzeffekte
    tPhone.setBounds (28, 712, 100, 34);
    tChorus.setBounds (140, 712, 100, 34); placeKnob (ID::chorusAmt, 244, 692);
    tTrem.setBounds (348, 712, 100, 34);   placeKnob (ID::tremAmt, 452, 692);
    tReverb.setBounds (556, 712, 100, 34); placeKnob (ID::revAmt, 660, 692);
    lblPulse.setBounds (772, 700, 120, 12); pulseBox.setBounds (772, 716, 100, 30); placeKnob (ID::pulseHz, 880, 692);
    // Kleine Zusatz-Knöpfe: verkleinern, damit sie in den Streifen passen
    for (auto id : { ID::chorusAmt, ID::tremAmt, ID::revAmt, ID::pulseHz })
    {
        auto& k = knobs[id];
        auto b = k.s->getBounds();
        k.s->setBounds (b.getX(), 700, 84, 70);
        k.l->setBounds (b.getX(), 700 + 70 - 2, 84, 12);
    }
    showTab();
}

void SwellChopEditor::showTab()
{
    const int e = (int) proc.apvts.getRawParameterValue (ID::effect)->load();
    auto vis = [] (std::vector<Component*>& g, bool v) { for (auto* c : g) c->setVisible (v); };
    vis (grpRiser, e == 0); vis (grpStutter, e == 1); vis (grpLfo, e == 2);
    // LENGTH-Knopf und OUTPUT sind in allen Tabs sichtbar
    knobs[ID::effLen].s->setVisible (true); knobs[ID::effLen].l->setVisible (true);
    placeKnob (ID::effLen, e == 2 ? 850 : 28, 510);
    lblSync.setVisible (e == 2);
    tChain.setVisible (e == 1);
    // bei Stutter/LFO ohne Riser-Knöpfe: Position von LENGTH bleibt gleich, die anderen verschiebt das Layout bereits
    lastEffect = e;
    applyAccent();
    repaint();
}

void SwellChopEditor::applyAccent()
{
    const Colour c = Sw::accentFor (lastEffect < 0 ? 0 : lastEffect);
    const int argb = (int) c.getARGB();
    for (auto& kv : knobs) kv.second.s->getProperties().set ("accent", argb);
    for (auto* b : { &tAuto, &tFit, &tLoop, &tChain, &tRev, &tPhone, &tChorus, &tTrem, &tReverb, &btnPlayWord, &btnPreview })
        b->getProperties().set ("accent", argb);
    for (auto* r : { rowEffect.get(), rowTarget.get(), rowShape.get(), rowSide.get() }) r->setAccent (c);
    shapeEditor.accent = c;
    root->repaint();
}

//==============================================================================
void SwellChopEditor::handleFile (const File& f)
{
    String err;
    const double secs = SwellChopProcessor::probeFileSeconds (f, err);
    if (secs < 0.0) { AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "SwellChop", err); return; }
    auto load = [this, f] (double start)
    {
        const String e = proc.loadFile (f, start);
        if (e.isNotEmpty()) AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "SwellChop", e);
    };
    if (secs <= kMaxClipSeconds + 0.001) { load (0.0); return; }

    SafePointer<SwellChopEditor> safe (this);
    auto* content = new ExcerptComponent (f, secs, [safe, load] (double start) { if (safe != nullptr && start >= 0.0) load (start); });
    DialogWindow::LaunchOptions o;
    o.content.setOwned (content);
    o.dialogTitle = "20-Sekunden-Ausschnitt wählen";
    o.dialogBackgroundColour = Sw::panel;
    o.escapeKeyTriggersCloseButton = true;
    o.useNativeTitleBar = false;
    o.resizable = false;
    o.launchAsync();
}

void SwellChopEditor::doLoad()
{
    auto chooser = std::make_shared<FileChooser> ("Vocal laden (WAV oder MP3)", File(), "*.wav;*.mp3;*.WAV;*.MP3");
    SafePointer<SwellChopEditor> safe (this);
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                          [safe, chooser] (const FileChooser& fc)
    {
        if (safe != nullptr && fc.getResult() != File()) safe->handleFile (fc.getResult());
    });
}

void SwellChopEditor::doSave()
{
    const auto r = proc.getResult();
    if (r.result == nullptr) return;
    auto chooser = std::make_shared<FileChooser> ("WAV speichern", File::getSpecialLocation (File::userDocumentsDirectory).getChildFile (makeFileName (r)), "*.wav");
    SafePointer<SwellChopEditor> safe (this);
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                          [safe, chooser] (const FileChooser& fc)
    {
        if (safe == nullptr || fc.getResult() == File()) return;
        const bool ok = safe->proc.saveResultTo (fc.getResult().withFileExtension ("wav"));
        safe->statusText = ok ? "Gespeichert: " + fc.getResult().getFileName() : "Speichern fehlgeschlagen";
    });
}

void SwellChopEditor::doRenderAll()
{
    auto chooser = std::make_shared<FileChooser> ("Ordner für alle Pausen wählen", File::getSpecialLocation (File::userDocumentsDirectory));
    SafePointer<SwellChopEditor> safe (this);
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories,
                          [safe, chooser] (const FileChooser& fc)
    {
        if (safe == nullptr || fc.getResult() == File()) return;
        const File dir = fc.getResult();
        safe->statusText = "Rendere ...";
        safe->proc.renderAllAsync (dir,
            [safe] (int done, int total) { MessageManager::callAsync ([safe, done, total] { if (safe != nullptr) safe->statusText = "Rendere " + String (done) + " / " + String (total); }); },
            [safe, dir] (int files, const String& err)
            { MessageManager::callAsync ([safe, files, err, dir] { if (safe != nullptr) safe->statusText = err.isNotEmpty() ? err : String (files) + " WAV-Dateien in " + dir.getFileName(); }); });
    });
}

//==============================================================================
void SwellChopEditor::selectPause (int idx1, bool scrollTo)
{
    if (auto* q = proc.apvts.getParameter (ID::pause)) q->setValueNotifyingHost (q->convertTo0to1 ((float) idx1));
    if (scrollTo)
    {
        const auto ps = proc.getPauses();
        if (idx1 >= 1 && idx1 <= (int) ps.size())
        {
            const double st = jmax (0.0, ps[(size_t) (idx1 - 1)].start - 1.0);
            wave.setViewStart (st);
            scroll.setCurrentRangeStart (wave.getViewStart(), dontSendNotification);
        }
    }
}

void SwellChopEditor::scrollBarMoved (ScrollBar*, double start) { wave.setViewStart (start); }

void SwellChopEditor::changeListenerCallback (ChangeBroadcaster*) { refreshAll(); }

void SwellChopEditor::rebuildPauseButtons()
{
    pauseButtons.clear();
    pauseHolder->removeAllChildren();
    const auto ps = proc.getPauses();
    shownPauses = ps;
    const double bpm = proc.getBpm();
    const int bar = proc.getBeatsPerBar();
    const int w = 168, h = 40;
    for (size_t i = 0; i < ps.size(); ++i)
    {
        auto* b = pauseButtons.add (new TextButton());
        const double bars = secondsToBars (ps[i].len(), bpm, bar);
        b->setButtonText ("#" + String ((int) i + 1) + "   @ " + String (ps[i].start, 2) + " s\n" + String (ps[i].len(), 2) + " s  =  " + String (bars, 2) + " Takte");
        b->onClick = [this, i] { selectPause ((int) i + 1, true); };
        b->setBounds ((int) i * (w + 6), 2, w, h);
        pauseHolder->addAndMakeVisible (b);
    }
    pauseHolder->setSize (jmax (pauseViewport.getWidth(), (int) ps.size() * (w + 6)), 46);
}

void SwellChopEditor::refreshAll()
{
    auto clipPtr = proc.getClip();
    const auto ps = proc.getPauses();
    const auto res = proc.getResult();
    const int eff = (int) proc.apvts.getRawParameterValue (ID::effect)->load();
    const int sel = ps.empty() ? 0 : jlimit (1, (int) ps.size(), (int) proc.apvts.getRawParameterValue (ID::pause)->load());
    const bool after = eff == 0 || (eff == 2 && (int) proc.apvts.getRawParameterValue (ID::lfoSide)->load() == 0);
    const Colour accent = Sw::accentFor (eff);

    wave.setData (clipPtr, ps, sel, res.sourceStart, res.sourceEnd, after, accent);

    // Scrollbalken: Bereich = Clip-Länge, sichtbar immer 10 s
    const double len = clipPtr ? jmax (kViewSeconds, clipPtr->seconds()) : kViewSeconds;
    scroll.setRangeLimits (0.0, len);
    scroll.setCurrentRange (wave.getViewStart(), kViewSeconds, dontSendNotification);
    scroll.setEnabled (clipPtr != nullptr && clipPtr->seconds() > kViewSeconds);

    // Pausen-Buttons nur bei Änderung neu aufbauen
    bool changed = ps.size() != shownPauses.size();
    for (size_t i = 0; ! changed && i < ps.size(); ++i)
        changed = std::abs (ps[i].start - shownPauses[i].start) > 1e-6 || std::abs (ps[i].end - shownPauses[i].end) > 1e-6;
    if (changed) rebuildPauseButtons();
    for (int i = 0; i < pauseButtons.size(); ++i)
    {
        pauseButtons[i]->setToggleState (i + 1 == sel, dontSendNotification);
        pauseButtons[i]->getProperties().set ("accent", (int) accent.getARGB());
    }

    String info;
    if (clipPtr == nullptr) info = "Kein Vocal geladen. Datei auf die Wellenform ziehen, LOAD klicken oder CAPTURE während der Wiedergabe in FL Studio drücken.";
    else if (ps.empty()) info = "Keine Pausen gefunden. Threshold anheben oder Min Pause verkleinern.";
    else
    {
        const auto& p = ps[(size_t) (sel - 1)];
        info = "Pause " + String (sel) + " von " + String ((int) ps.size()) + ":  Start " + String (p.start, 2) + " s,  Länge " + String (p.len(), 2) + " s = "
             + String (secondsToBars (p.len(), proc.getBpm(), proc.getBeatsPerBar()), 2) + " Takte (BPM " + String (proc.getBpm(), 1)
             + ")   |   Schwelle " + String (proc.getUsedThresholdDb(), 1) + " dB";
    }
    lblInfo.setText (info, dontSendNotification);

    String rinfo = res.result ? res.effectName + "  |  " + String (res.result->seconds(), 2) + " s  |  " + makeFileName (res) : String();
    resultView.setResult (res.result, accent, rinfo);

    shapeEditor.shape = proc.getCustomShape();
    shapeEditor.repaint();
    if (lastEffect != eff) showTab();
    lastPause = sel;
}

void SwellChopEditor::timerCallback()
{
    const bool capturing = proc.isCapturing();
    btnCapture.setToggleState (capturing, dontSendNotification);
    btnCapture.setButtonText (capturing ? "STOP  " + String (proc.captureSeconds(), 1) + " s" : "CAPTURE");
    btnCapture.getProperties().set ("accent", (int) Sw::danger.getARGB());
    wave.setCaptureInfo (capturing, proc.captureSeconds());
    wasCapturing = capturing;

    const int pm = proc.getPlayMode();
    btnPlayWord.setToggleState (pm == 1, dontSendNotification);
    btnPreview.setToggleState (pm == 2, dontSendNotification);
    const double pos = proc.getPlayPositionSeconds();
    resultView.setPlayhead (pm == 2 ? pos : -1.0);
    const auto res = proc.getResult();
    wave.setPlayhead (pm == 1 ? res.sourceStart + pos : -1.0);

    lblBpm.setText ("BPM " + String (proc.getBpm(), 1), dontSendNotification);
    lblStatus.setText (statusText, dontSendNotification);

    // Auswahl der Pause / Effekt auch bei Automation oder Preset nachziehen
    const int eff = (int) proc.apvts.getRawParameterValue (ID::effect)->load();
    const int sel = (int) proc.apvts.getRawParameterValue (ID::pause)->load();
    if (eff != lastEffect) showTab();
    if (sel != lastPause) refreshAll();
    presetBox.setSelectedId ((int) proc.apvts.getRawParameterValue (ID::preset)->load() + 1, dontSendNotification);
    btnUndo.setEnabled (proc.undoManager.canUndo());
    btnRedo.setEnabled (proc.undoManager.canRedo());
}

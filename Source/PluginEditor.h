#pragma once
#include "PluginProcessor.h"
#include "UI/SwellUI.h"
#include "UI/WaveView.h"
#include <map>

class SwellChopEditor : public juce::AudioProcessorEditor,
                        private juce::ChangeListener,
                        private juce::Timer,
                        private juce::ScrollBar::Listener
{
public:
    explicit SwellChopEditor (SwellChopProcessor&);
    ~SwellChopEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (Sw::bg); }

private:
    struct Root;
    struct KnobItem
    {
        std::unique_ptr<juce::Slider> s;
        std::unique_ptr<juce::Label> l;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a;
    };

    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    void scrollBarMoved (juce::ScrollBar*, double newRangeStart) override;

    juce::Slider& knob (const char* id, const juce::String& label, std::vector<juce::Component*>& group, bool bipolar = false);
    void placeKnob (const char* id, int x, int y);
    juce::TextButton& toggle (const juce::String& text, const char* paramId, std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att);
    void label (juce::Label& l, const juce::String& t, juce::Justification j = juce::Justification::centredLeft, float size = 12.f, bool bold = true);

    void refreshAll();
    void rebuildPauseButtons();
    void selectPause (int idx1, bool scroll);
    void showTab();
    void applyAccent();
    void handleFile (const juce::File& f);
    void doLoad();
    void doSave();
    void doRenderAll();

    SwellChopProcessor& proc;
    SwellLookAndFeel laf;
    std::unique_ptr<Root> root;

    std::map<juce::String, KnobItem> knobs;
    std::vector<juce::Component*> grpRiser, grpStutter, grpLfo, grpAll;

    WaveView wave;
    ResultView resultView;
    juce::ScrollBar scroll { false };
    juce::Viewport pauseViewport;
    std::unique_ptr<juce::Component> pauseHolder;
    juce::OwnedArray<juce::TextButton> pauseButtons;
    std::vector<sc::Pause> shownPauses;

    juce::TextButton btnLoad { "LOAD" }, btnCapture { "CAPTURE" }, btnUndo { "UNDO" }, btnRedo { "REDO" },
                     btnPrev { "<" }, btnNext { ">" }, btnPlayWord { "PLAY WORD" }, btnPreview { "PREVIEW" },
                     btnSave { "SAVE WAV" }, btnRenderAll { "ALLE PAUSEN RENDERN" };
    DragFileButton btnDrag;
    juce::ComboBox presetBox, syncBox, pulseBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aSync, aPulse;
    std::unique_ptr<ChoiceRow> rowEffect, rowTarget, rowShape, rowSide;
    juce::TextButton tAuto, tFit, tLoop, tChain, tRev, tPhone, tChorus, tTrem, tReverb;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aAuto, aFit, aLoop, aChain, aRev, aPhone, aChorus, aTrem, aReverb;
    ShapeEditor shapeEditor;
    juce::Label lblBpm, lblInfo, lblStatus, lblPulse, lblSync;

    int lastEffect = -1, lastPause = -1;
    bool wasCapturing = false;
    juce::String statusText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SwellChopEditor)
};

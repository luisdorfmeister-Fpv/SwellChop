#pragma once
#include "Common.h"
#include "Engine/Renderer.h"
#include <atomic>
#include <functional>
#include <mutex>

class SwellChopProcessor : public juce::AudioProcessor,
                           public juce::ChangeBroadcaster,
                           private juce::Timer,
                           private juce::AudioProcessorValueTreeState::Listener
{
public:
    SwellChopProcessor();
    ~SwellChopProcessor() override;

    // --- AudioProcessor ---
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SwellChop"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // --- Parameter / Undo ---
    juce::UndoManager undoManager;     // muss vor apvts stehen
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // --- Presets ---
    static int numPresets();
    static juce::String presetName (int i);
    void applyPreset (int i);

    // --- Clip / Pausen / Ergebnis ---
    sc::ClipPtr getClip() const;
    std::vector<sc::Pause> getPauses() const;
    sc::RenderOutput getResult() const;
    float getUsedThresholdDb() const { return usedThr.load(); }
    double getBpm() const { return lastBpm.load(); }
    int getBeatsPerBar() const { return beatsPerBar.load(); }
    sc::RenderSettings makeSettings() const;

    // Datei-Länge in Sekunden (oder -1 bei Fehler)
    static double probeFileSeconds (const juce::File& f, juce::String& error);
    // lädt max. 20 Sekunden ab startSec; leerer String = OK
    juce::String loadFile (const juce::File& f, double startSec);
    void setClip (sc::ClipPtr c);
    void clearClip();

    // --- Capture ---
    void startCapture();
    void stopCapture();
    bool isCapturing() const { return capState.load() == 1; }
    double captureSeconds() const { return capSampleRate > 0 ? (double) capPos.load() / capSampleRate : 0.0; }

    // --- Vorhören (0 = aus, 1 = Quelle/PLAY WORD, 2 = Ergebnis/PREVIEW) ---
    void setPlayMode (int m);
    int getPlayMode() const { return playMode.load(); }
    double getPlayPositionSeconds() const { return playPosSec.load(); }

    // --- LFO-Kurve (selbst gezeichnet) ---
    sc::CustomShape getCustomShape() const;
    void setCustomShape (const sc::CustomShape& s);

    // --- Export ---
    juce::File getResultFile() const;
    bool saveResultTo (const juce::File& f) const;
    void renderAllAsync (const juce::File& dir, std::function<void (int, int)> progress, std::function<void (int, const juce::String&)> finished);

private:
    void timerCallback() override;
    void parameterChanged (const juce::String& id, float) override;
    void finalizeCapture();
    void doRender();
    void requestRender() { renderEvent.signal(); }

    struct RenderThread : public juce::Thread
    {
        explicit RenderThread (SwellChopProcessor& o) : juce::Thread ("SwellChop render"), owner (o) {}
        void run() override
        {
            while (! threadShouldExit())
            {
                owner.renderEvent.wait (-1);
                if (threadShouldExit()) break;
                juce::Thread::sleep (60);          // kurz sammeln, falls mehrere Änderungen kommen
                owner.doRender();
            }
        }
        SwellChopProcessor& owner;
    };
    struct ExportThread : public juce::Thread
    {
        ExportThread() : juce::Thread ("SwellChop export") {}
        void run() override { if (job) job(); }
        std::function<void()> job;
    };

    // Daten (nur Message-/Worker-Threads)
    mutable std::mutex dataMutex;
    sc::ClipPtr clip;
    std::vector<sc::Pause> pauses;
    sc::RenderOutput result;
    sc::CustomShape customShape {};
    juce::File lastResultFile;
    std::atomic<float> usedThr { -45.f };
    std::atomic<double> lastBpm { 120.0 };
    std::atomic<int> beatsPerBar { 4 };
    double lastRenderedBpm = 120.0;

    std::atomic<bool> paramDirty { false }, detectDirty { true };
    juce::WaitableEvent renderEvent;
    RenderThread renderThread { *this };
    ExportThread exportThread;

    // Capture (Audio-Thread schreibt, Message-Thread liest nach capState==2)
    juce::AudioBuffer<float> capBuf;
    std::atomic<int> capState { 0 };      // 0 aus, 1 nimmt auf, 2 fertig
    std::atomic<int> capPos { 0 };
    int capLen = 0;
    double capSampleRate = 44100.0;
    double hostSr = 44100.0;

    // Vorhören
    juce::SpinLock playLock;
    sc::ClipPtr pubSrc, pubRes;
    std::atomic<uint32_t> pubVersion { 0 };
    sc::ClipPtr aSrc, aRes;
    uint32_t seenVersion = 0;
    std::atomic<int> playMode { 0 };
    std::atomic<bool> playReset { false };
    std::atomic<double> playPosSec { 0.0 };
    double playPos = 0.0;                  // in Clip-Samples (nur Audio-Thread)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SwellChopProcessor)
};

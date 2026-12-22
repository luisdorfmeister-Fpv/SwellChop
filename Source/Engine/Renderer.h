#pragma once
#include "../Common.h"
#include "PauseDetector.h"
#include "LfoEngine.h"
#include "RiserEngine.h"
#include "StutterEngine.h"

namespace sc
{
    // Momentaufnahme aller Parameter für einen Render-Durchgang (thread-sicher kopierbar)
    struct RenderSettings
    {
        Effect effect = Effect::Riser;
        double bpm = 120.0;
        float srcLen = 1.f;
        bool fit = true;
        float effLen = 2.f;
        bool chain = false;
        float outGainDb = 0.f;
        RiserParams riser;
        StutterParams stutter;      // sliceSeconds wird beim Snapshot aus Rate+BPM gesetzt
        LfoParams lfo;              // rateHz wird beim Snapshot gesetzt
        bool lfoSourceAfter = true;
        int pulse = 0;              // Index in pulseNames
        float pulseHz = 4.f;
        bool phone = false, chorus = false, trem = false, rev = false;
        float chorusAmt = 0.5f, tremAmt = 0.5f, revAmt = 0.5f;
        DetectorSettings detector;
        int selectedPause = 1;      // 1-basiert
    };

    struct RenderOutput
    {
        ClipPtr result;             // gerendertes Ergebnis (leer, wenn nichts zu tun war)
        ClipPtr source;             // Quellabschnitt (für PLAY WORD)
        double sourceStart = 0.0, sourceEnd = 0.0;   // Position der Quelle im Original (Sekunden)
        double pauseStart = 0.0, pauseEnd = 0.0;
        int pauseIndex = 0;         // 1-basiert
        juce::String effectName;
        juce::File file;            // geschriebene WAV (falls vorhanden)
    };

    juce::String effectName (Effect e);

    // Rendert den Effekt für eine Pause (reiner Rechenschritt, ohne Dateizugriff)
    RenderOutput renderForPause (const Clip& clip, const Pause& pause, int pauseIndex1, const RenderSettings& s);

    // Dateiname mit Zeitposition der Pause im Namen
    juce::String makeFileName (const RenderOutput& r);

    // 24-Bit-WAV schreiben
    bool writeWav24 (const juce::File& f, const Clip& c);
}

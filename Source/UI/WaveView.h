#pragma once
#include "SwellUI.h"
#include "../Common.h"

// Wellenform mit genau 10 Sekunden Sichtfenster, Pausen-Markierungen und ziehbarer Quell-Länge
class WaveView : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    WaveView();

    void setData (sc::ClipPtr clip, std::vector<sc::Pause> pauses, int selected1, double srcStart, double srcEnd,
                  bool srcAfter, juce::Colour accent);
    void setViewStart (double sec);
    double getViewStart() const { return viewStart; }
    void setPlayhead (double sec) { if (std::abs (sec - playhead) > 1e-4) { playhead = sec; repaint(); } }
    void setCaptureInfo (bool capturing, double secs) { capturing_ = capturing; capSecs = secs; repaint(); }

    std::function<void (int)> onSelectPause;          // 1-basiert
    std::function<void (double)> onSourceEdgeDragged; // neue absolute Position der freien Kante (Sekunden)
    std::function<void (double)> onViewChanged;       // Scrollen mit dem Mausrad
    std::function<void (const juce::File&)> onFileDropped;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragEdge = false; }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray& f, int, int) override { dragOver = false; if (f.size() > 0 && onFileDropped) onFileDropped (juce::File (f[0])); repaint(); }
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }

private:
    double xToSec (float x) const { return viewStart + (double) x / (double) juce::jmax (1, getWidth()) * sc::kViewSeconds; }
    float secToX (double s) const { return (float) ((s - viewStart) / sc::kViewSeconds * (double) getWidth()); }
    float srcEdgeX() const { return secToX (srcAfter ? srcEnd : srcStart); }

    sc::ClipPtr clip;
    std::vector<sc::Pause> pauses;
    int selected = 1;
    double srcStart = 0, srcEnd = 0, viewStart = 0, playhead = -1.0, capSecs = 0;
    bool srcAfter = true, dragEdge = false, dragOver = false, capturing_ = false;
    juce::Colour accent = Sw::teal;
};

// Anzeige des gerenderten Ergebnisses (immer komplett, an die Breite angepasst)
class ResultView : public juce::Component
{
public:
    void setResult (sc::ClipPtr c, juce::Colour a, const juce::String& info) { clip = c; accent = a; label = info; repaint(); }
    void setPlayhead (double sec) { if (std::abs (sec - playhead) > 1e-4) { playhead = sec; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    sc::ClipPtr clip;
    juce::Colour accent = Sw::teal;
    juce::String label;
    double playhead = -1.0;
};

#include "WaveView.h"

using namespace juce;

namespace
{
    void drawWave (Graphics& g, const sc::Clip& c, Rectangle<float> area, double t0, double t1, Colour col)
    {
        const int w = (int) area.getWidth();
        if (w < 2) return;
        const float cy = area.getCentreY(), amp = area.getHeight() * 0.46f;
        const float* l = c.audio.getReadPointer (0);
        const float* r = c.audio.getReadPointer (jmin (1, c.audio.getNumChannels() - 1));
        Path p;
        for (int x = 0; x < w; ++x)
        {
            const int a = jlimit (0, c.length(), (int) ((t0 + (t1 - t0) * (double) x / w) * c.sr));
            const int b = jlimit (a, c.length(), (int) ((t0 + (t1 - t0) * (double) (x + 1) / w) * c.sr));
            if (b <= a) continue;
            float mn = 0.f, mx = 0.f;
            const int step = jmax (1, (b - a) / 48);
            for (int i = a; i < b; i += step) { const float v = 0.5f * (l[i] + r[i]); mn = jmin (mn, v); mx = jmax (mx, v); }
            p.addRectangle (area.getX() + (float) x, cy - mx * amp, 1.f, jmax (1.f, (mx - mn) * amp));
        }
        g.setColour (col); g.fillPath (p);
    }
}

WaveView::WaveView() {}

void WaveView::setData (sc::ClipPtr c, std::vector<sc::Pause> p, int sel, double s0, double s1, bool after, Colour a)
{
    clip = c; pauses = std::move (p); selected = sel; srcStart = s0; srcEnd = s1; srcAfter = after; accent = a;
    repaint();
}

void WaveView::setViewStart (double s)
{
    const double maxStart = clip ? jmax (0.0, clip->seconds() - sc::kViewSeconds) : 0.0;
    s = jlimit (0.0, maxStart, s);
    if (std::abs (s - viewStart) > 1e-6) { viewStart = s; repaint(); }
}

void WaveView::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Sw::panel); g.fillRoundedRectangle (r, 10.f);

    // Sekundenraster (genau 10 Sekunden sichtbar)
    g.setFont (Sw::font (10.f));
    for (int s = (int) std::floor (viewStart); s <= (int) std::ceil (viewStart + sc::kViewSeconds); ++s)
    {
        const float x = secToX ((double) s);
        if (x < 0 || x > r.getWidth()) continue;
        g.setColour (Sw::line.withAlpha (0.7f)); g.drawVerticalLine ((int) x, r.getY() + 14.f, r.getBottom());
        g.setColour (Sw::dim); g.drawText (String (s) + "s", (int) x + 3, 1, 40, 13, Justification::left);
    }

    if (clip == nullptr)
    {
        g.setColour (dragOver ? accent : Sw::dim); g.setFont (Sw::font (16.f, true));
        g.drawText (capturing_ ? "AUFNAHME " + String (capSecs, 1) + " s ..." : "WAV / MP3 hier hineinziehen, LOAD klicken oder CAPTURE starten",
                    getLocalBounds(), Justification::centred);
    }
    else
    {
        // Pausen
        for (size_t i = 0; i < pauses.size(); ++i)
        {
            const auto& p = pauses[i];
            const float x0 = secToX (p.start), x1 = secToX (p.end);
            if (x1 < 0 || x0 > r.getWidth()) continue;
            const bool sel = (int) i + 1 == selected;
            const Colour col = sel ? accent : Sw::dim;
            auto pr = Rectangle<float> (jmax (0.f, x0), r.getY() + 14.f, jmin (r.getWidth(), x1) - jmax (0.f, x0), r.getHeight() - 14.f);
            g.setColour (col.withAlpha (sel ? 0.28f : 0.14f)); g.fillRect (pr);
            g.setColour (col.withAlpha (sel ? 0.9f : 0.5f)); g.drawVerticalLine ((int) x0, pr.getY(), pr.getBottom()); g.drawVerticalLine ((int) x1, pr.getY(), pr.getBottom());
            g.setColour (sel ? accent.brighter (0.4f) : Sw::text.withAlpha (0.85f)); g.setFont (Sw::font (13.f, true));
            g.drawText (String ((int) i + 1), pr.withHeight (18.f).translated (0.f, 2.f), Justification::centredTop);
        }

        drawWave (g, *clip, r.withTop (r.getY() + 14.f), viewStart, viewStart + sc::kViewSeconds, Sw::text.withAlpha (0.75f));

        // Quellbereich der gewählten Pause
        if (srcEnd > srcStart)
        {
            const float x0 = secToX (srcStart), x1 = secToX (srcEnd);
            g.setColour (accent.withAlpha (0.18f)); g.fillRect (Rectangle<float> (x0, r.getY() + 14.f, x1 - x0, r.getHeight() - 14.f));
            g.setColour (accent); g.drawRect (Rectangle<float> (x0, r.getY() + 14.f, x1 - x0, r.getHeight() - 14.f), 1.5f);
            const float ex = srcEdgeX();
            g.fillRoundedRectangle (ex - 3.f, r.getCentreY() - 14.f, 6.f, 28.f, 3.f);
        }
        if (playhead >= 0.0)
        {
            g.setColour (Sw::text); g.drawVerticalLine ((int) secToX (playhead), r.getY() + 14.f, r.getBottom());
        }
        if (capturing_)
        {
            g.setColour (Sw::danger); g.setFont (Sw::font (12.f, true));
            g.drawText ("REC " + String (capSecs, 1) + " s", getLocalBounds().reduced (10, 16), Justification::topRight);
        }
    }
    g.setColour (Sw::line); g.drawRoundedRectangle (r.reduced (0.5f), 10.f, 1.f);
}

void WaveView::mouseMove (const MouseEvent& e)
{
    if (clip && srcEnd > srcStart && std::abs ((float) e.x - srcEdgeX()) < 7.f) setMouseCursor (MouseCursor::LeftRightResizeCursor);
    else setMouseCursor (MouseCursor::NormalCursor);
}

void WaveView::mouseDown (const MouseEvent& e)
{
    if (clip == nullptr) return;
    if (srcEnd > srcStart && std::abs ((float) e.x - srcEdgeX()) < 7.f) { dragEdge = true; return; }
    const double t = xToSec ((float) e.x);
    for (size_t i = 0; i < pauses.size(); ++i)
        if (t >= pauses[i].start && t <= pauses[i].end) { if (onSelectPause) onSelectPause ((int) i + 1); return; }
}

void WaveView::mouseDrag (const MouseEvent& e)
{
    if (dragEdge && onSourceEdgeDragged) onSourceEdgeDragged (xToSec ((float) e.x));
}

void WaveView::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w)
{
    if (clip == nullptr || clip->seconds() <= sc::kViewSeconds) return;
    const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : -w.deltaY;
    setViewStart (viewStart + (double) d * 3.0);
    if (onViewChanged) onViewChanged (viewStart);
}

void ResultView::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Sw::panel); g.fillRoundedRectangle (r, 10.f);
    if (clip == nullptr || clip->length() < 2)
    {
        g.setColour (Sw::dim); g.setFont (Sw::font (13.f, true));
        g.drawText ("Ergebnis erscheint hier, sobald eine Pause gewählt ist", getLocalBounds(), Justification::centred);
    }
    else
    {
        drawWave (g, *clip, r.reduced (6.f, 14.f), 0.0, clip->seconds(), accent);
        g.setColour (Sw::dim); g.setFont (Sw::font (11.f, true));
        g.drawText (label, getLocalBounds().reduced (10, 3), Justification::topLeft);
        if (playhead >= 0.0)
        {
            const float x = r.getX() + 6.f + (r.getWidth() - 12.f) * (float) (playhead / clip->seconds());
            g.setColour (Sw::text); g.drawVerticalLine ((int) x, r.getY() + 12.f, r.getBottom() - 6.f);
        }
    }
    g.setColour (Sw::line); g.drawRoundedRectangle (r.reduced (0.5f), 10.f, 1.f);
}

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Engine/LfoEngine.h"

namespace Sw
{
    inline const juce::Colour bg     { 0xff0a0f1f };
    inline const juce::Colour panel  { 0xff121a33 };
    inline const juce::Colour panel2 { 0xff1a2444 };
    inline const juce::Colour line   { 0xff27335a };
    inline const juce::Colour text   { 0xffe8edff };
    inline const juce::Colour dim    { 0xff8995bd };
    inline const juce::Colour teal   { 0xff22d3c5 };   // Riser
    inline const juce::Colour violet { 0xffa07bff };   // Stutter
    inline const juce::Colour orange { 0xffff9a3c };   // LFO
    inline const juce::Colour danger { 0xffff5d73 };

    inline juce::Colour accentFor (int effect) { return effect == 0 ? teal : (effect == 1 ? violet : orange); }
    inline juce::Font font (float h, bool bold = false)
    { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }
}

//==============================================================================
class SwellLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SwellLookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, Sw::bg);
        setColour (juce::ComboBox::backgroundColourId, Sw::panel2);
        setColour (juce::ComboBox::textColourId, Sw::text);
        setColour (juce::ComboBox::outlineColourId, Sw::line);
        setColour (juce::ComboBox::arrowColourId, Sw::dim);
        setColour (juce::PopupMenu::backgroundColourId, Sw::panel);
        setColour (juce::PopupMenu::textColourId, Sw::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, Sw::line);
        setColour (juce::Label::textColourId, Sw::text);
        setColour (juce::Slider::textBoxTextColourId, Sw::text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::ScrollBar::thumbColourId, Sw::line.brighter (0.4f));
        setColour (juce::TextEditor::backgroundColourId, Sw::panel2);
        setColour (juce::TextEditor::textColourId, Sw::text);
        setColour (juce::AlertWindow::backgroundColourId, Sw::panel);
        setColour (juce::AlertWindow::textColourId, Sw::text);
        setColour (juce::TextButton::buttonColourId, Sw::panel2);
        setColour (juce::TextButton::textColourOffId, Sw::text);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        const auto accent = juce::Colour ((juce::uint32) (int) s.getProperties().getWithDefault ("accent", (int) Sw::teal.getARGB()));
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.f);
        const float d = juce::jmin (b.getWidth(), b.getHeight());
        auto c = b.getCentre();
        const float r = d * 0.5f - 2.f;
        const float th = juce::jmax (2.5f, d * 0.075f);
        juce::Path track, val;
        track.addCentredArc (c.x, c.y, r, r, 0.f, a0, a1, true);
        g.setColour (Sw::line); g.strokePath (track, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const bool bipolar = s.getProperties().getWithDefault ("bipolar", false);
        const float ang = a0 + pos * (a1 - a0);
        const float from = bipolar ? (a0 + a1) * 0.5f : a0;
        val.addCentredArc (c.x, c.y, r, r, 0.f, juce::jmin (from, ang), juce::jmax (from, ang), true);
        g.setColour (accent); g.strokePath (val, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (Sw::panel2); g.fillEllipse (c.x - r * 0.62f, c.y - r * 0.62f, r * 1.24f, r * 1.24f);
        const float len = r * 0.55f;
        g.setColour (Sw::text);
        g.drawLine (c.x + std::sin (ang) * r * 0.2f, c.y - std::cos (ang) * r * 0.2f,
                    c.x + std::sin (ang) * len, c.y - std::cos (ang) * len, 2.f);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hover, bool down) override
    {
        const auto accent = juce::Colour ((juce::uint32) (int) b.getProperties().getWithDefault ("accent", (int) Sw::teal.getARGB()));
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = b.getToggleState();
        g.setColour (on ? accent.withAlpha (0.28f) : (down ? Sw::line : (hover ? Sw::panel2.brighter (0.12f) : Sw::panel2)));
        g.fillRoundedRectangle (r, 6.f);
        g.setColour (on ? accent : Sw::line);
        g.drawRoundedRectangle (r, 6.f, on ? 1.5f : 1.f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        const auto accent = juce::Colour ((juce::uint32) (int) b.getProperties().getWithDefault ("accent", (int) Sw::teal.getARGB()));
        g.setColour (b.getToggleState() ? accent.brighter (0.3f) : (b.isEnabled() ? Sw::text : Sw::dim));
        g.setFont (Sw::font (juce::jmin (13.f, (float) b.getHeight() * 0.5f), true));
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 1), juce::Justification::centred, 2);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return Sw::font (13.f, true); }
    juce::Font getPopupMenuFont() override { return Sw::font (13.f); }
};

//==============================================================================
// Zeile aus Buttons für einen Auswahl-Parameter (Radio-Verhalten)
class ChoiceRow : public juce::Component
{
public:
    ChoiceRow (juce::RangedAudioParameter& p, const juce::StringArray& labels)
        : att (p, [this] (float v) { setSel ((int) std::round (v)); })
    {
        for (int i = 0; i < labels.size(); ++i)
        {
            auto* b = buttons.add (new juce::TextButton (labels[i]));
            b->onClick = [this, i] { att.setValueAsCompleteGesture ((float) i); };
            addAndMakeVisible (b);
        }
        att.sendInitialUpdate();
    }
    void setAccent (juce::Colour c)
    {
        for (auto* b : buttons) b->getProperties().set ("accent", (int) c.getARGB());
        repaint();
    }
    void resized() override
    {
        const int n = buttons.size();
        if (n == 0) return;
        const float w = (float) getWidth() / (float) n;
        for (int i = 0; i < n; ++i)
            buttons[i]->setBounds (juce::Rectangle<float> (w * (float) i, 0.f, w, (float) getHeight()).reduced (1.5f, 0.f).toNearestInt());
    }
private:
    void setSel (int s) { for (int i = 0; i < buttons.size(); ++i) buttons[i]->setToggleState (i == s, juce::dontSendNotification); }
    juce::OwnedArray<juce::TextButton> buttons;
    juce::ParameterAttachment att;
};

//==============================================================================
// Selbst zeichenbare LFO-Kurve (64 Punkte, -1..1)
class ShapeEditor : public juce::Component
{
public:
    std::function<void (const sc::CustomShape&)> onChange;
    sc::CustomShape shape {};
    juce::Colour accent = Sw::orange;

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (Sw::bg); g.fillRoundedRectangle (r, 8.f);
        g.setColour (Sw::line); g.drawRoundedRectangle (r.reduced (0.5f), 8.f, 1.f);
        g.drawHorizontalLine ((int) r.getCentreY(), 4.f, r.getRight() - 4.f);
        juce::Path p;
        const int n = sc::kCustomShapePoints;
        for (int i = 0; i <= n; ++i)
        {
            const float x = r.getX() + 6.f + (r.getWidth() - 12.f) * (float) i / (float) n;
            const float v = shape[(size_t) (i % n)];
            const float y = r.getCentreY() - v * (r.getHeight() * 0.5f - 6.f);
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        g.setColour (accent); g.strokePath (p, juce::PathStrokeType (2.f, juce::PathStrokeType::curved));
        g.setColour (Sw::dim); g.setFont (Sw::font (10.f, true));
        g.drawText ("CUSTOM - ZEICHNEN", getLocalBounds().reduced (8, 4), juce::Justification::topLeft);
    }
    void mouseDown (const juce::MouseEvent& e) override { last = -1; edit (e); }
    void mouseDrag (const juce::MouseEvent& e) override { edit (e); }
    void mouseUp (const juce::MouseEvent&) override { if (onChange) onChange (shape); }

private:
    int last = -1;
    void edit (const juce::MouseEvent& e)
    {
        const int n = sc::kCustomShapePoints;
        const float fx = (float) (e.x - 6) / (float) juce::jmax (1, getWidth() - 12);
        const int idx = juce::jlimit (0, n - 1, (int) std::floor (fx * (float) n));
        const float v = juce::jlimit (-1.f, 1.f, ((float) getHeight() * 0.5f - (float) e.y) / ((float) getHeight() * 0.5f - 6.f));
        if (last >= 0 && last != idx)
        {
            const int a = juce::jmin (last, idx), b = juce::jmax (last, idx);
            const float va = shape[(size_t) last];
            for (int i = a; i <= b; ++i)
            {
                const float t = b == a ? 1.f : (float) (i - a) / (float) (b - a);
                shape[(size_t) i] = last < idx ? va + (v - va) * t : v + (va - v) * t;
            }
        }
        else shape[(size_t) idx] = v;
        last = idx;
        repaint();
    }
};

//==============================================================================
// Button, der beim Ziehen eine Datei in den Host (FL-Playlist) ablegt
class DragFileButton : public juce::TextButton
{
public:
    std::function<juce::File()> getFile;
    void mouseDrag (const juce::MouseEvent& e) override
    {
        juce::TextButton::mouseDrag (e);
        if (dragging || e.getDistanceFromDragStart() < 6 || ! getFile) return;
        const auto f = getFile();
        if (f.existsAsFile())
        {
            dragging = true;
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this,
                                                                         [this] { dragging = false; });
        }
    }
    void mouseUp (const juce::MouseEvent& e) override { dragging = false; juce::TextButton::mouseUp (e); }
private:
    bool dragging = false;
};

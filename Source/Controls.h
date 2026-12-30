// Shifted v0.0.2.7 · Build 10 · 2026-12-30 · Pre-Alpha
// Regler im Stil von Shuttered (Housi, 13.12.2026: "Fader und Potis aehnlich Shuttered"):
//   - Poti: Drehknopf mit eckigem LED-Kranz, LED-Farbe je Aufgabe, bipolar (Mitte = 0). Aus Shuttered\Source\ConsoleLookAndFeel.h.
//     Ab v0.0.2.0 dreidimensionaler (Housi, 13.12.2026): weicher Schatten, Sockel, Flanke mit Riffelung, gewoelbte Oberseite
//     mit Licht von links oben, Glanzpunkt, eingelassener Zeiger.
//   - Fader: neu im gleichen Stil (Shuttered hat keinen), LED-Kette neben der Schiene, Kappe wie der Knopf (F7).
//     Ab v0.0.2.7: LEDs von Blau (leer) ueber diverse Farben zu Gruen (voll), Kappe bleibt ueber dem Wertefeld.
//   - Wertefeld unter dem Regler: weich abgerundet wie in Shuttered.
// Mausrad ueber einem Regler dreht den Wert (wie Shuttered), mit Strg zoomt es das Fenster.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <cmath>
#include "CarbonLookAndFeel.h"
#include "DisplayStyle.h"

namespace Shifted
{
    class ShiftedLookAndFeel : public CarbonLookAndFeel
    {
    public:
        ShiftedLookAndFeel()
        {
            setColour (juce::Slider::textBoxTextColourId, textCol);
            setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
            setColour (juce::Slider::textBoxHighlightColourId, accent.withAlpha (0.35f));
            setColour (juce::TextEditor::textColourId, textCol);
            setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff111317));
            setColour (juce::TextEditor::focusedOutlineColourId, accent);
            setColour (juce::CaretComponent::caretColourId, accent);
        }

        static juce::Colour ledOf (juce::Slider& s)
        {
            const auto v = s.getProperties()["led"];
            return v.isVoid() ? accent : juce::Colour ((juce::uint32) (int) v);
        }

        // ---------- Poti (aus Shuttered) ----------
        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                               float a0, float a1, juce::Slider& s) override
        {
            using namespace juce;

            const auto area = Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
            const float size = jmin (area.getWidth(), area.getHeight());
            const auto c = area.getCentre();
            auto& props = s.getProperties();

            const Colour led    = ledOf (s);
            const bool active   = s.isEnabled();
            const bool bipolar  = props.contains ("bipolar") && (bool) props["bipolar"];
            const int n         = jmax (2, props.contains ("ledCount") ? (int) props["ledCount"] : 21);

            const float ringR = size * 0.45f;
            const float ledW  = jmax (3.0f, jmin (size * 0.075f, ringR * (a1 - a0) / (float) n * 0.62f));
            const float ledH  = jmax (3.0f, size * 0.065f);

            for (int i = 0; i < n; ++i)
            {
                const float t = (float) i / (float) (n - 1);
                const float ang = a0 + t * (a1 - a0);
                const Point<float> p (c.x + ringR * std::sin (ang), c.y - ringR * std::cos (ang));

                const float half = 0.5f / (float) (n - 1);
                bool lit = bipolar ? (t >= jmin (0.5f, pos) - half && t <= jmax (0.5f, pos) + half)
                                   : (t <= pos + half * 0.5f);
                lit = lit && active;

                Path cube;
                cube.addRoundedRectangle (-ledW * 0.5f, -ledH * 0.5f, ledW, ledH, 1.2f);
                const auto tf = AffineTransform::rotation (ang).translated (p.x, p.y);
                drawLed (g, cube, tf, led, lit, ledW, ledH);
            }

            const float kr = size * 0.34f;
            drawKnobCap (g, c, kr);

            // Zeiger: eingelassene Rille (dunkel) mit heller Linie, auf der Oberseite
            const Point<float> tc (c.x, c.y - kr * 0.04f);                       // Mitte der Oberseite
            const float cr = kr * 0.76f;
            const float ang = a0 + pos * (a1 - a0);
            const Point<float> p1 (tc.x + cr * 0.22f * std::sin (ang), tc.y - cr * 0.22f * std::cos (ang));
            const Point<float> p2 (tc.x + cr * 0.90f * std::sin (ang), tc.y - cr * 0.90f * std::cos (ang));
            const float lw = jmax (2.0f, size * 0.035f);
            g.setColour (Colours::black.withAlpha (0.7f));
            g.drawLine (Line<float> (p1, p2), lw + 2.0f);
            g.setColour (Colours::white.withAlpha (active ? 0.95f : 0.4f));
            g.drawLine (Line<float> (p1.translated (0.0f, -0.6f), p2.translated (0.0f, -0.6f)), lw);
        }

        // ---------- Fader: Platz und Weg ----------
        // Kappenhoehe aus der Breite (gleich wie in drawLinearSlider)
        static float faderCapH (float width) { return juce::jlimit (18.0f, 34.0f, width * 0.42f); }

        // JUCE haelt die halbe Kappe frei (Thumb-Radius), so bleibt die Kappe auch ganz unten ueber dem Wertefeld
        int getSliderThumbRadius (juce::Slider& s) override
        {
            if (s.getSliderStyle() == juce::Slider::LinearVertical)
                return juce::roundToInt (faderCapH ((float) s.getWidth()) * 0.5f) + 2;
            return CarbonLookAndFeel::getSliderThumbRadius (s);
        }

        // Fader: oben und unten Platz fuer Beschriftungen (props "topGap", "bottomGap" in Pixeln, z. B. SHIFTED / DAW)
        juce::Slider::SliderLayout getSliderLayout (juce::Slider& s) override
        {
            auto l = CarbonLookAndFeel::getSliderLayout (s);
            if (s.getSliderStyle() == juce::Slider::LinearVertical)
            {
                const auto& p = s.getProperties();
                l.sliderBounds.removeFromTop ((int) p.getWithDefault ("topGap", 0));
                l.sliderBounds.removeFromBottom ((int) p.getWithDefault ("bottomGap", 0));
            }
            return l;
        }

        // LED-Farbe am Fader: unten (leer) Blau, oben (voll) Gruen, dazwischen ueber Violett, Rot, Orange und Gelb (Housi, 30.12.2026)
        static juce::Colour faderLedColour (float t)
        {
            const float hue = std::fmod (0.62f + t * (1.333f - 0.62f), 1.0f);
            return juce::Colour::fromHSV (hue, 0.85f, 1.0f, 1.0f);
        }

        // ---------- Fader (neu, Stil Shuttered) ----------
        void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                               float minPos, float maxPos, juce::Slider::SliderStyle style, juce::Slider& s) override
        {
            using namespace juce;
            if (style != Slider::LinearVertical)
            {
                LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minPos, maxPos, style, s);
                return;
            }

            const auto area = Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
            const bool active = s.isEnabled();
            const float capH = faderCapH (area.getWidth());
            const float top = area.getY(), bottom = area.getBottom();          // Kappenweg = Bereich von JUCE (Thumb-Radius)
            const float cx = area.getCentreX() + area.getWidth() * 0.12f;

            // Schiene: dunkle Rille
            const auto slot = Rectangle<float> (cx - 3.0f, top - 4.0f, 6.0f, bottom - top + 8.0f);
            g.setColour (Colour (0xff050608));
            g.fillRoundedRectangle (slot.expanded (1.5f), 4.0f);
            g.setColour (Colour (0xff15161a));
            g.fillRoundedRectangle (slot, 3.0f);

            // LED-Kette links der Schiene (unten beginnend), Ein-Wert (props "zero") = Linie in Silk
            const int n = jmax (4, s.getProperties().contains ("ledCount") ? (int) s.getProperties()["ledCount"] : 25);
            const float ledW = jlimit (6.0f, 14.0f, area.getWidth() * 0.18f);
            const float step = (bottom - top) / (float) (n - 1);
            const float ledH = jmax (2.5f, step * 0.55f);
            const float lx = area.getX() + area.getWidth() * 0.18f;
            const float pos = (float) s.valueToProportionOfLength (s.getValue());
            for (int i = 0; i < n; ++i)
            {
                const float t = (float) i / (float) (n - 1);
                const float ly = bottom - t * (bottom - top);
                const bool lit = active && t <= pos + 0.25f / (float) (n - 1);
                Path cube;
                cube.addRoundedRectangle (-ledW * 0.5f, -ledH * 0.5f, ledW, ledH, 1.2f);
                drawLed (g, cube, AffineTransform::translation (lx, ly), faderLedColour (t), lit, ledW, ledH);
            }

            // Skala rechts: Strich bei 0 dB bzw. Mitte, wenn gesetzt
            if (s.getProperties().contains ("zero"))
            {
                const float zp = (float) s.valueToProportionOfLength ((double) s.getProperties()["zero"]);
                const float zy = bottom - zp * (bottom - top);
                g.setColour (silkCol.withAlpha (0.7f));
                g.drawLine (cx + 8.0f, zy, cx + 16.0f, zy, 1.2f);
            }

            // Kappe: Knopfoberflaeche wie beim Poti, als flache Kappe
            const float capW = jlimit (26.0f, 48.0f, area.getWidth() * 0.52f);
            const auto cap = Rectangle<float> (cx - capW * 0.5f, sliderPos - capH * 0.5f, capW, capH);
            g.setColour (Colours::black.withAlpha (0.55f));
            g.fillRoundedRectangle (cap.translated (1.5f, 3.5f), 4.0f);
            g.setGradientFill (ColourGradient (Colour (0xff565a61), 0.0f, cap.getY(), Colour (0xff141518), 0.0f, cap.getBottom(), false));
            g.fillRoundedRectangle (cap, 4.0f);
            const auto inner = cap.reduced (3.0f);
            g.setGradientFill (ColourGradient (Colour (0xff44484f), 0.0f, inner.getY(), Colour (0xff1c1e22), 0.0f, inner.getBottom(), false));
            g.fillRoundedRectangle (inner, 3.0f);
            g.setColour (Colours::white.withAlpha (0.09f));
            g.drawRoundedRectangle (inner, 3.0f, 1.0f);
            g.setColour (Colours::white.withAlpha (active ? 0.95f : 0.4f));
            g.drawLine (inner.getX() + 3.0f, cap.getCentreY(), inner.getRight() - 3.0f, cap.getCentreY(), 2.0f);
        }

        // ---------- Wertefeld (aus Shuttered) ----------
        void drawLabel (juce::Graphics& g, juce::Label& label) override
        {
            using namespace juce;

            if (dynamic_cast<Slider*> (label.getParentComponent()) == nullptr)
            {
                LookAndFeel_V4::drawLabel (g, label);
                return;
            }

            const auto r = label.getLocalBounds().toFloat().reduced (2.0f, 1.0f);
            const float rad = r.getHeight() * 0.5f;

            g.setGradientFill (ColourGradient (Colour (0xff1a1d23), 0.0f, r.getY(), Colour (0xff111317), 0.0f, r.getBottom(), false));
            g.fillRoundedRectangle (r, rad);
            g.setColour (Colours::white.withAlpha (0.08f));
            g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
            g.setColour (Colours::black.withAlpha (0.35f));
            g.drawRoundedRectangle (r.expanded (0.5f), rad + 0.5f, 1.0f);

            if (! label.isBeingEdited())
            {
                g.setColour (label.findColour (Label::textColourId));
                g.setFont (getLabelFont (label));
                g.drawFittedText (label.getText(), r.toNearestInt(), Justification::centred, 1, 1.0f);
            }
        }

        juce::Font getLabelFont (juce::Label& label) override
        {
            if (dynamic_cast<juce::Slider*> (label.getParentComponent()) != nullptr)
                return interFont (13.0f, true);
            return label.getFont();
        }

    private:
        static void drawLed (juce::Graphics& g, const juce::Path& cube, const juce::AffineTransform& tf, juce::Colour col,
                             bool lit, float ledW, float ledH)
        {
            using namespace juce;
            if (lit)
            {
                Path glow;
                glow.addRoundedRectangle (-ledW, -ledH, ledW * 2.0f, ledH * 2.0f, 3.0f);
                g.setColour (col.withAlpha (0.20f));
                g.fillPath (glow, tf);
                g.setColour (col);
                g.fillPath (cube, tf);
                Path shine;
                shine.addRectangle (-ledW * 0.35f, -ledH * 0.35f, ledW * 0.7f, ledH * 0.22f);
                g.setColour (Colours::white.withAlpha (0.45f));
                g.fillPath (shine, tf);
            }
            else
            {
                g.setColour (Colour (0xff15161a));
                g.fillPath (cube, tf);
                g.setColour (Colour (0xff383b41));
                g.strokePath (cube, PathStrokeType (0.7f), tf);
            }
        }

        // Knopf mit Riffelung (Grundform aus Shuttered), dreidimensional: Licht von links oben
        static void drawKnobCap (juce::Graphics& g, juce::Point<float> c, float kr)
        {
            using namespace juce;
            auto circle = [&c] (float r, float dx = 0.0f, float dy = 0.0f) { return Rectangle<float> (c.x - r + dx, c.y - r + dy, r * 2.0f, r * 2.0f); };

            // 1. Weicher Schlagschatten nach rechts unten (mehrere Lagen)
            for (int i = 5; i >= 1; --i)
            {
                g.setColour (Colours::black.withAlpha (0.09f));
                g.fillEllipse (circle (kr + kr * 0.025f * (float) i, kr * 0.05f, kr * 0.12f));
            }

            // 2. Sockel: dunkler Ring, auf dem der Knopf steht
            g.setColour (Colour (0xff050608));
            g.fillEllipse (circle (kr * 1.05f, 0.0f, kr * 0.03f));

            // 3. Flanke (Seite des Zylinders): oben hell, unten dunkel, mit Riffelung
            g.setGradientFill (ColourGradient (Colour (0xff7a7f88), c.x - kr * 0.4f, c.y - kr, Colour (0xff0b0c0e), c.x + kr * 0.3f, c.y + kr, false));
            g.fillEllipse (circle (kr));
            for (int k = 0; k < 48; ++k)
            {
                const float ang = MathConstants<float>::twoPi * (float) k / 48.0f;
                g.setColour (k % 2 == 0 ? Colours::black.withAlpha (0.40f) : Colours::white.withAlpha (0.07f));
                g.drawLine (c.x + kr * 0.80f * std::sin (ang), c.y - kr * 0.80f * std::cos (ang),
                            c.x + kr * 0.99f * std::sin (ang), c.y - kr * 0.99f * std::cos (ang), 1.1f);
            }
            g.setColour (Colours::black.withAlpha (0.6f));
            g.drawEllipse (circle (kr), 1.0f);

            // 4. Oberseite: leicht nach oben versetzt (wirkt hoeher), gewoelbt mit Licht von links oben
            const float cr = kr * 0.78f;
            const auto top = circle (cr, 0.0f, -kr * 0.04f);
            g.setColour (Colours::black.withAlpha (0.55f));                       // Kante zwischen Flanke und Oberseite
            g.fillEllipse (top.expanded (1.2f).translated (0.0f, 1.0f));
            g.setGradientFill (ColourGradient (Colour (0xff6a6f78), top.getCentreX() - cr * 0.35f, top.getCentreY() - cr * 0.45f,
                                               Colour (0xff17191c), top.getCentreX() + cr * 0.7f, top.getCentreY() + cr * 0.9f, true));
            g.fillEllipse (top);

            // Lichtkante oben, Schattenkante unten
            g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.35f), top.getCentreX(), top.getY(),
                                               Colours::transparentWhite, top.getCentreX(), top.getCentreY(), false));
            g.drawEllipse (top.reduced (0.6f), 1.2f);
            g.setGradientFill (ColourGradient (Colours::transparentBlack, top.getCentreX(), top.getCentreY(),
                                               Colours::black.withAlpha (0.45f), top.getCentreX(), top.getBottom(), false));
            g.drawEllipse (top.reduced (0.6f), 1.2f);

            // 5. Glanzpunkt links oben
            const auto spot = Rectangle<float> (top.getX() + cr * 0.28f, top.getY() + cr * 0.18f, cr * 0.75f, cr * 0.5f);
            g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.22f), spot.getCentreX(), spot.getCentreY(),
                                               Colours::transparentWhite, spot.getRight(), spot.getCentreY(), true));
            g.fillEllipse (spot);
        }
    };

    // Regler: Mausrad dreht den Wert, Strg + Mausrad zoomt das Fenster (wie Shuttered)
    class ShiftedSlider : public juce::Slider
    {
    public:
        std::function<void (const juce::MouseEvent&, const juce::MouseWheelDetails&)> onZoomWheel;

        ShiftedSlider (juce::Colour led, bool bipolar, bool fader)
            : juce::Slider (fader ? juce::Slider::LinearVertical : juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow)
        {
            getProperties().set ("led", (int) led.getARGB());
            getProperties().set ("bipolar", bipolar);
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
            setVelocityBasedMode (false);
            setMouseDragSensitivity (220);
        }

        void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
        {
            if ((e.mods.isCtrlDown() || e.mods.isCommandDown()) && onZoomWheel)
                onZoomWheel (e, w);
            else
                juce::Slider::mouseWheelMove (e, w);
        }
    };
}

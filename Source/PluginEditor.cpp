// Shifted v0.0.2.7 · Build 10 · 2026-12-30 · Pre-Alpha
#include "PluginEditor.h"
#include "InfoWindows.h"
#include "UpdateWindow.h"
#include "Settings.h"
#include "Umlaut.h"
#include "Version.h"
#include "BinaryData.h"

#if JucePlugin_Build_Standalone
 #include <juce_audio_utils/juce_audio_utils.h>
 juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif

using namespace Shifted;

namespace
{
    // Einstellungsdatei der Standalone-App von JUCE (nullptr im Plugin), siehe Settings.h
    juce::PropertiesFile* standaloneSettings()
    {
       #if JucePlugin_Build_Standalone
        if (auto* holder = juce::StandalonePluginHolder::getInstance())
            if (auto* f = dynamic_cast<juce::PropertiesFile*> (holder->settings.get()))
                if (f->getFile() == settingsOptions().getDefaultFile())
                    return f;
       #endif
        return nullptr;
    }

    const bool sharedSettingsReady = [] { sharedSettings() = &standaloneSettings; return true; }();

    const juce::String minus = juce::String::fromUTF8 ("\xe2\x88\x92");

    juce::String signedInt (int v)
    {
        return v > 0 ? "+" + juce::String (v) : v < 0 ? minus + juce::String (-v) : juce::String ("0");
    }

    // Gesamte Verschiebung als "+3 st +12 ct"
    juce::String shiftText (double semitones)
    {
        const int totalCents = juce::roundToInt (semitones * 100.0);
        const int st = totalCents / 100, ct = totalCents % 100;
        if (totalCents == 0)
            return "0 st";
        juce::String s;
        if (st != 0)
            s << signedInt (st) << " st";
        if (ct != 0)
            s << (s.isEmpty() ? "" : "  ") << signedInt (ct) << " ct";
        return s;
    }
}

// ============================================================================
ShiftedEditor::ShiftedEditor (ShiftedProcessor& p)
    : juce::AudioProcessorEditor (p), processor (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (desk);

    // ---------- Kopfzeile ----------
    bPhase = &makeButton ("Pre-Alpha", colPinsel, de ("Phase Pre-Alpha: Funktionen k\xc3\xb6nnen sich \xc3\xa4ndern oder fehlen noch. "
                                                      "Klick \xc3\xb6" "ffnet den Changelog"));
    bTipps = &makeButton ("Tipps", colInfo, de ("Tipps zu Shifted. Dieses Tool wurde mit Claude (KI) erstellt"));
    bMenu  = &makeButton (de ("Men\xc3\xbc"), colAnsicht, de ("Update, Changelog, Tipps, Support & Social Media, Rechtstexte"));
    bUpdate = &makeButton ("Update", colAusgabe, de ("Eine neuere Version ist auf GitHub. Klick \xc3\xb6" "ffnet das Update-Fenster"));
    bUpdate->setVisible (false);
    bPhase->onClick  = [] { openChangelogWindow(); };
    bTipps->onClick  = [] { openTipsWindow(); };
    bMenu->onClick   = [this] { showMenu(); };
    bUpdate->onClick = [] { openUpdateWindow(); };

    // ---------- Tonhoehe ----------
    // Drei gleich grosse Potis in einer Reihe, von links: Cent, Halbtoene, Oktaven (Housi, 13.12.2026)
    sCents = &makeSlider (ParamID::cents, colTon, true, false,
                          de ("Cent (Feinstimmung): \xe2\x88\x92" "100 bis +100, 100 Cent = 1 Halbton. Doppelklick = 0"), 0.0);
    sCents->getProperties().set ("ledCount", 21);
    sSemis = &makeSlider (ParamID::semis, colTon, true, false,
                          de ("Halbt\xc3\xb6ne: \xe2\x88\x92" "12 bis +12. Ziehen oder Mausrad, Doppelklick = 0. Wert anklicken zum Eintippen"), 0.0);
    sSemis->getProperties().set ("ledCount", 25);
    sOct = &makeSlider (ParamID::octave, colTon, true, false,
                        de ("Oktaven: \xe2\x88\x92" "2 bis +2, eine Oktave = 12 Halbt\xc3\xb6ne zus\xc3\xa4tzlich. Doppelklick = 0"), 0.0);
    sOct->getProperties().set ("ledCount", 5);

    // Wertefelder unter den Potis ohne Einheit (Housi, 30.12.2026); Reaper zeigt die Parameter weiter mit Einheit
    for (auto* k : { sCents, sSemis, sOct })
        k->textFromValueFunction = [] (double v) { return signedInt (juce::roundToInt (v)); };
    for (auto* k : { sCents, sSemis, sOct })
        k->updateText();

    for (int v : { -12, -7, -5, -2, -1, 0, 1, 2, 5, 7, 12 })
    {
        const auto tip = v == 0 ? de ("Alles auf 0: Halbt\xc3\xb6ne, Cent und Oktave zur\xc3\xbc" "cksetzen")
                                : de ("Schnellwahl: ") + signedInt (v) + de (" Halbt\xc3\xb6ne (Cent und Oktave auf 0)");
        auto& b = makeButton (signedInt (v), v == 0 ? colReset : colTon, tip);
        b.onClick = [this, v] { quickShift (v); };
        quickButtons.push_back ({ v, &b });
    }

    // ---------- Ausgang ----------
    sMix = &makeSlider (ParamID::mix, colAusgang, false, true,
                        de ("Mix: Anteil des verschobenen Signals. 100 % = nur verschoben, 50 % = Original und verschoben gemischt. Doppelklick = 100 %"), 100.0);
    sOut = &makeSlider (ParamID::output, colAusgang, false, true,
                        de ("Ausgang: Lautst\xc3\xa4rke nach Shifted, \xe2\x88\x92" "24 bis +12 dB. Doppelklick = 0 dB"), 0.0);
    sOut->getProperties().set ("zero", 0.0);
    for (auto* f : { sMix, sOut })                               // Platz fuer SHIFTED oben und DAW unten (Mix), beide gleich hoch
    {
        f->getProperties().set ("topGap", 18);
        f->getProperties().set ("bottomGap", 18);
    }

    bBypass = &makeButton ("Bypass", colModus, de ("Bypass: Originalsignal (gleiche Latenz, weicher \xc3\x9c" "bergang). Entspricht dem Bypass in Reaper"));
    bBypass->setClickingTogglesState (true);
    buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, ParamID::bypass, *bBypass));

    // ---------- Fenster: frei skalierbar nach Regelwerk ----------
    constrainer.setSizeLimits (420, 320, 4096, 1600);
    setConstrainer (&constrainer);
    setResizable (true, true);
    const auto size = savedWindowSize();
    setSize (size.x, size.y);

    updateChecker.onResult = [safe = juce::Component::SafePointer<ShiftedEditor> (this)] (UpdateInfo info)
    {
        if (safe == nullptr || ! info.newer)
            return;
        safe->bUpdate->setButtonText ("Update v" + info.latest);
        safe->bUpdate->setVisible (true);
    };
    if (autoUpdateEnabled())
        updateChecker.start();

    updateMarks();
    startTimerHz (30);
}

ShiftedEditor::~ShiftedEditor()
{
    stopTimer();
    setSavedWindowSize (getWidth(), getHeight());
    popup.reset();
    buttonAttachments.clear();
    sliderAttachments.clear();
    setLookAndFeel (nullptr);
}

DisplayButton& ShiftedEditor::makeButton (const juce::String& text, juce::Colour c, const juce::String& tip)
{
    buttons.push_back (std::make_unique<DisplayButton> (text, c));
    auto& b = *buttons.back();
    b.setTooltip (tip);
    desk.addAndMakeVisible (b);
    return b;
}

ShiftedSlider& ShiftedEditor::makeSlider (const char* id, juce::Colour led, bool bipolar, bool fader, const juce::String& tip, double resetValue)
{
    sliders.push_back (std::make_unique<ShiftedSlider> (led, bipolar, fader));
    auto& s = *sliders.back();
    s.setTooltip (tip);
    s.onZoomWheel = [this] (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
    {
        if (w.deltaY != 0.0f)
            zoomBy (w.deltaY > 0.0f ? 1.1f : 1.0f / 1.1f);
    };
    desk.addAndMakeVisible (s);
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id, s));
    s.setDoubleClickReturnValue (true, resetValue);
    return s;
}

void ShiftedEditor::setParam (const char* id, float plainValue)
{
    if (auto* p = processor.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
        p->endChangeGesture();
    }
    updateMarks();
}

void ShiftedEditor::quickShift (int semitones)
{
    setParam (ParamID::octave, 0.0f);
    setParam (ParamID::cents, 0.0f);
    setParam (ParamID::semis, (float) semitones);
}

// Gewaehlte Knoepfe umranden: Schnellwahl
void ShiftedEditor::updateMarks()
{
    const int oct = juce::roundToInt (processor.apvts.getRawParameterValue (ParamID::octave)->load());

    const int semis = juce::roundToInt (processor.apvts.getRawParameterValue (ParamID::semis)->load());
    const int cents = juce::roundToInt (processor.apvts.getRawParameterValue (ParamID::cents)->load());
    for (auto& [v, b] : quickButtons)
        b->setMarked (oct == 0 && cents == 0 && semis == v);
}

// ============================================================================
// Zoom nach Regelwerk: Mausrad zoomt Breite und Hoehe zusammen um 10 %. Ueber Reglern dreht das Mausrad den Wert,
// dort zoomt Strg + Mausrad (wie Shuttered).
void ShiftedEditor::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (wheel.deltaY != 0.0f)
        zoomBy (wheel.deltaY > 0.0f ? 1.1f : 1.0f / 1.1f);
}

void ShiftedEditor::zoomBy (float factor)
{
    const int w = juce::jlimit (420, 4096, juce::roundToInt ((float) getWidth() * factor));
    const int h = juce::jlimit (320, 1600, juce::roundToInt ((float) getHeight() * factor));
    if (w != getWidth() || h != getHeight())
        setSize (w, h);
}

void ShiftedEditor::resized()
{
    const float k = uiScale();
    desk.setTransform (juce::AffineTransform::scale (k));
    desk.setBounds (0, 0, juce::roundToInt (designWidth()), (int) baseH);
    layoutDesk();
    if (popup != nullptr)
        popup.reset();
}

void ShiftedEditor::layoutDesk()
{
    const float W = designWidth();
    A.header = { 16.0f, 12.0f, W - 32.0f, 52.0f };
    A.desk   = { 16.0f, 74.0f, W - 32.0f, 556.0f };
    A.footer = { 22.0f, 640.0f, W - 44.0f, 24.0f };

    const float gap = 12.0f, pad = 14.0f;
    const float avail = A.desk.getWidth() - 2.0f * pad - 2.0f * gap;
    const float tonW = avail * 0.64f + gap, outW = avail + gap - tonW;
    const float cy = A.desk.getY() + pad, ch = A.desk.getHeight() - 2.0f * pad;
    A.cardTon = { A.desk.getX() + pad, cy, tonW, ch };
    A.cardOut = { A.cardTon.getRight() + gap, cy, outW, ch };

    auto place = [] (juce::Component& c, juce::Rectangle<float> r) { c.setBounds (r.toNearestInt()); };

    // Kopfzeile rechts: Menue, Tipps, Phase, (Update)
    {
        auto r = A.header.reduced (0.0f, 6.0f);
        auto take = [&r] (float w) { auto b = r.removeFromRight (w); r.removeFromRight (8.0f); return b; };
        menuAnchor = take (110.0f);
        place (*bMenu, menuAnchor);
        place (*bTipps, take (100.0f));
        place (*bPhase, take (120.0f));
        place (*bUpdate, take (150.0f));
    }

    // Tonhoehe
    {
        const auto c = A.cardTon;
        A.display = { c.getX() + 14.0f, c.getY() + 34.0f, c.getWidth() - 28.0f, 84.0f };
        // Drei gleich grosse Potis in einer Reihe, gleichmaessig verteilt
        const float rowY = c.getY() + 154.0f, tb = 28.0f;
        const float rowBottom = c.getBottom() - 14.0f - 40.0f - 34.0f;     // ueber Schnellwahl und deren Beschriftung
        const float cellW = (c.getWidth() - 28.0f) / 3.0f;
        const float s = juce::jmin (200.0f, cellW - 12.0f, rowBottom - rowY - tb);
        const float y = rowY + juce::jmax (0.0f, (rowBottom - rowY - tb - s) * 0.5f);
        int i = 0;
        for (auto* k : { sCents, sSemis, sOct })
        {
            k->setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::roundToInt (juce::jmin (s, 100.0f)), (int) tb);
            const float cx = c.getX() + 14.0f + cellW * ((float) i++ + 0.5f);
            place (*k, { cx - s * 0.5f, y, s, s + tb });
        }

        const int n = (int) quickButtons.size();
        const float qg = 5.0f, qh = 40.0f;
        const float qw = (c.getWidth() - 28.0f - qg * (float) (n - 1)) / (float) n;
        for (int i = 0; i < n; ++i)
            place (*quickButtons[(size_t) i].second, { c.getX() + 14.0f + (float) i * (qw + qg), c.getBottom() - 14.0f - qh, qw, qh });
    }

    // Ausgang
    {
        const auto c = A.cardOut;
        const float half = (c.getWidth() - 28.0f - 12.0f) * 0.5f;
        const float fy = c.getY() + 58.0f, fh = c.getBottom() - 14.0f - 40.0f - 16.0f - fy;           // bis ueber Bypass
        sMix->setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::roundToInt (juce::jmin (half, 90.0f)), 28);
        sOut->setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::roundToInt (juce::jmin (half, 90.0f)), 28);
        place (*sMix, { c.getX() + 14.0f, fy, half, fh });
        place (*sOut, { c.getX() + 14.0f + half + 12.0f, fy, half, fh });

        place (*bBypass, { c.getX() + 14.0f, c.getBottom() - 14.0f - 40.0f, c.getWidth() - 28.0f, 40.0f });
    }

    // Glanz der Knoepfe: alle laufen ueber die Entwurfsflaeche (DisplayStyle.h, windowSweep mit designRoot)
}

// ============================================================================
// Umriss eines Pfads (nach id) aus einer eingebetteten SVG-Datei lesen (aus Drummed)
static juce::Path loadSvgPath (const char* data, int size, const juce::String& id)
{
    auto xml = juce::parseXML (juce::String::fromUTF8 (data, size));
    if (xml == nullptr)
        return {};

    std::function<juce::XmlElement* (juce::XmlElement&)> find = [&] (juce::XmlElement& e) -> juce::XmlElement*
    {
        if (e.hasTagName ("path") && e.getStringAttribute ("id") == id)
            return &e;
        for (auto* c : e.getChildIterator())
            if (auto* f = find (*c))
                return f;
        return nullptr;
    };
    if (auto* p = find (*xml))
        return juce::Drawable::parseSVGPath (p->getStringAttribute ("d"));

    // Pfad-id nicht gefunden (z. B. nach dem Bearbeiten in Inkscape neu vergeben): erster Pfad der Datei = Schriftzug
    std::function<juce::XmlElement* (juce::XmlElement&)> first = [&] (juce::XmlElement& e) -> juce::XmlElement*
    {
        if (e.hasTagName ("path"))
            return &e;
        for (auto* c : e.getChildIterator())
            if (auto* f = first (*c))
                return f;
        return nullptr;
    };
    if (auto* p = first (*xml))
        return juce::Drawable::parseSVGPath (p->getStringAttribute ("d"));
    return {};
}

// Schriftzug aus "Shifted Schriftzug und Icon.svg" (Pfad path2 "SHIFTED"), links in area eingepasst.
// Notbehelf ohne SVG: Text in Russo One. Gibt den rechten Rand des Schriftzugs zurueck.
float ShiftedEditor::drawTitle (juce::Graphics& g, juce::Rectangle<float> area, float sweep)
{
    if (logoPath.isEmpty())
    {
        logoPath = loadSvgPath (BinaryData::Shifted_Schriftzug_und_Icon_svg, BinaryData::Shifted_Schriftzug_und_Icon_svgSize, "path2");
        if (logoPath.isEmpty())
        {
            juce::GlyphArrangement ga;
            ga.addFittedText (displayFont (25.0f), "SHIFTED", 0.0f, 0.0f, 200.0f, 40.0f, juce::Justification::centredLeft, 1);
            ga.createPath (logoPath);
        }
    }

    juce::Path path (logoPath);
    path.applyTransform (juce::RectanglePlacement (juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid)
                             .getTransformToFit (logoPath.getBounds(), area.reduced (0.0f, 9.0f)));
    const auto tb = path.getBounds();

    juce::ColourGradient grad (juce::Colour (0xffd8ff9e), tb.getX(), 0.0f, juce::Colour (0xff3fc81e), tb.getRight(), 0.0f, false);
    grad.addColour (0.5, accent);
    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (path);
        drawGlass (g, tb, 0.0f, accent);
        g.setGradientFill (grad);
        g.setOpacity (0.9f);
        g.fillPath (path);
        drawGloss (g, tb, 0.0f, sweep);
    }
    g.setGradientFill (grad);
    g.setOpacity (0.7f);
    g.strokePath (path, juce::PathStrokeType (0.6f));
    g.setOpacity (1.0f);
    titleBounds = tb;
    return tb.getRight();
}

void ShiftedEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0b0d11));
}

void ShiftedEditor::paintDesk (juce::Graphics& g)
{
    const float W = designWidth();
    const float sweep = currentSweep();
    g.fillAll (juce::Colour (0xff0b0d11));

    // Kopfzeile: Schriftzug von Housi (F4) als Glas mit Lime-Verlauf und Glanzband (wie Drummed)
    const float titleRight = drawTitle (g, { 28.0f, 14.0f, 320.0f, 48.0f }, sweep);
    g.setColour (dimCol);
    g.setFont (interFont (12.0f, true));
    g.drawText ("PITCH SHIFTER", juce::Rectangle<float> (titleRight + 16.0f, 30.0f, 160.0f, 20.0f), juce::Justification::centredLeft, false);

    // Pult und Karten
    drawCarbonPanel (g, weave, A.desk, 14.0f);
    for (auto c : { A.cardTon, A.cardOut })
        drawScreen (g, c, 10.0f);

    drawSection (g, { A.cardTon.getX() + 14.0f, A.cardTon.getY() + 10.0f, 200.0f, 16.0f }, de ("Tonh\xc3\xb6he"), colTon);
    drawSection (g, { A.cardOut.getX() + 14.0f, A.cardOut.getY() + 10.0f, 200.0f, 16.0f }, "Mixer", colAusgang);

    // Anzeige der gesamten Verschiebung
    drawGlass (g, A.display, 8.0f, colTon);
    const double total = processor.totalSemitones();
    g.setColour (textCol);
    g.setFont (displayFont (40.0f));
    g.drawText (shiftText (total), A.display.withTrimmedBottom (26.0f).translated (0.0f, 4.0f), juce::Justification::centred, false);
    {
        const juce::String sub = de ("Faktor \xc3\x97") + juce::String (std::pow (2.0, total / 12.0), 3);
        g.setColour (dimCol);
        g.setFont (interFont (13.0f));
        g.drawText (sub, A.display.withTrimmedTop (A.display.getHeight() - 30.0f), juce::Justification::centred, false);
    }
    drawGloss (g, A.display, 8.0f, sweep);

    // Beschriftungen ueber den Reglern
    auto caption = [&g] (juce::Component& c, const juce::String& text, float dy = 22.0f)
    {
        g.setColour (silkCol);
        g.setFont (interFont (12.0f, true));
        const auto b = c.getBounds().toFloat();
        g.drawText (upperDe (text), juce::Rectangle<float> (b.getX() - 20.0f, b.getY() - dy, b.getWidth() + 40.0f, 16.0f),
                    juce::Justification::centred, false);
    };
    caption (*sCents, "Cent", 18.0f);
    caption (*sSemis, de ("Halbt\xc3\xb6ne"), 18.0f);
    caption (*sOct, "Oktaven", 18.0f);
    caption (*sMix, "Mix");
    caption (*sOut, "Ausgang");
    {
        // Mix-Fader: oben SHIFTED (nur verschoben), unten DAW (nur Originalsignal) (Housi, 30.12.2026)
        g.setColour (dimCol);
        g.setFont (interFont (10.5f, true));
        const auto b = sMix->getBounds().toFloat();
        g.drawText ("SHIFTED", juce::Rectangle<float> (b.getX() - 10.0f, b.getY(), b.getWidth() + 20.0f, 16.0f),
                    juce::Justification::centred, false);
        g.drawText ("DAW", juce::Rectangle<float> (b.getX() - 10.0f, b.getBottom() - 28.0f - 17.0f, b.getWidth() + 20.0f, 16.0f),
                    juce::Justification::centred, false);
    }
    {
        g.setColour (silkCol);
        g.setFont (interFont (12.0f, true));
        const auto q = quickButtons.front().second->getBounds().toFloat();
        g.drawText ("SCHNELLWAHL", juce::Rectangle<float> (q.getX(), q.getY() - 22.0f, 200.0f, 16.0f), juce::Justification::centredLeft, false);
    }


    // Fusszeile nach Regelwerk
    g.setColour (mutedCol);
    g.setFont (interFont (10.0f));
    g.drawText (de ("Mausrad = Zoom \xc2\xb7 \xc3\xbc" "ber Reglern: Wert, mit Strg zoomen \xc2\xb7 Doppelklick = Grundwert \xc2\xb7 Ecke ziehen = Gr\xc3\xb6sse frei"),
                A.footer, juce::Justification::centredLeft, true);
    g.setColour (silkCol);
    g.drawText ("Shifted  " + middot() + "  v" + juce::String (SHIFTED_VERSION) + "  " + middot() + "  Build " + SHIFTED_BUILD
                    + "  " + middot() + "  Made by Housi  " + middot() + "  Coded with Claude",
                A.footer, juce::Justification::centredRight, true);
    juce::ignoreUnused (W);
}

// ============================================================================
void ShiftedEditor::timerCallback()
{
    updateMarks();

    // Anzeige (Verschiebung) nur neu zeichnen, wenn sich etwas geaendert hat
    const auto key = shiftText (processor.totalSemitones());
    if (key != lastDisplay)
    {
        lastDisplay = key;
        desk.repaint (A.display.expanded (4.0f).toNearestInt());
    }

    // Glanzband: nur den Streifen neu zeichnen, ueber den es gerade laeuft
    const float sweep = currentSweep();
    if (sweep != lastSweep)
    {
        const float lo = juce::jmin (sweep, lastSweep) - glossSlope * baseH - 4.0f;
        const float hi = juce::jmax (sweep, lastSweep) + glossBandW + 4.0f;
        lastSweep = sweep;
        const auto band = juce::Rectangle<float> (lo, 0.0f, hi - lo, baseH);
        for (auto area : { A.display, titleBounds })
        {
            const auto r = band.getIntersection (area.expanded (4.0f));
            if (! r.isEmpty())
                desk.repaint (r.toNearestInt());
        }
    }
}

// Menue (Knopf oben rechts) als Knopf-Tafel im Carbon-Stil
void ShiftedEditor::showMenu()
{
    std::vector<ButtonPopup::Item> items {
        { "Update",                  colAusgabe, [] { openUpdateWindow(); },    false, "Programm" },
        { "Changelog",               colInfo,    [] { openChangelogWindow(); }, false, "Programm" },
        { "Tipps",                   colInfo,    [] { openTipsWindow(); },      false, "Hilfe" },
        { "Support & Social Media",  colPinsel,  [] { openSupportWindow(); },   false, "Hilfe" },
        { "Rechtstexte",             colZiel,    [] { openLegalWindow (0); },   false, "Hilfe" },
    };
    popup = std::make_unique<ButtonPopup> ("Shifted " + juce::String (SHIFTED_VERSION), std::move (items), 1, 220.0f, 34.0f, menuAnchor,
                                           designWidth(), baseH, uiScale(), [this] { return currentSweep(); });
    popup->onDismiss = [safe = juce::Component::SafePointer<ShiftedEditor> (this), raw = popup.get()]
    {
        if (safe != nullptr && safe->popup.get() == raw)
            safe->popup.reset();
    };
    addAndMakeVisible (*popup);
    popup->setBounds (getLocalBounds());
    popup->toFront (true);
    popup->grabKeyboardFocus();
}

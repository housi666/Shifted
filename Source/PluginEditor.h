// Shifted v0.0.2.1 · Build 4 · 2026-12-13 · Pre-Alpha
// Hauptfenster: Carbon-Pult mit zwei Karten (Tonhoehe mit drei Potis Cent, Halbtoene, Oktaven; Ausgang), Kopfzeile (Schriftzug, Phase, Tipps, Menue),
// Fusszeile. Zoom nach Regelwerk: alle Regler liegen auf einer Entwurfsflaeche (Hoehe 680, Breite frei, mindestens 780),
// die als Ganzes skaliert wird. Grundfunktionen (Update, Tipps, Changelog, Support, Rechtstexte) aus Drummed.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include <vector>
#include "PluginProcessor.h"
#include "Controls.h"
#include "DisplayStyle.h"
#include "ButtonPopup.h"
#include "UpdateChecker.h"

class ShiftedEditor : public juce::AudioProcessorEditor,
                      private juce::Timer
{
public:
    explicit ShiftedEditor (ShiftedProcessor&);
    ~ShiftedEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    static constexpr float baseH = 680.0f, minDesignW = 780.0f;
    float uiScale() const { return juce::jmax (0.05f, juce::jmin ((float) getHeight() / baseH, (float) getWidth() / minDesignW)); }
    float designWidth() const { return (float) getWidth() / uiScale(); }
    float currentSweep() const { return Shifted::globalSweep (designWidth(), baseH); }

    // Entwurfsflaeche: zeichnet Pult, Karten und Anzeigen in Entwurfskoordinaten, traegt alle Regler und Knoepfe
    class Desk : public juce::Component
    {
    public:
        explicit Desk (ShiftedEditor& e) : owner (e) { getProperties().set ("designRoot", true); }
        void paint (juce::Graphics& g) override { owner.paintDesk (g); }
    private:
        ShiftedEditor& owner;
    };

    struct Layout
    {
        juce::Rectangle<float> header, desk, cardTon, cardOut, display, latency, footer;
    };

    void timerCallback() override;
    void paintDesk (juce::Graphics&);
    float drawTitle (juce::Graphics&, juce::Rectangle<float> area, float sweep);
    void layoutDesk();
    void zoomBy (float factor);
    void showMenu();
    void setParam (const char* id, float plainValue);
    void quickShift (int semitones);
    void updateMarks();

    Shifted::DisplayButton& makeButton (const juce::String& text, juce::Colour c, const juce::String& tip);
    Shifted::ShiftedSlider& makeSlider (const char* id, juce::Colour led, bool bipolar, bool fader, const juce::String& tip, double resetValue);

    ShiftedProcessor& processor;
    Shifted::ShiftedLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };
    juce::ComponentBoundsConstrainer constrainer;
    juce::Image weave = Shifted::makeWeaveTile();

    Desk desk { *this };
    Layout A;

    std::vector<std::unique_ptr<Shifted::DisplayButton>> buttons;
    std::vector<std::unique_ptr<Shifted::ShiftedSlider>> sliders;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;

    Shifted::ShiftedSlider *sCents = nullptr, *sSemis = nullptr, *sOct = nullptr, *sMix = nullptr, *sOut = nullptr;
    Shifted::DisplayButton *bPhase = nullptr, *bTipps = nullptr, *bMenu = nullptr, *bUpdate = nullptr;
    Shifted::DisplayButton *bBypass = nullptr;
    std::vector<std::pair<int, Shifted::DisplayButton*>> quickButtons;

    std::unique_ptr<Shifted::ButtonPopup> popup;
    juce::Rectangle<float> menuAnchor;
    juce::Path logoPath;                                     // Schriftzug aus "Shifted Schriftzug und Icon.svg" (SVG-Koordinaten)
    juce::Rectangle<float> titleBounds;                      // Schriftzug in Entwurfskoordinaten (Glanzband neu zeichnen)

    Shifted::UpdateChecker updateChecker;
    float lastSweep = -1.0e6f;
    juce::String lastDisplay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ShiftedEditor)
};

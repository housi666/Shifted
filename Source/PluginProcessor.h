// Shifted v0.0.2.1 · Build 4 · 2026-12-13 · Pre-Alpha
// Audio: Pitch Shifter mit Signalsmith Stretch (MIT), eine Engine in Qualitaet (Block 120 ms, Latenz ca. 150 ms).
// Modus Schnell am 13.12.2026 entfernt (Housi: keine Live-Verwendung geplant).
// Die Latenz wird an Reaper gemeldet, der trockene Anteil (Mix, Bypass) wird um genau diese Zeit verzoegert.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <signalsmith-stretch/signalsmith-stretch.h>
#include <atomic>

namespace Shifted
{
    // Parameter-Kennungen (stehen in Reaper-Projekten und Automationen: nie aendern)
    // "formant", "formantHold" und "mode" wurden am 13.12.2026 entfernt (Housi, vor dem ersten Release): nie wieder vergeben
    namespace ParamID
    {
        inline constexpr const char* semis       = "semis";
        inline constexpr const char* cents       = "cents";
        inline constexpr const char* octave      = "octave";
        inline constexpr const char* mix         = "mix";
        inline constexpr const char* output      = "output";
        inline constexpr const char* bypass      = "bypass";
    }
}

class ShiftedProcessor : public juce::AudioProcessor
{
public:
    ShiftedProcessor();
    ~ShiftedProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Shifted"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    juce::AudioProcessorValueTreeState apvts;

    // Fuer die Anzeige im Fenster
    double totalSemitones() const;                        // Halbtoene + Oktaven * 12 + Cent / 100
    double latencyMs() const { return latencyMsNow.load(); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    using Stretch = signalsmith::stretch::SignalsmithStretch<float>;

    void processWet (juce::AudioBuffer<float>& buffer, int numSamples);
    void processDryOnly (juce::AudioBuffer<float>& buffer);

    Stretch engine;
    int channels = 2;
    double sr = 48000.0;

    juce::AudioBuffer<float> wet, dry;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay { 1 << 16 };
    juce::SmoothedValue<float> mixSmooth, gainSmooth, bypassSmooth;

    std::atomic<double> latencyMsNow { 0.0 };

    std::atomic<float>* pSemis = nullptr;
    std::atomic<float>* pCents = nullptr;
    std::atomic<float>* pOctave = nullptr;
    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pOutput = nullptr;
    std::atomic<float>* pBypass = nullptr;
    juce::AudioProcessorParameter* bypassParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ShiftedProcessor)
};

// Shifted v0.0.2.1 · Build 4 · 2026-12-13 · Pre-Alpha
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace Shifted;

namespace
{
    juce::String signedText (double v, int decimals, const juce::String& unit)
    {
        const auto t = juce::String (std::abs (v), decimals);
        const bool zero = std::abs (v) < 0.5 * std::pow (10.0, -decimals);
        return (zero ? juce::String() : v > 0 ? juce::String ("+") : juce::String::fromUTF8 ("\xe2\x88\x92")) + t + " " + unit;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout ShiftedProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto semiAttr = AudioParameterIntAttributes().withLabel ("st")
                        .withStringFromValueFunction ([] (int v, int) { return signedText (v, 0, "st"); });
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { ParamID::semis, 1 }, String::fromUTF8 ("Halbt\xc3\xb6ne"), -12, 12, 0, semiAttr));

    auto centAttr = AudioParameterFloatAttributes().withLabel ("ct")
                        .withStringFromValueFunction ([] (float v, int) { return signedText (v, 0, "ct"); });
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::cents, 1 }, "Cent",
                                                        NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 0.0f, centAttr));

    auto octAttr = AudioParameterIntAttributes().withLabel ("Okt")
                       .withStringFromValueFunction ([] (int v, int) { return signedText (v, 0, "Okt"); });
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { ParamID::octave, 1 }, "Oktave", -2, 2, 0, octAttr));



    auto mixAttr = AudioParameterFloatAttributes().withLabel ("%")
                       .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; });
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::mix, 1 }, "Mix",
                                                        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f, mixAttr));

    auto outAttr = AudioParameterFloatAttributes().withLabel ("dB")
                       .withStringFromValueFunction ([] (float v, int) { return signedText (v, 1, "dB"); });
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::output, 1 }, "Ausgang",
                                                        NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, outAttr));

    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { ParamID::bypass, 1 }, "Bypass", false));

    return { p.begin(), p.end() };
}

ShiftedProcessor::ShiftedProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Shifted", createLayout())
{
    pSemis       = apvts.getRawParameterValue (ParamID::semis);
    pCents       = apvts.getRawParameterValue (ParamID::cents);
    pOctave      = apvts.getRawParameterValue (ParamID::octave);
    pMix         = apvts.getRawParameterValue (ParamID::mix);
    pOutput      = apvts.getRawParameterValue (ParamID::output);
    pBypass      = apvts.getRawParameterValue (ParamID::bypass);
    bypassParam  = apvts.getParameter (ParamID::bypass);
}

bool ShiftedProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

double ShiftedProcessor::totalSemitones() const
{
    return (double) pSemis->load() + 12.0 * (double) pOctave->load() + (double) pCents->load() / 100.0;
}

void ShiftedProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    channels = juce::jmax (1, getTotalNumOutputChannels());
    const int block = juce::jmax (64, samplesPerBlock);

    // Immer Qualitaet (Housi, 13.12.2026: keine Live-Verwendung geplant): Voreinstellung der Bibliothek, Block 120 ms, Abstand 30 ms.
    // splitComputation = Rechenlast gleichmaessig auf die Bloecke verteilen (keine Spitzen, dafuer etwas mehr Latenz).
    engine.configure (channels, (int) (sr * 0.12), (int) (sr * 0.03), true);
    engine.reset();
    const int latency = engine.inputLatency() + engine.outputLatency();

    wet.setSize (channels, block, false, true, false);
    dry.setSize (channels, block, false, true, false);

    // Latenz an Reaper melden, trockenen Anteil (Mix, Bypass) gleich weit verzoegern
    dryDelay.setMaximumDelayInSamples (latency + 1);
    dryDelay.prepare ({ sr, (juce::uint32) block, (juce::uint32) channels });
    dryDelay.reset();
    dryDelay.setDelay ((float) latency);
    setLatencySamples (latency);
    latencyMsNow = 1000.0 * latency / sr;

    mixSmooth.reset (sr, 0.03);
    gainSmooth.reset (sr, 0.03);
    bypassSmooth.reset (sr, 0.03);
    mixSmooth.setCurrentAndTargetValue (pMix->load() / 100.0f);
    gainSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
    bypassSmooth.setCurrentAndTargetValue (pBypass->load() > 0.5f ? 1.0f : 0.0f);
}

void ShiftedProcessor::processWet (juce::AudioBuffer<float>& buffer, int numSamples)
{
    auto& st = engine;

    // Tonhoehe: tonalityLimit 8 kHz klingt natuerlicher (Empfehlung der Bibliothek)
    st.setTransposeSemitones ((float) totalSemitones(), (float) (8000.0 / sr));

    st.process (buffer.getArrayOfReadPointers(), numSamples, wet.getArrayOfWritePointers(), numSamples);
}

void ShiftedProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    const int nCh = juce::jmin (channels, buffer.getNumChannels());

    mixSmooth.setTargetValue (pMix->load() / 100.0f);
    gainSmooth.setTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
    bypassSmooth.setTargetValue (pBypass->load() > 0.5f ? 1.0f : 0.0f);

    // Grosse Bloecke (mehr als in prepareToPlay angekuendigt) in Stuecken verarbeiten: kein Speicher im Audio-Thread
    const int cap = wet.getNumSamples();
    for (int start = 0; start < total; start += cap)
    {
        const int n = juce::jmin (cap, total - start);
        juce::AudioBuffer<float> part (buffer.getArrayOfWritePointers(), nCh, start, n);

        // trocken: verzoegert um die Latenz der Engine (Mix und Bypass passen zeitlich genau)
        for (int c = 0; c < nCh; ++c)
        {
            const float* in = part.getReadPointer (c);
            float* d = dry.getWritePointer (c);
            for (int i = 0; i < n; ++i)
            {
                dryDelay.pushSample (c, in[i]);
                d[i] = dryDelay.popSample (c);
            }
        }

        processWet (part, n);

        for (int i = 0; i < n; ++i)
        {
            const float m = mixSmooth.getNextValue();
            const float gn = gainSmooth.getNextValue();
            const float b = bypassSmooth.getNextValue();
            for (int c = 0; c < nCh; ++c)
            {
                const float d = dry.getSample (c, i);
                const float processed = (d * (1.0f - m) + wet.getSample (c, i) * m) * gn;
                part.setSample (c, i, processed + (d - processed) * b);
            }
        }
    }
}

// Nur falls ein Host trotz eigenem Bypass-Parameter hier landet: trocken, aber mit gleicher Latenz
void ShiftedProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    processDryOnly (buffer);
}

void ShiftedProcessor::processDryOnly (juce::AudioBuffer<float>& buffer)
{
    const int nCh = juce::jmin (channels, buffer.getNumChannels());
    for (int c = 0; c < nCh; ++c)
    {
        float* x = buffer.getWritePointer (c);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            dryDelay.pushSample (c, x[i]);
            x[i] = dryDelay.popSample (c);
        }
    }
}

void ShiftedProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void ShiftedProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* ShiftedProcessor::createEditor()
{
    return new ShiftedEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ShiftedProcessor();
}

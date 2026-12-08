#include "PluginProcessor.h"
#include "PluginEditor.h"

KassadinAudioProcessor::KassadinAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "KASSADIN_STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout KassadinAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto add = [&p] (const char* id, const char* name, float lo, float hi, float def, float step = 0.01f)
    {
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                    NormalisableRange<float> (lo, hi, step), def));
    };
    add ("depth", "VOID DEPTH", -12.0f, 0.0f, -5.5f, 0.01f);
    add ("width", "RIFT WIDTH", 0.0f, 1.0f, 0.35f);
    add ("echo", "ABYSSAL ECHO", 0.0f, 1.0f, 0.28f);
    add ("resonance", "NULL RESONANCE", 0.0f, 1.0f, 0.35f);
    add ("corruption", "VOID CORRUPTION", 0.0f, 1.0f, 0.22f);
    add ("gate", "RIFT GATE", -60.0f, -12.0f, -36.0f, 0.1f);
    add ("attack", "VOID AWAKENING", 5.0f, 500.0f, 75.0f, 1.0f);
    add ("release", "VOID RETURN", 30.0f, 1500.0f, 350.0f, 1.0f);
    add ("mix", "SOUL BINDING", 0.0f, 1.0f, 1.0f);
    return { p.begin(), p.end() };
}

float KassadinAudioProcessor::getParam (const char* id) const
{
    return parameters.getRawParameterValue (id)->load();
}

void KassadinAudioProcessor::PitchVoice::prepare (int channels, int size)
{
    delay.setSize (channels, size);
    delay.clear();
    writePositions.assign ((size_t) channels, 0);
    phases.assign ((size_t) channels, 0.0);
}

void KassadinAudioProcessor::PitchVoice::reset()
{
    delay.clear();
    std::fill (writePositions.begin(), writePositions.end(), 0);
    std::fill (phases.begin(), phases.end(), 0.0);
}

float KassadinAudioProcessor::PitchVoice::process (int ch, float input, float ratio)
{
    const int length = delay.getNumSamples();
    if (length < 16 || ch >= (int) writePositions.size()) return input;
    int& writePos = writePositions[(size_t) ch];
    double& phase = phases[(size_t) ch];
    delay.setSample (ch, writePos, input);

    // Two overlapping delay heads: a practical real-time granular pitch shifter.
    const double span = (double) length * 0.72;
    const double p1 = phase;
    const double p2 = std::fmod (phase + 0.5, 1.0);
    const double d1 = 2.0 + p1 * span;
    const double d2 = 2.0 + p2 * span;
    auto read = [&] (double d)
    {
        double pos = (double) writePos - d;
        while (pos < 0.0) pos += length;
        const int i0 = (int) pos % length;
        const int i1 = (i0 + 1) % length;
        const float frac = (float) (pos - std::floor (pos));
        return delay.getSample (ch, i0) + frac * (delay.getSample (ch, i1) - delay.getSample (ch, i0));
    };
    const float w1 = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) p1);
    const float w2 = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) p2);
    const float out = (read (d1) * w1 + read (d2) * w2) / juce::jmax (0.001f, w1 + w2);

    phase += (1.0 - ratio) / span;
    if (phase >= 1.0) phase -= std::floor (phase);
    writePos = (writePos + 1) % length;
    return out;
}

void KassadinAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    pitch.prepare (getTotalNumOutputChannels(), juce::jmax (2048, (int) (sampleRate * 0.12)));
    echoBuffer.setSize (getTotalNumOutputChannels(), (int) (sampleRate * 0.8) + 1);
    echoBuffer.clear();
    echoPos = 0;
    envelope = activation = smoothedWet = 0.0f;

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock,
                                  (juce::uint32) getTotalNumOutputChannels() };
    resonance.state = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sampleRate, 780.0f, 0.9f, 1.0f);
    resonance.prepare (spec);
    chorus.prepare (spec);
    chorus.setRate (0.22f);
    chorus.setDepth (0.25f);
    chorus.setCentreDelay (8.0f);
    chorus.setFeedback (0.08f);
    chorus.setMix (0.5f);
    reverb.prepare (spec);
    reverb.setParameters ({ 0.72f, 0.62f, 0.42f, 0.35f, 0.0f, 0.0f });
    shaper.functionToUse = [] (float x) { return std::tanh (x); };
}

void KassadinAudioProcessor::releaseResources()
{
    pitch.reset();
    echoBuffer.clear();
}

bool KassadinAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
        && in == out;
}

void KassadinAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = buffer.getNumChannels();
    const int n = buffer.getNumSamples();
    if (channels == 0 || echoBuffer.getNumSamples() < 2) return;

    const float depth = getParam ("depth");
    const float width = getParam ("width");
    const float echo = getParam ("echo");
    const float res = getParam ("resonance");
    const float corruption = getParam ("corruption");
    const float gateDb = getParam ("gate");
    const float attackMs = getParam ("attack");
    const float releaseMs = getParam ("release");
    const float mix = getParam ("mix");

    const float attackCoef = std::exp (-1.0f / (float) (currentSampleRate * attackMs * 0.001));
    const float releaseCoef = std::exp (-1.0f / (float) (currentSampleRate * releaseMs * 0.001));
    const float threshold = juce::Decibels::decibelsToGain (gateDb);
    const float ratio = std::pow (2.0f, depth / 12.0f);
    float peak = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < channels; ++ch) mono += buffer.getSample (ch, i);
        mono /= (float) channels;
        const float absIn = std::abs (mono);
        const float coef = absIn > envelope ? attackCoef : releaseCoef;
        envelope = coef * envelope + (1.0f - coef) * absIn;
        peak = juce::jmax (peak, absIn);

        // Soft-knee level-to-effect mapping, with a little headroom above threshold.
        const float levelDb = juce::Decibels::gainToDecibels (envelope, -100.0f);
        const float target = juce::jlimit (0.0f, 1.0f, (levelDb - gateDb) / 18.0f);
        const float smoothCoef = target > activation ? attackCoef : releaseCoef;
        activation = smoothCoef * activation + (1.0f - smoothCoef) * target;
        const float wet = activation * mix;
        smoothedWet = wet;

        for (int ch = 0; ch < channels; ++ch)
        {
            const float dry = buffer.getSample (ch, i);
            float shifted = pitch.process (ch, dry, ratio);
            const float resonanceGain = 1.0f + res * 1.8f;
            float voiced = shifted * (1.0f - 0.18f * res) + std::tanh (shifted * resonanceGain) * (0.18f * res);
            voiced = std::tanh (voiced * (1.0f + corruption * 5.0f));
            buffer.setSample (ch, i, dry + wet * (voiced - dry));
        }
    }

    inputMeter.store (juce::jlimit (0.0f, 1.0f, peak * 1.8f));
    activationMeter.store (activation);

    // Stereo width and modulation, followed by a shared reverb return.
    if (channels > 1 && width > 0.001f)
    {
        juce::dsp::AudioBlock<float> block (buffer);
        auto midSide = block;
        for (int i = 0; i < n; ++i)
        {
            const float l = buffer.getSample (0, i), r = buffer.getSample (1, i);
            const float mid = 0.5f * (l + r), side = 0.5f * (l - r) * (1.0f + width);
            buffer.setSample (0, i, mid + side);
            buffer.setSample (1, i, mid - side);
        }
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        chorus.setMix (width * 0.35f);
        chorus.process (ctx);
    }

    if (echo > 0.001f)
    {
        const int delaySamples = juce::jlimit (1, echoBuffer.getNumSamples() - 1, (int) (currentSampleRate * 0.24));
        for (int i = 0; i < n; ++i)
        {
            const int readPos = (echoPos - delaySamples + echoBuffer.getNumSamples()) % echoBuffer.getNumSamples();
            for (int ch = 0; ch < channels; ++ch)
            {
                const float in = buffer.getSample (ch, i);
                const float delayed = echoBuffer.getSample (ch, readPos);
                echoBuffer.setSample (ch, echoPos, in + delayed * 0.28f * echo);
                buffer.setSample (ch, i, in + delayed * 0.42f * echo * activation);
            }
            echoPos = (echoPos + 1) % echoBuffer.getNumSamples();
        }
    }

    {
        // A reverb mindig fut (a lecsengés nem vágódik el), a dry jel 100%-on marad,
        // csak a wet rész függ az aktivációtól -> nincs hangerőugrás / kattogás.
        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        reverb.setParameters ({ 0.72f, 0.55f, (0.20f + 0.25f * echo) * activation, 1.0f, 0.0f, 0.0f });
        reverb.process (ctx);
    }
}

void KassadinAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, dest);
}

void KassadinAudioProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KassadinAudioProcessor();
}
juce::AudioProcessorEditor* KassadinAudioProcessor::createEditor()
{
    return new KassadinAudioProcessorEditor (*this);
}

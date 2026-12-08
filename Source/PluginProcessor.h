#pragma once
#include <JuceHeader.h>

class KassadinAudioProcessor final : public juce::AudioProcessor
{
public:
    KassadinAudioProcessor();
    ~KassadinAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float> inputMeter { 0.0f };
    std::atomic<float> activationMeter { 0.0f };

private:
    struct PitchVoice
    {
        juce::AudioBuffer<float> delay;
        std::vector<int> writePositions;
        std::vector<double> phases;
        void prepare (int channels, int size);
        float process (int channel, float input, float ratio);
        void reset();
    };

    PitchVoice pitch;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                   juce::dsp::IIR::Coefficients<float>> resonance;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;
    juce::dsp::WaveShaper<float> shaper;

    double currentSampleRate = 44100.0;
    float envelope = 0.0f;
    float activation = 0.0f;
    float smoothedWet = 0.0f;
    float echoWrite = 0.0f;
    juce::AudioBuffer<float> echoBuffer;
    int echoPos = 0;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    float getParam (const char* id) const;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KassadinAudioProcessor)
};

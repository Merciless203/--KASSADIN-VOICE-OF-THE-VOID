#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class KassadinAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                           private juce::Timer
{
public:
    explicit KassadinAudioProcessorEditor (KassadinAudioProcessor&);
    ~KassadinAudioProcessorEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class VoidKnob final : public juce::Slider
    {
    public:
        VoidKnob() { setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 20); }
        void paint (juce::Graphics& g) override;
    };

    class Meter final : public juce::Component
    {
    public:
        Meter (juce::String label, std::function<float()> source) : title (std::move (label)), readValue (std::move (source)) {}
        void paint (juce::Graphics&) override;
    private:
        juce::String title;
        std::function<float()> readValue;
    };

    void timerCallback() override;
    void addKnob (int index, const juce::String& name, const juce::String& id);
    KassadinAudioProcessor& processor;
    std::array<std::unique_ptr<VoidKnob>, 9> knobs;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 9> attachments;
    std::array<std::unique_ptr<juce::Label>, 9> labels;
    Meter inputMeter, activationMeter;
    juce::Label brand, subtitle;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KassadinAudioProcessorEditor)
};

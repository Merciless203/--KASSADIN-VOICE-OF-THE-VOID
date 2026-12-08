#include "PluginEditor.h"

namespace
{
    const juce::Colour bg (0xff10071d), violet (0xffa855f7), pale (0xffe9d5ff);
    const std::array<const char*, 9> names { "VOID DEPTH", "RIFT WIDTH", "ABYSSAL ECHO",
        "NULL RESONANCE", "VOID CORRUPTION", "RIFT GATE", "VOID AWAKENING",
        "VOID RETURN", "SOUL BINDING" };
    const std::array<const char*, 9> ids { "depth", "width", "echo", "resonance",
        "corruption", "gate", "attack", "release", "mix" };
}

KassadinAudioProcessorEditor::KassadinAudioProcessorEditor (KassadinAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p),
      inputMeter ("INPUT LEVEL", [&p] { return p.inputMeter.load(); }),
      activationMeter ("VOID ACTIVATION", [&p] { return p.activationMeter.load(); })
{
    setSize (900, 590);
    brand.setText ("KASSADIN", juce::dontSendNotification);
    brand.setJustificationType (juce::Justification::centred);
    brand.setColour (juce::Label::textColourId, pale);
    brand.setFont (juce::Font (juce::FontOptions (34.0f, juce::Font::bold)));
    addAndMakeVisible (brand);
    subtitle.setText ("V O I C E   O F   T H E   V O I D", juce::dontSendNotification);
    subtitle.setJustificationType (juce::Justification::centred);
    subtitle.setColour (juce::Label::textColourId, violet);
    subtitle.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    addAndMakeVisible (subtitle);

    for (int i = 0; i < 9; ++i) addKnob (i, names[(size_t) i], ids[(size_t) i]);
    addAndMakeVisible (inputMeter);
    addAndMakeVisible (activationMeter);
    startTimerHz (30);
}

void KassadinAudioProcessorEditor::addKnob (int i, const juce::String& name, const juce::String& id)
{
    knobs[(size_t)i] = std::make_unique<VoidKnob>();
    labels[(size_t)i] = std::make_unique<juce::Label>();
    labels[(size_t)i]->setText (name, juce::dontSendNotification);
    labels[(size_t)i]->setJustificationType (juce::Justification::centred);
    labels[(size_t)i]->setColour (juce::Label::textColourId, pale);
    labels[(size_t)i]->setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    addAndMakeVisible (*labels[(size_t)i]);
    knobs[(size_t)i]->setColour (juce::Slider::rotarySliderFillColourId, violet);
    knobs[(size_t)i]->setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff49305f));
    knobs[(size_t)i]->setColour (juce::Slider::thumbColourId, pale);
    knobs[(size_t)i]->setColour (juce::Slider::textBoxTextColourId, pale);
    knobs[(size_t)i]->setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xdd170d25));
    knobs[(size_t)i]->setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff593777));
    addAndMakeVisible (*knobs[(size_t)i]);
    attachments[(size_t)i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.parameters, id, *knobs[(size_t)i]);
}

void KassadinAudioProcessorEditor::VoidKnob::paint (juce::Graphics& g)
{
    Slider::paint (g);
}

void KassadinAudioProcessorEditor::Meter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff21132f));
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (juce::Colour (0xff563477));
    g.drawRoundedRectangle (r, 7.0f, 1.0f);
    auto bar = r.reduced (4.0f);
    bar.removeFromTop (20.0f);
    g.setColour (juce::Colour (0xff342044));
    g.fillRoundedRectangle (bar, 4.0f);
    bar.setWidth (bar.getWidth() * juce::jlimit (0.0f, 1.0f, readValue()));
    g.setColour (juce::Colour (0xffa855f7));
    g.fillRoundedRectangle (bar, 4.0f);
    g.setColour (pale);
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    g.drawText (title, getLocalBounds().removeFromTop (20), juce::Justification::centred);
}

void KassadinAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    auto bounds = getLocalBounds().toFloat();
    juce::ColourGradient gradient (juce::Colour (0xff28103f), 0, 0,
                                   juce::Colour (0xff08040e), (float)getWidth(), (float)getHeight(), false);
    g.setGradientFill (gradient);
    g.fillRect (bounds);
    // Abstract void vortex artwork, drawn procedurally so the plugin is self-contained.
    juce::Point<float> centre (getWidth() * 0.78f, getHeight() * 0.47f);
    for (int i = 0; i < 13; ++i)
    {
        const float radius = 35.0f + i * 19.0f;
        g.setColour (violet.withAlpha (0.035f + 0.012f * (float)(i % 3)));
        g.drawEllipse (centre.x - radius, centre.y - radius * 0.72f, radius * 2.0f, radius * 1.44f, 2.0f);
    }
    for (int i = 0; i < 24; ++i)
    {
        const float x = (float)((i * 83) % getWidth());
        const float y = (float)((i * 47 + 19) % getHeight());
        g.setColour (pale.withAlpha (0.12f));
        g.fillEllipse (x, y, 2.0f, 2.0f);
    }
    g.setColour (juce::Colour (0x99080012));
    g.fillRoundedRectangle (18.0f, 105.0f, (float)getWidth() - 36.0f, 430.0f, 18.0f);
    g.setColour (juce::Colour (0xff593777));
    g.drawRoundedRectangle (18.0f, 105.0f, (float)getWidth() - 36.0f, 430.0f, 18.0f, 1.0f);
}

void KassadinAudioProcessorEditor::resized()
{
    brand.setBounds (0, 10, getWidth(), 42);
    subtitle.setBounds (0, 51, getWidth(), 24);
    const int left = 38, top = 120, gapX = 12, cellW = (getWidth() - 2 * left - 2 * gapX) / 3;
    const int cellH = 112;
    for (int i = 0; i < 9; ++i)
    {
        const int row = i / 3, col = i % 3;
        const int x = left + col * (cellW + gapX);
        const int y = top + row * cellH;
        labels[(size_t)i]->setBounds (x, y, cellW, 20);
        knobs[(size_t)i]->setBounds (x + (cellW - 104) / 2, y + 18, 104, 91);
    }
    inputMeter.setBounds (getWidth() - 190, 545, 74, 34);
    activationMeter.setBounds (getWidth() - 104, 545, 86, 34);
}

void KassadinAudioProcessorEditor::timerCallback()
{
    inputMeter.repaint();
    activationMeter.repaint();
}

#pragma once
#include "Plugin.h"

class TunezKnob : public juce::Slider
{
public:
    TunezKnob (juce::String name, juce::String detail, juce::Colour colour);
    void paint (juce::Graphics&) override;
private:
    juce::String title, description;
    juce::Colour accent;
};

class RandomButton : public juce::Button
{
public:
    RandomButton() : Button ("Randomize") {}
    void paintButton (juce::Graphics&, bool, bool) override;
};

class TunezEditor : public juce::AudioProcessorEditor
{
public:
    explicit TunezEditor (TunezProcessor&);
    ~TunezEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    TunezProcessor& proc;
    std::array<std::unique_ptr<TunezKnob>, 4> knobs;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 4> attachments;
    RandomButton randomButton;
};

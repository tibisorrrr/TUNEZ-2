#pragma once
#include "Dsp.h"
#include <atomic>
#include <memory>

class TunezProcessor : public juce::AudioProcessor
{
public:
    TunezProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Tunez 2"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    void randomize();

    static constexpr std::array<const char*, 4> macroIds { "pulse", "time", "space", "motion" };
    juce::AudioProcessorValueTreeState state;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void setNormalized (const char*, float);
    tunez::Engine engine;
    std::array<std::atomic<float>*, 4> macros {};
    std::array<std::atomic<float>*, 4> modes {};
    int maxBlock = 1;
    juce::Random random;
};

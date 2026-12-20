#include "Plugin.h"
#include "Editor.h"

namespace
{
constexpr std::array<const char*, 4> modeIds { "pulseMode", "timeMode", "spaceMode", "motionMode" };
}

juce::AudioProcessorValueTreeState::ParameterLayout TunezProcessor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout p;
    const char* names[] = { "Pulse", "Time", "Space", "Motion" };
    const float defaults[] = { 0.25f, 0.0f, 0.22f, 0.12f };
    for (int i = 0; i < 4; ++i)
        p.add (std::make_unique<AudioParameterFloat> (ParameterID { macroIds[(size_t) i], 1 },
            names[i], NormalisableRange<float> (0.0f, 1.0f), defaults[i]));
    const StringArray choices[] = {
        { "Sixteenth", "Eighth", "Quarter", "Half" },
        { "Half speed", "Three-quarter speed", "One and a half", "Double speed" },
        { "Echo", "Room", "Shimmer eighth", "Shimmer quarter" },
        { "Fast", "Medium", "Slow", "Very slow" }
    };
    const char* modeNames[] = { "Pulse Division", "Time Ratio", "Space Type", "Motion Rate" };
    for (int i = 0; i < 4; ++i)
        p.add (std::make_unique<AudioParameterChoice> (ParameterID { modeIds[(size_t) i], 1 },
            modeNames[i], choices[i], i == 0 ? 1 : 0));
    return p;
}

TunezProcessor::TunezProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "TunezState", layout())
{
    for (size_t i = 0; i < 4; ++i)
    {
        macros[i] = state.getRawParameterValue (macroIds[i]);
        modes[i] = state.getRawParameterValue (modeIds[i]);
    }
}

bool TunezProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void TunezProcessor::prepareToPlay (double sr, int block)
{
    maxBlock = juce::jmax (1, block);
    engine.prepare (sr, maxBlock);
}

void TunezProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    double bpm = 120.0, ppq = 0.0;
    bool sync = false;
    if (auto* playHead = getPlayHead())
        if (auto pos = playHead->getPosition())
        {
            if (auto v = pos->getBpm()) bpm = *v;
            if (auto v = pos->getPpqPosition()) { ppq = *v; sync = pos->getIsPlaying(); }
        }
    std::array<float, 4> values;
    for (size_t i = 0; i < 4; ++i) values[i] = macros[i]->load();
    const int pm = juce::jlimit (0, 3, (int) modes[0]->load());
    const int tm = juce::jlimit (0, 3, (int) modes[1]->load());
    const int sm = juce::jlimit (0, 3, (int) modes[2]->load());
    const int mm = juce::jlimit (0, 3, (int) modes[3]->load());
    for (int offset = 0; offset < b.getNumSamples(); offset += maxBlock)
    {
        const int n = juce::jmin (maxBlock, b.getNumSamples() - offset);
        float* channels[] = { b.getWritePointer (0, offset), b.getWritePointer (1, offset) };
        juce::AudioBuffer<float> view (channels, 2, n);
        const double q = ppq + (double) offset * bpm / (60.0 * getSampleRate());
        engine.process (view, bpm, q, sync, values, pm, tm, sm, mm);
    }
}

void TunezProcessor::setNormalized (const char* id, float value)
{
    if (auto* p = state.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (value);
        p->endChangeGesture();
    }
}

void TunezProcessor::randomize()
{
    for (size_t i = 0; i < 4; ++i)
    {
        setNormalized (macroIds[i], 0.18f + 0.65f * random.nextFloat());
        setNormalized (modeIds[i], (float) random.nextInt (4) / 3.0f);
    }
}

void TunezProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = state.copyState().createXml()) copyXmlToBinary (*xml, dest);
}
void TunezProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}
juce::AudioProcessorEditor* TunezProcessor::createEditor() { return new TunezEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TunezProcessor(); }

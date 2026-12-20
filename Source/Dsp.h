#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <cmath>
#include <vector>

namespace tunez
{
constexpr float pi = juce::MathConstants<float>::pi;
constexpr float tau = 2.0f * pi;

struct Delay
{
    std::vector<float> data;
    int write = 0, mask = 0;
    void prepare (int samples)
    {
        int size = 1;
        while (size < samples + 4) size <<= 1;
        data.assign ((size_t) size, 0.0f);
        mask = size - 1;
        write = 0;
    }
    float read (float delay) const
    {
        const float pos = (float) write - delay;
        const int i = (int) std::floor (pos);
        const float f = pos - (float) i;
        const float a = data[(size_t) (i & mask)];
        return a + f * (data[(size_t) ((i + 1) & mask)] - a);
    }
    void push (float x)
    {
        data[(size_t) write] = x;
        write = (write + 1) & mask;
    }
};

inline float wrap (float x) { return x - std::floor (x); }

// Two windowed read heads keep the delay continuous at each wrap.
inline float pitchRead (const Delay& d, float phase, float window)
{
    const float other = wrap (phase + 0.5f);
    const float w = 0.5f - 0.5f * std::cos (tau * phase);
    return w * d.read (8.0f + phase * window)
         + (1.0f - w) * d.read (8.0f + other * window);
}

class Engine
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        sr = juce::jmax (8000.0, sampleRate);
        for (auto& d : time) d.prepare ((int) (sr * 2.2));
        for (auto& d : space) d.prepare ((int) (sr * 2.2));
        for (auto& d : motion) d.prepare ((int) (sr * 0.06));
        for (auto& s : smooth)
        {
            s.reset (sr, 0.035);
            s.setCurrentAndTargetValue (0.0f);
        }
        delaySm.reset (sr, 0.08);
        delaySm.setCurrentAndTargetValue ((float) (sr * 0.25));
        spaceColor.reset (sr, 0.04);
        shimmerMix.reset (sr, 0.04);
        spaceColor.setCurrentAndTargetValue (0.0f);
        shimmerMix.setCurrentAndTargetValue (0.0f);
        fastCoeff = 1.0f - std::exp (-1.0f / (float) (sr * 0.004));
        pulseGain = 1.0f;
        motionDelayL = motionDelayR = (float) (sr * 0.012);
        panSm = 0.0f;
        reverbTail = 0;
        reverb.setSampleRate (sr);
        wet.setSize (2, juce::jmax (1, maxBlock));
        reverb.reset();
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.72f;
        rp.damping = 0.55f;
        rp.wetLevel = 1.0f;
        rp.dryLevel = 0.0f;
        rp.width = 0.85f;
        reverb.setParameters (rp);
        pulsePhase = timePhase = motionPhase = shimmerPhase = motionReadPhase = 0.0f;
    }

    void process (juce::AudioBuffer<float>& b, double bpm, double ppq, bool sync,
                  const std::array<float, 4>& macros, int pulseMode, int timeMode,
                  int spaceMode, int motionMode)
    {
        const int n = b.getNumSamples();
        if (b.getNumChannels() < 2 || n == 0) return;
        auto* l = b.getWritePointer (0);
        auto* r = b.getWritePointer (1);
        auto* wetL = wet.getWritePointer (0);
        auto* wetR = wet.getWritePointer (1);
        bool roomActive = false;
        for (size_t k = 0; k < smooth.size(); ++k) smooth[k].setTargetValue (macros[k]);
        const double beat = 60.0 / juce::jlimit (30.0, 400.0, bpm);
        constexpr float divisions[] = { 0.25f, 0.5f, 1.0f, 2.0f };
        const float pulseBeats = divisions[pulseMode % 4];
        const float motionBeats = divisions[motionMode % 4] * 2.0f;
        const float pulseInc = (float) (1.0 / (sr * beat * pulseBeats));
        const float motionInc = (float) (1.0 / (sr * beat * motionBeats));
        const float window = juce::jlimit (256.0f, (float) (sr * 2.0), (float) (sr * beat * 0.75));
        constexpr float ratios[] = { 0.5f, 0.75f, 1.5f, 2.0f };
        const float timeInc = (1.0f - ratios[timeMode % 4]) / window;
        constexpr float echoBeats[] = { 0.5f, 1.0f, 0.5f, 1.0f };
        const float delaySamples = juce::jlimit (2.0f, (float) (sr * 2.0), (float) (sr * beat * echoBeats[spaceMode % 4]));
        delaySm.setTargetValue (delaySamples);
        spaceColor.setTargetValue (spaceMode == 0 ? 0.0f : 1.0f);
        shimmerMix.setTargetValue (spaceMode >= 2 ? 1.0f : 0.0f);
        if (sync)
        {
            pulsePhase = wrap ((float) std::fmod (ppq / pulseBeats, 1.0));
            motionReadPhase = wrap ((float) std::fmod (ppq / motionBeats, 1.0));
        }
        for (int i = 0; i < n; ++i)
        {
            const float pulse = smooth[0].getNextValue();
            const float timeMix = smooth[1].getNextValue();
            const float room = smooth[2].getNextValue();
            float left = l[i], right = r[i];

            const float wave = pulse > 0.0001f ? 0.5f - 0.5f * std::cos (tau * pulsePhase) : 1.0f;
            float env = wave;
            if (pulseMode == 0)
                env = wave * wave;
            else if (pulseMode == 2)
            {
                const float t = pulsePhase < 0.72f ? pulsePhase / 0.72f : (1.0f - pulsePhase) / 0.28f;
                env = 0.5f - 0.5f * std::cos (juce::jlimit (0.0f, 1.0f, t) * pi);
            }
            else if (pulseMode == 3)
                env = std::sqrt (juce::jmax (0.0f, wave));
            const float gain = 1.0f - pulse * (1.0f - env);
            pulseGain += fastCoeff * (gain - pulseGain);
            left *= pulseGain;
            right *= pulseGain;

            const float tl = timeMix > 0.0001f ? pitchRead (time[0], timePhase, window) : left;
            const float tr = timeMix > 0.0001f ? pitchRead (time[1], timePhase, window) : right;
            time[0].push (left);
            time[1].push (right);
            left += timeMix * (tl - left);
            right += timeMix * (tr - right);

            const float tap = delaySm.getNextValue();
            const float dl = space[0].read (tap);
            const float dr = space[1].read (tap);
            float feedL = dr, feedR = dl;
            const float shimmer = shimmerMix.getNextValue();
            const float color = spaceColor.getNextValue();
            if (shimmer > 0.0001f && room > 0.0001f)
            {
                const float shL = pitchRead (space[0], shimmerPhase, window * 0.25f);
                const float shR = pitchRead (space[1], shimmerPhase, window * 0.25f);
                feedL = dr + 0.35f * shimmer * (shR - dr);
                feedR = dl + 0.35f * shimmer * (shL - dl);
            }
            space[0].push (left + 0.42f * feedL);
            space[1].push (right + 0.42f * feedR);
            const float headroom = 1.0f / (1.0f + 0.45f * room);
            l[i] = (left + room * (0.55f - 0.25f * color) * dl) * headroom;
            r[i] = (right + room * (0.55f - 0.25f * color) * dr) * headroom;
            wetL[i] = left * room * (0.12f + 0.20f * color) * headroom;
            wetR[i] = right * room * (0.12f + 0.20f * color) * headroom;
            roomActive = roomActive || room > 0.0001f;

            pulsePhase = wrap (pulsePhase + pulseInc);
            timePhase = wrap (timePhase + timeInc);
            shimmerPhase = wrap (shimmerPhase - 1.0f / (window * 0.25f));
        }
        if (roomActive) reverbTail = (int) (sr * 6.0);
        if (reverbTail > 0)
        {
            reverb.processStereo (wetL, wetR, n);
            reverbTail -= n;
        }
        else
        {
            juce::FloatVectorOperations::clear (wetL, n);
            juce::FloatVectorOperations::clear (wetR, n);
        }
        for (int i = 0; i < n; ++i)
        {
            const float amount = smooth[3].getNextValue();
            const float wob = amount > 0.0001f ? std::sin (tau * motionReadPhase) : 0.0f;
            motionDelayL += fastCoeff * ((float) sr * (0.012f + 0.007f * wob) - motionDelayL);
            motionDelayR += fastCoeff * ((float) sr * (0.012f - 0.007f * wob) - motionDelayR);
            const float ml = amount > 0.0001f ? motion[0].read (motionDelayL) : l[i] + wetL[i];
            const float mr = amount > 0.0001f ? motion[1].read (motionDelayR) : r[i] + wetR[i];
            const float left = l[i] + wetL[i], right = r[i] + wetR[i];
            motion[0].push (left);
            motion[1].push (right);
            panSm += fastCoeff * (amount * 0.35f * wob - panSm);
            l[i] = (left + amount * 0.45f * (ml - left)) * (1.0f - juce::jmax (0.0f, panSm));
            r[i] = (right + amount * 0.45f * (mr - right)) * (1.0f + juce::jmin (0.0f, panSm));
            motionReadPhase = wrap (motionReadPhase + motionInc);
        }
    }

private:
    double sr = 44100.0;
    std::array<Delay, 2> time, space, motion;
    std::array<juce::SmoothedValue<float>, 4> smooth;
    juce::SmoothedValue<float> delaySm;
    juce::SmoothedValue<float> spaceColor, shimmerMix;
    juce::Reverb reverb;
    juce::AudioBuffer<float> wet;
    float fastCoeff = 0.01f, pulseGain = 1.0f, panSm = 0.0f;
    float motionDelayL = 0.0f, motionDelayR = 0.0f;
    int reverbTail = 0;
    float pulsePhase = 0, timePhase = 0, motionPhase = 0, shimmerPhase = 0, motionReadPhase = 0;
};
}

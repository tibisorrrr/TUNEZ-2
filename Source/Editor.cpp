#include "Editor.h"

namespace
{
const juce::Colour ink (0xff202842), paper (0xffffe8b6), cream (0xfffff3d4);
const juce::Colour teal (0xff51c7ba), coral (0xfff47d68), gold (0xfff2bd52), blue (0xff80addd);

void drawText (juce::Graphics& g, const juce::String& s, float size, juce::Colour colour,
               juce::Rectangle<float> area, juce::Justification align = juce::Justification::centred)
{
    g.setColour (colour);
    g.setFont (juce::Font (juce::FontOptions (size, juce::Font::bold)));
    g.drawText (s, area, align, false);
}
void star (juce::Graphics& g, float x, float y, float radius, juce::Colour colour)
{
    juce::Path p;
    for (int i = 0; i < 8; ++i)
    {
        const float a = -juce::MathConstants<float>::halfPi + (float) i * juce::MathConstants<float>::pi / 4.0f;
        const float r = i % 2 == 0 ? radius : radius * 0.32f;
        const float px = x + std::cos (a) * r, py = y + std::sin (a) * r;
        if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
    }
    p.closeSubPath();
    g.setColour (colour);
    g.fillPath (p);
}
void disc (juce::Graphics& g, float x, float y, float r, juce::Colour colour)
{
    g.setColour (colour);
    g.fillEllipse (x-r, y-r, 2*r, 2*r);
}
}

TunezKnob::TunezKnob (juce::String n, juce::String d, juce::Colour c)
    : title (std::move (n)), description (std::move (d)), accent (c)
{
    setSliderStyle (RotaryHorizontalVerticalDrag);
    setTextBoxStyle (NoTextBox, false, 0, 0);
    setName (title);
    setTooltip (title + " - " + description);
}

void TunezKnob::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth()/180.0f, (float) getHeight()/224.0f));
    const float cx = 90, cy = 93;
    drawText (g, title, 21, ink, { 0, 0, 180, 27 });
    const float start = -2.35f, end = 2.35f;
    for (int i = 0; i <= 20; ++i)
    {
        const float a = start + (end-start) * (float) i / 20.0f;
        const float x = std::sin (a), y = -std::cos (a);
        g.setColour (ink);
        g.drawLine (cx+x*58, cy+y*58, cx+x*(i%5 == 0 ? 67 : 63), cy+y*(i%5 == 0 ? 67 : 63), 2.0f);
    }
    disc (g, cx, cy+4, 53, ink);
    disc (g, cx, cy, 51, ink);
    disc (g, cx, cy, 47, accent);
    disc (g, cx, cy, 39, ink);
    disc (g, cx, cy-2, 35, cream);
    const float a = start + (end-start) * (float) valueToProportionOfLength (getValue());
    g.setColour (ink);
    g.drawLine (cx+std::sin(a)*15, cy-2-std::cos(a)*15,
                cx+std::sin(a)*32, cy-2-std::cos(a)*32, 5.0f);
    disc (g, cx, cy-2, 4, accent);
    drawText (g, juce::String (juce::roundToInt (getValue()*100.0)) + "%", 17, ink, { 0, 159, 180, 24 });
    drawText (g, description, 13, ink, { 0, 187, 180, 28 });
}

void RandomButton::paintButton (juce::Graphics& g, bool, bool)
{
    const auto r = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (ink);
    g.fillRoundedRectangle (r.translated (0, 3), 13);
    g.setColour (coral);
    g.fillRoundedRectangle (r.reduced (1), 13);
    g.setColour (ink);
    g.drawRoundedRectangle (r.reduced (1), 13, 2.5f);
    drawText (g, "RANDOMIZE", (float) getHeight() * 0.42f, ink, r);
}

TunezEditor::TunezEditor (TunezProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    const char* names[] = { "PULSE", "TIME", "SPACE", "MOTION" };
    const char* details[] = { "Volume shape", "Halftime / pitch", "Echo / room", "Stereo movement" };
    const juce::Colour colours[] = { teal, gold, coral, blue };
    for (size_t i = 0; i < 4; ++i)
    {
        knobs[i] = std::make_unique<TunezKnob> (names[i], details[i], colours[i]);
        addAndMakeVisible (*knobs[i]);
        attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
            (proc.state, TunezProcessor::macroIds[i], *knobs[i]);
    }
    addAndMakeVisible (randomButton);
    randomButton.onClick = [this] { proc.randomize(); };
    setResizable (true, true);
    setResizeLimits (528, 324, 1500, 920);
    setSize (880, 540);
}

void TunezEditor::resized()
{
    auto place = [this] (juce::Component& c, int x, int y, int w, int h)
    {
        const float sx = (float) getWidth()/880.0f, sy = (float) getHeight()/540.0f;
        c.setBounds (juce::roundToInt(x*sx), juce::roundToInt(y*sy),
                     juce::roundToInt(w*sx), juce::roundToInt(h*sy));
    };
    for (int i = 0; i < 4; ++i) place (*knobs[(size_t) i], 55 + i*195, 205, 180, 224);
    place (randomButton, 320, 455, 240, 56);
}

void TunezEditor::paint (juce::Graphics& g)
{
    g.fillAll (ink);
    g.addTransform (juce::AffineTransform::scale ((float) getWidth()/880.0f, (float) getHeight()/540.0f));
    g.setColour (paper);
    g.fillRoundedRectangle (8, 8, 864, 524, 20);
    g.setColour (ink);
    g.drawRoundedRectangle (15, 15, 850, 510, 15, 2);
    g.setColour (teal);
    g.fillRoundedRectangle (26, 26, 828, 160, 12);
    g.setColour (ink);
    g.drawRoundedRectangle (26, 26, 828, 160, 12, 3);
    drawText (g, "TUNEZ 2", 68, ink, { 53, 38, 390, 85 }, juce::Justification::centredLeft);
    drawText (g, "TIME & SPACE EFFECTS", 18, ink, { 58, 123, 350, 29 }, juce::Justification::centredLeft);
    star (g, 464, 58, 16, cream);
    star (g, 490, 137, 11, gold);
    star (g, 777, 60, 16, cream);
    star (g, 797, 146, 10, gold);

    // Original illustrated record with a tilted ring and a friendly face.
    disc (g, 645, 109, 66, ink);
    disc (g, 645, 105, 61, coral);
    for (int i = 0; i < 3; ++i)
    {
        g.setColour (ink.withAlpha (0.55f));
        const float r = 51.0f - 6.0f*i;
        g.drawEllipse (645-r, 105-r, r*2, r*2, 1.5f);
    }
    disc (g, 645, 105, 29, gold);
    g.setColour (ink);
    g.drawEllipse (616, 76, 58, 58, 2);
    disc (g, 635, 100, 4, ink);
    disc (g, 654, 100, 4, ink);
    juce::Path smile;
    smile.startNewSubPath (635, 111);
    smile.quadraticTo (645, 123, 656, 110);
    g.strokePath (smile, juce::PathStrokeType (2.5f));
    g.setColour (ink);
    g.drawLine (34, 196, 846, 196, 2);
    for (int i = 0; i < 3; ++i)
        g.drawLine (250.0f+i*195.0f, 220, 250.0f+i*195.0f, 407, 1.5f);
    g.setColour (ink);
    g.drawLine (34, 438, 846, 438, 2);
    drawText (g, "STEREO FX", 14, ink, { 42, 460, 160, 35 }, juce::Justification::centredLeft);
    drawText (g, "TEMPO SYNC", 14, ink, { 677, 460, 160, 35 }, juce::Justification::centredRight);
}

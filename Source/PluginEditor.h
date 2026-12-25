#pragma once

#include "PluginProcessor.h"
#include "UserPresets.h"

// The face of The Bricklayer: a building-trade poster from the 1940s, printed in ink and brick red on paper. The peaks run
// along the bottom and the wall stands on the ceiling line; bricks light up where a peak has hit them. All drawn in code.
namespace brick
{
struct Fonts
{
    juce::Typeface::Ptr title, caps, label;
    Fonts();
    static juce::Font of (const juce::Typeface::Ptr& t, float h) { return juce::Font (juce::FontOptions (t).withHeight (h)); }
};

struct Look final : public juce::LookAndFeel_V4
{
    explicit Look (const Fonts&);
    juce::Font getComboBoxFont (juce::ComboBox&) override               { return Fonts::of (fonts.label, 16.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override      { return Fonts::of (fonts.label, 16.0f); }
    juce::Font getPopupMenuFont() override                              { return Fonts::of (fonts.label, 17.0f); }
    const Fonts& fonts;
};

class Knob final : public juce::Slider
{
public:
    Knob (const juce::String& name, const juce::String& help, float diameter, juce::Colour letters, const Fonts&);
    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override;
    void mouseEnter (const juce::MouseEvent& e) override { over = true;  repaint(); juce::Slider::mouseEnter (e); }
    void mouseExit (const juce::MouseEvent& e) override  { over = false; repaint(); juce::Slider::mouseExit (e); }
    void placeAt (float cx, float cy);
private:
    juce::Point<float> centre() const { return { (float) getWidth() * 0.5f, d * 0.5f + 14.0f }; }
    const float d;
    const juce::Colour letters;
    const Fonts& fonts;
    bool over = false;
};

// A lamp with words beside it, or a card with a tool on it (character).
class Push final : public juce::Button
{
public:
    Push (const juce::String& text, const juce::String& help, const Fonts&, int tool = -1, const juce::String& line = {});
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    const int tool;
    const juce::String line;
    const Fonts& fonts;
};

// The wall, the peaks running at it, and what the foreman says.
class WallView final : public juce::Component, public juce::SettableTooltipClient
{
public:
    WallView (BricklayerProcessor&, const Fonts&);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override { processor.resetHighest = true; }
    void tick();
    juce::String message (bool& warn) const;
private:
    BricklayerProcessor& processor;
    const Fonts& fonts;
    float shownCut = 0.0f;
};
}

class BricklayerEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BricklayerEditor (BricklayerProcessor&);
    ~BricklayerEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();                      // the buttons follow the parameters
    static constexpr int baseW = 900, baseH = 560;

private:
    void timerCallback() override { refresh(); view.tick(); }
    float get (const char* id) const { return processor.apvts.getRawParameterValue (id)->load(); }
    void tap (const char* id, float value);
    void paintBack (juce::Graphics&);

    struct Back final : juce::Component
    {
        BricklayerEditor* owner = nullptr;
        void paint (juce::Graphics& g) override { owner->paintBack (g); }
    };

    BricklayerProcessor& processor;
    brick::Fonts fonts;                  // before everything that draws with them
    brick::Look look { fonts };
    juce::Component content;             // laid out at baseW x baseH and scaled to the window
    Back back;
    juce::Path emblem;
    std::unique_ptr<ufx::PresetBar> presets;
    brick::Knob input, ceiling, release;
    brick::WallView view;
    juce::OwnedArray<brick::Push> characters;
    brick::Push on, truePeak, link, autoRelease, match, rest;
    juce::TooltipWindow tips { this, 600 };

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::vector<std::unique_ptr<SA>> attachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BricklayerEditor)
};

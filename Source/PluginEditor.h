#pragma once

#include "PluginProcessor.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

// Draws the rusted-brass/art-nouveau knob and slider-thumb artwork in place
// of the default LookAndFeel_V4 controls, so the generated images sit
// directly over the STAMMER panel's knob holes and slider wells.
class SteampunkLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SteampunkLookAndFeel();

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float sliderPosProportional,
                           float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider) override;

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                           float minSliderPos, float maxSliderPos, juce::Slider::SliderStyle style,
                           juce::Slider& slider) override;

    int getSliderThumbRadius(juce::Slider& slider) override;

    void drawLabel(juce::Graphics& g, juce::Label& label) override;

    // The labels' lettering face (matching the STAMMER plaque), sized so its
    // capitals are capHeight pixels tall.
    juce::Font engravedFont(float capHeight) const;

private:
    juce::Image knobImage, thumbImage, plateImage, wornInk;
    juce::Typeface::Ptr letteringTypeface;
    float capHeightRatio = 0.7f;
};

class ReverseModeCAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit ReverseModeCAudioProcessorEditor(ReverseModeCAudioProcessor&);
    ~ReverseModeCAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    ReverseModeCAudioProcessor& processor;
    SteampunkLookAndFeel lookAndFeel;
    juce::Image backgroundImage;

    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    struct VerticalSlider
    {
        juce::Slider slider { juce::Slider::LinearVertical, juce::Slider::NoTextBox };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    // The panel has 5 round knob holes; these are the plugin's 5 real
    // parameters best suited to a rotary control (the other two continuous
    // parameters, Mix and Balance, are skinned as the panel's 2 vertical
    // sliders instead).
    Knob feedbackKnob, filterKnob, modDepthKnob, modRateKnob, bufferLengthKnob;

    // The panel's 2 vertical slider wells.
    VerticalSlider mixSlider, balanceSlider;

    // Mod Sync and Bypass are plain boolean toggles with no dedicated art in
    // the reference panel (it has holes only for 5 knobs + 2 sliders), so
    // they stay as ordinary toggle buttons below the panel artwork.
    juce::ToggleButton modSyncButton { "Mod Sync" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> modSyncAttachment;

    juce::ToggleButton bypassButton { "Bypass" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ReverseModeCAudioProcessorEditor)
};

#include "PluginEditor.h"
#include "Parameters.h"

#include <BinaryData.h>

SteampunkLookAndFeel::SteampunkLookAndFeel()
{
    knobImage = juce::ImageCache::getFromMemory(BinaryData::knob_png, BinaryData::knob_pngSize);
    thumbImage = juce::ImageCache::getFromMemory(BinaryData::slider_thumb_png, BinaryData::slider_thumb_pngSize);
}

void SteampunkLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPosProportional, float rotaryStartAngle,
                                             float rotaryEndAngle, juce::Slider&)
{
    if (knobImage.isNull())
        return;

    auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat();
    auto diameter = juce::jmin(bounds.getWidth(), bounds.getHeight());
    auto imageBounds = juce::Rectangle<float>(diameter, diameter).withCentre(bounds.getCentre());
    auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    g.saveState();
    g.addTransform(juce::AffineTransform::rotation(angle, imageBounds.getCentreX(), imageBounds.getCentreY()));
    g.drawImage(knobImage, imageBounds, juce::RectanglePlacement::centred);
    g.restoreState();
}

void SteampunkLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                             float, float, juce::Slider::SliderStyle, juce::Slider&)
{
    // The track and tick marks are already painted into the panel background;
    // only the moving thumb needs drawing here.
    if (thumbImage.isNull())
        return;

    auto thumbWidth = (float) width;
    auto thumbHeight = thumbWidth * ((float) thumbImage.getHeight() / (float) thumbImage.getWidth());
    auto thumbBounds = juce::Rectangle<float>(thumbWidth, thumbHeight)
                           .withCentre({ (float) x + (float) width * 0.5f, sliderPos });
    juce::ignoreUnused(y, height);
    g.drawImage(thumbImage, thumbBounds, juce::RectanglePlacement::centred);
}

namespace
{
// Layout is expressed in panel pixels at half the reference artwork's native
// resolution (1376x768 -> 688x384), measured from Resources/Images/background.jpg.
constexpr int panelWidth = 688;
constexpr int panelHeight = 384;
constexpr int toggleStripHeight = 36;

constexpr int knobDiameter = 62;
constexpr int knobCentreY = 260;
constexpr int knobCentresX[] = { 165, 262, 357, 452, 547 };

constexpr int sliderWellWidth = 30;
constexpr int sliderWellTop = 87;
constexpr int sliderWellBottom = 277;
constexpr int leftSliderCentreX = 86;
constexpr int rightSliderCentreX = 602;

juce::Rectangle<int> knobBounds(int centreX)
{
    return juce::Rectangle<int>(knobDiameter, knobDiameter).withCentre({ centreX, knobCentreY });
}

juce::Rectangle<int> sliderWellBounds(int centreX)
{
    return juce::Rectangle<int>(sliderWellWidth, sliderWellBottom - sliderWellTop)
        .withCentre({ centreX, (sliderWellTop + sliderWellBottom) / 2 });
}

void setUpLabel(juce::Label& label, const juce::String& text)
{
    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, juce::Colour(0xffd9c38a));
    label.setFont(juce::FontOptions(11.0f, juce::Font::bold));
}
}

ReverseModeCAudioProcessorEditor::ReverseModeCAudioProcessorEditor(ReverseModeCAudioProcessor& processorToEdit)
    : AudioProcessorEditor(&processorToEdit), processor(processorToEdit)
{
    backgroundImage = juce::ImageCache::getFromMemory(BinaryData::background_jpg, BinaryData::background_jpgSize);

    setLookAndFeel(&lookAndFeel);

    auto setUpKnob = [this](Knob& k, const juce::String& paramID, const juce::String& labelText)
    {
        addAndMakeVisible(k.slider);
        setUpLabel(k.label, labelText);
        addAndMakeVisible(k.label);
        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.apvts, paramID, k.slider);
    };

    setUpKnob(feedbackKnob, ReverseModeC::ParamIDs::feedback, "Feedback");
    setUpKnob(filterKnob, ReverseModeC::ParamIDs::filter, "Filter");
    setUpKnob(modDepthKnob, ReverseModeC::ParamIDs::modDepth, "Mod Depth");
    setUpKnob(modRateKnob, ReverseModeC::ParamIDs::modRate, "Mod Rate");
    setUpKnob(bufferLengthKnob, ReverseModeC::ParamIDs::bufferLength, "Buffer Length");

    auto setUpVerticalSlider = [this](VerticalSlider& s, const juce::String& paramID, const juce::String& labelText)
    {
        addAndMakeVisible(s.slider);
        setUpLabel(s.label, labelText);
        addAndMakeVisible(s.label);
        s.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.apvts, paramID, s.slider);
    };

    setUpVerticalSlider(mixSlider, ReverseModeC::ParamIDs::mix, "Mix");
    setUpVerticalSlider(balanceSlider, ReverseModeC::ParamIDs::balance, "Balance");

    addAndMakeVisible(modSyncButton);
    modSyncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.apvts, ReverseModeC::ParamIDs::modSync, modSyncButton);

    addAndMakeVisible(bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.apvts, ReverseModeC::ParamIDs::bypass, bypassButton);

    setResizable(false, false);
    setSize(panelWidth, panelHeight + toggleStripHeight);
}

ReverseModeCAudioProcessorEditor::~ReverseModeCAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void ReverseModeCAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1c1812));

    if (! backgroundImage.isNull())
        g.drawImage(backgroundImage, juce::Rectangle<int>(0, 0, panelWidth, panelHeight).toFloat(),
                    juce::RectanglePlacement::fillDestination);
}

void ReverseModeCAudioProcessorEditor::resized()
{
    Knob* knobs[] = { &feedbackKnob, &filterKnob, &modDepthKnob, &modRateKnob, &bufferLengthKnob };
    for (size_t i = 0; i < std::size(knobs); ++i)
    {
        auto bounds = knobBounds(knobCentresX[i]);
        knobs[i]->slider.setBounds(bounds);
        knobs[i]->label.setBounds(bounds.getX() - 14, bounds.getBottom() + 2, bounds.getWidth() + 28, 16);
    }

    auto leftBounds = sliderWellBounds(leftSliderCentreX);
    mixSlider.slider.setBounds(leftBounds);
    mixSlider.label.setBounds(leftBounds.getX() - 20, leftBounds.getBottom() + 2, leftBounds.getWidth() + 40, 16);

    auto rightBounds = sliderWellBounds(rightSliderCentreX);
    balanceSlider.slider.setBounds(rightBounds);
    balanceSlider.label.setBounds(rightBounds.getX() - 20, rightBounds.getBottom() + 2, rightBounds.getWidth() + 40,
                                   16);

    auto toggleRow = getLocalBounds().removeFromBottom(toggleStripHeight).reduced(16, 6);
    modSyncButton.setBounds(toggleRow.removeFromLeft(toggleRow.getWidth() / 2));
    bypassButton.setBounds(toggleRow);
}

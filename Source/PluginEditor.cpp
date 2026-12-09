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

    // Full slot width; getSliderThumbRadius() insets travel by half this
    // height so the thumb's edges reach exactly the slot's top and bottom.
    auto thumbWidth = (float) width;
    auto thumbHeight = thumbWidth * ((float) thumbImage.getHeight() / (float) thumbImage.getWidth());
    auto thumbBounds = juce::Rectangle<float>(thumbWidth, thumbHeight)
                           .withCentre({ (float) x + (float) width * 0.5f, sliderPos });
    juce::ignoreUnused(y, height);
    g.drawImage(thumbImage, thumbBounds, juce::RectanglePlacement::stretchToFit);
}

int SteampunkLookAndFeel::getSliderThumbRadius(juce::Slider& slider)
{
    if (slider.isVertical() && thumbImage.isValid())
        return juce::roundToInt((float) slider.getWidth() * (float) thumbImage.getHeight()
                                / (float) thumbImage.getWidth() * 0.5f);

    return LookAndFeel_V4::getSliderThumbRadius(slider);
}

void SteampunkLookAndFeel::drawLabel(juce::Graphics& g, juce::Label& label)
{
    // A small nameplate in the style of the panel's own STAMMER plaque:
    // parchment face, brass rim, dark-brown serif lettering.
    const auto font = label.getFont();
    const auto text = label.getText();
    const auto plateWidth = juce::GlyphArrangement::getStringWidth(font, text) + 10.0f;
    const auto plate = label.getLocalBounds().toFloat()
                           .withSizeKeepingCentre(juce::jmin(plateWidth, (float) label.getWidth()),
                                                  (float) label.getHeight())
                           .reduced(0.5f);

    g.setColour(juce::Colour(0xffd0c4a0));
    g.fillRoundedRectangle(plate, 3.0f);
    g.setColour(juce::Colour(0xff8a6a3a));
    g.drawRoundedRectangle(plate, 3.0f, 1.0f);
    g.setColour(juce::Colour(0xff4d3f30));
    g.setFont(font);
    g.drawText(text, plate, juce::Justification::centred, false);
}

namespace
{
// All geometry below is in the background artwork's native pixels
// (Resources/Images/background.jpg, 1376x768), measured by sampling edge
// luminance across each recess, slot and name window; the editor draws the
// artwork at half size, so it is scaled by artToPanel at layout time.
constexpr int panelWidth = 688;
constexpr int panelHeight = 384;
constexpr int toggleStripHeight = 36;
constexpr float artToPanel = (float) panelWidth / 1376.0f;

// Inner diameter of the dark recess inside each riveted bezel. The outer two
// recesses sit higher than the inner three; centres are mirror-symmetric
// about the artwork's centre line.
constexpr float knobRecessDiameter = 94.0f;
const juce::Point<float> knobRecessCentres[] = { { 342.0f, 536.0f }, { 514.0f, 602.0f }, { 688.0f, 616.0f },
                                                 { 862.0f, 602.0f }, { 1034.0f, 536.0f } };

// The dark vertical slots between the tick-mark scales.
const juce::Rectangle<float> leftSlot { 143.0f, 163.0f, 54.0f, 392.0f };
const juce::Rectangle<float> rightSlot { 1181.0f, 163.0f, 53.0f, 392.0f };

// The empty oval windows above each slot, used as the sliders' nameplates.
const juce::Rectangle<float> leftNameWindow { 99.0f, 89.0f, 129.0f, 39.0f };
const juce::Rectangle<float> rightNameWindow { 1149.0f, 89.0f, 129.0f, 39.0f };

constexpr float knobPlateGap = 6.0f;
constexpr float knobPlateWidth = 160.0f;
constexpr float plateHeight = 28.0f;

juce::Rectangle<int> toPanel(juce::Rectangle<float> artRect)
{
    return (artRect * artToPanel).toNearestIntEdges();
}

void setUpLabel(juce::Label& label, const juce::String& text)
{
    label.setText(text, juce::dontSendNotification);
    label.setFont(juce::FontOptions(juce::Font::getDefaultSerifFontName(), 11.0f, juce::Font::bold));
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
        const auto centre = knobRecessCentres[i];
        const auto recess = juce::Rectangle<float>(knobRecessDiameter, knobRecessDiameter).withCentre(centre);
        knobs[i]->slider.setBounds(toPanel(recess));
        knobs[i]->label.setBounds(toPanel(juce::Rectangle<float>(knobPlateWidth, plateHeight)
                                              .withCentre({ centre.x, recess.getBottom() + knobPlateGap
                                                                          + plateHeight * 0.5f })));
    }

    mixSlider.slider.setBounds(toPanel(leftSlot));
    mixSlider.label.setBounds(toPanel(leftNameWindow.withSizeKeepingCentre(leftNameWindow.getWidth() - 8.0f,
                                                                           plateHeight)));

    balanceSlider.slider.setBounds(toPanel(rightSlot));
    balanceSlider.label.setBounds(toPanel(rightNameWindow.withSizeKeepingCentre(rightNameWindow.getWidth() - 8.0f,
                                                                                plateHeight)));

    auto toggleRow = getLocalBounds().removeFromBottom(toggleStripHeight).reduced(16, 6);
    modSyncButton.setBounds(toggleRow.removeFromLeft(toggleRow.getWidth() / 2));
    bypassButton.setBounds(toggleRow);
}

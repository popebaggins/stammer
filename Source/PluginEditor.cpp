#include "PluginEditor.h"
#include "Parameters.h"

#include <BinaryData.h>

SteampunkLookAndFeel::SteampunkLookAndFeel()
{
    knobImage = juce::ImageCache::getFromMemory(BinaryData::knob_png, BinaryData::knob_pngSize);
    thumbImage = juce::ImageCache::getFromMemory(BinaryData::slider_thumb_png, BinaryData::slider_thumb_pngSize);
    plateImage = juce::ImageCache::getFromMemory(BinaryData::label_plate_png, BinaryData::label_plate_pngSize);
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
    // A worn brass plate inlaid in one of the panel's carved label slots, with
    // the name engraved into it: a dark cut over a faint highlight on its lip.
    const auto plate = label.getLocalBounds().toFloat();
    const auto radius = plate.getHeight() * 0.5f;
    juce::Path shape;
    shape.addRoundedRectangle(plate, radius);

    g.saveState();
    g.reduceClipRegion(shape);
    g.drawImage(plateImage, plate, juce::RectanglePlacement::fillDestination);
    g.restoreState();

    // The slot's rim shades the plate's edge, so it reads as set into the panel.
    g.setColour(juce::Colours::black.withAlpha(0.6f));
    g.strokePath(shape, juce::PathStrokeType(1.5f));

    const auto textArea = plate.reduced(radius * 0.5f, 0.0f);
    g.setFont(label.getFont());
    g.setColour(juce::Colour(0x70f0d89a));
    g.drawFittedText(label.getText(), textArea.translated(0.0f, 1.0f).toNearestInt(),
                     juce::Justification::centred, 1, 0.8f);
    g.setColour(juce::Colour(0xff24170b));
    g.drawFittedText(label.getText(), textArea.toNearestInt(), juce::Justification::centred, 1, 0.8f);
}

namespace
{
// All geometry below is in the background artwork's native pixels
// (Resources/Images/background.jpg, 1376x768), measured by sampling edge
// luminance across each recess, slot and name window; the editor draws the
// artwork at 3/4 size (large enough for legible names in the small carved
// label slots), so it is scaled by artToPanel at layout time.
constexpr int panelWidth = 1032;
constexpr int panelHeight = 576;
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

// The carved pill-shaped label slots beneath each knob recess (inside their
// rims), one per entry in knobRecessCentres.
const juce::Rectangle<float> knobLabelSlots[] = { { 288.0f, 599.0f, 108.0f, 25.0f },
                                                  { 458.0f, 672.0f, 114.0f, 18.0f },
                                                  { 636.0f, 681.0f, 105.0f, 18.0f },
                                                  { 803.0f, 672.0f, 114.0f, 18.0f },
                                                  { 979.0f, 599.0f, 108.0f, 25.0f } };

constexpr float knobLabelFontHeight = 18.0f;
constexpr float sliderLabelFontHeight = 24.0f;

juce::Rectangle<int> toPanel(juce::Rectangle<float> artRect)
{
    return (artRect * artToPanel).toNearestIntEdges();
}

void setUpLabel(juce::Label& label, const juce::String& text, float artFontHeight)
{
    label.setText(text, juce::dontSendNotification);
    label.setFont(juce::FontOptions(juce::Font::getDefaultSerifFontName(), artFontHeight * artToPanel,
                                    juce::Font::bold));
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
        setUpLabel(k.label, labelText, knobLabelFontHeight);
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
        setUpLabel(s.label, labelText, sliderLabelFontHeight);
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
        const auto recess = juce::Rectangle<float>(knobRecessDiameter, knobRecessDiameter)
                                .withCentre(knobRecessCentres[i]);
        knobs[i]->slider.setBounds(toPanel(recess));
        knobs[i]->label.setBounds(toPanel(knobLabelSlots[i]));
    }

    mixSlider.slider.setBounds(toPanel(leftSlot));
    mixSlider.label.setBounds(toPanel(leftNameWindow));

    balanceSlider.slider.setBounds(toPanel(rightSlot));
    balanceSlider.label.setBounds(toPanel(rightNameWindow));

    auto toggleRow = getLocalBounds().removeFromBottom(toggleStripHeight).reduced(16, 6);
    modSyncButton.setBounds(toggleRow.removeFromLeft(toggleRow.getWidth() / 2));
    bypassButton.setBounds(toggleRow);
}

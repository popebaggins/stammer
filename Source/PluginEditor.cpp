#include "PluginEditor.h"
#include "Parameters.h"

#include <BinaryData.h>

namespace
{
// A tileable fill for engraved lettering: mostly solid dark ink, with soft
// rubbed-through patches and fine pitting, so the letters age like the panel.
juce::Image makeWornInk()
{
    constexpr int size = 128;
    juce::Random rng(0x5741);

    auto lattice = [&rng](int cells)
    {
        std::vector<float> values((size_t) (cells * cells));
        for (auto& v : values)
            v = rng.nextFloat();
        return values;
    };

    // Bilinear value noise that wraps, so the texture tiles seamlessly.
    auto noise = [](const std::vector<float>& values, int cells, float x, float y)
    {
        const auto x0 = (int) x, y0 = (int) y;
        const auto fx = x - (float) x0, fy = y - (float) y0;
        auto at = [&](int i, int j) { return values[(size_t) ((j % cells) * cells + (i % cells))]; };
        const auto top = at(x0, y0) + (at(x0 + 1, y0) - at(x0, y0)) * fx;
        const auto bottom = at(x0, y0 + 1) + (at(x0 + 1, y0 + 1) - at(x0, y0 + 1)) * fx;
        return top + (bottom - top) * fy;
    };

    const auto patches = lattice(8), grain = lattice(32);
    const juce::Colour ink(0xff24170b);
    juce::Image image(juce::Image::ARGB, size, size, true);

    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x)
        {
            const auto u = (float) x / (float) size, v = (float) y / (float) size;
            const auto n = 0.65f * noise(patches, 8, u * 8.0f, v * 8.0f) + 0.35f * noise(grain, 32, u * 32.0f, v * 32.0f);
            auto alpha = 1.0f - 0.55f * juce::jlimit(0.0f, 1.0f, (n - 0.55f) / 0.3f);

            if (rng.nextFloat() < 0.05f)
                alpha *= 0.35f;

            image.setPixelAt(x, y, ink.withAlpha(alpha));
        }

    return image;
}
}

SteampunkLookAndFeel::SteampunkLookAndFeel()
{
    knobImage = juce::ImageCache::getFromMemory(BinaryData::knob_png, BinaryData::knob_pngSize);
    thumbImage = juce::ImageCache::getFromMemory(BinaryData::slider_thumb_png, BinaryData::slider_thumb_pngSize);
    plateImage = juce::ImageCache::getFromMemory(BinaryData::label_plate_png, BinaryData::label_plate_pngSize);
    wornInk = makeWornInk();

    letteringTypeface = juce::Typeface::createSystemTypefaceFor(BinaryData::SmytheRegular_ttf,
                                                                 BinaryData::SmytheRegular_ttfSize);

    juce::GlyphArrangement capital;
    capital.addLineOfText(juce::Font(juce::FontOptions(letteringTypeface).withHeight(100.0f)), "H", 0.0f, 0.0f);
    juce::Path capitalOutline;
    capital.createPath(capitalOutline);
    capHeightRatio = capitalOutline.getBounds().getHeight() / 100.0f;
}

juce::Font SteampunkLookAndFeel::engravedFont(float capHeight) const
{
    return juce::Font(juce::FontOptions(letteringTypeface).withHeight(capHeight / capHeightRatio));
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
    // A worn brass plate seated in one of the panel's carved label slots, with
    // the name engraved in capitals like the STAMMER plaque's lettering.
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
    g.strokePath(shape, juce::PathStrokeType(1.0f));

    juce::GlyphArrangement glyphs;
    glyphs.addFittedText(label.getFont(), label.getText().toUpperCase(), plate.getX() + radius * 0.6f, plate.getY(),
                         plate.getWidth() - radius * 1.2f, plate.getHeight(), juce::Justification::centred, 1, 0.75f);
    juce::Path lettering;
    glyphs.createPath(lettering);
    // Centre the capitals themselves, not the font's ascent/descent box.
    lettering.applyTransform(juce::AffineTransform::translation(
        0.0f, plate.getCentreY() - lettering.getBounds().getCentreY()));

    // The engraving's lit lower lip, then the cut itself in worn ink. The wear
    // pattern is anchored to the editor so each plate shows a different patch.
    g.setColour(juce::Colour(0x58f0d89a));
    g.fillPath(lettering, juce::AffineTransform::translation(0.0f, 0.75f));
    g.setFillType(juce::FillType(wornInk, juce::AffineTransform::scale(0.5f).translated(
                                              (float) -label.getX(), (float) -label.getY())));
    g.fillPath(lettering);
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

// Plates sit just inside each slot's rim so a sliver of the carved recess
// shows around them; lettering cap heights are a little over half the
// smallest plate, so the five knob names share one size.
constexpr float plateInset = 1.5f;
constexpr float knobLabelCapHeight = 9.5f;
constexpr float sliderLabelCapHeight = 17.0f;

juce::Rectangle<int> toPanel(juce::Rectangle<float> artRect)
{
    return (artRect * artToPanel).toNearestIntEdges();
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
        k.label.setText(labelText, juce::dontSendNotification);
        k.label.setFont(lookAndFeel.engravedFont(knobLabelCapHeight * artToPanel));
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
        s.label.setText(labelText, juce::dontSendNotification);
        s.label.setFont(lookAndFeel.engravedFont(sliderLabelCapHeight * artToPanel));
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
        knobs[i]->label.setBounds(toPanel(knobLabelSlots[i].reduced(plateInset)));
    }

    mixSlider.slider.setBounds(toPanel(leftSlot));
    mixSlider.label.setBounds(toPanel(leftNameWindow.reduced(plateInset)));

    balanceSlider.slider.setBounds(toPanel(rightSlot));
    balanceSlider.label.setBounds(toPanel(rightNameWindow.reduced(plateInset)));

    auto toggleRow = getLocalBounds().removeFromBottom(toggleStripHeight).reduced(16, 6);
    modSyncButton.setBounds(toggleRow.removeFromLeft(toggleRow.getWidth() / 2));
    bypassButton.setBounds(toggleRow);
}

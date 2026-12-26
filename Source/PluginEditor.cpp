/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

namespace
{
    // Colours are mixed in OKLab at a fixed lightness, so only the hue and saturation change
    using LabPoint = juce::Point<float>; // OKLab a and b

    constexpr float purpleLightness = 0.4209f;
    constexpr LabPoint violet  {0.1339f, -0.1393f};
    constexpr LabPoint purple  {0.1647f, -0.1015f};
    constexpr LabPoint magenta {0.1722f, -0.0171f};

    constexpr float blueLightness = 0.4520f;
    constexpr LabPoint blue  {-0.0325f, -0.3115f};
    constexpr LabPoint azure {-0.0272f, -0.2525f};

    juce::Colour fromOKLab(const float lightness, const LabPoint ab)
    {
        const auto cube = [](const float v) { return v * v * v; };
        const float l = cube(lightness + 0.3963378f * ab.x + 0.2158038f * ab.y);
        const float m = cube(lightness - 0.1055613f * ab.x - 0.0638542f * ab.y);
        const float s = cube(lightness - 0.0894842f * ab.x - 1.2914855f * ab.y);

        const auto encode = [](const float linear)
        {
            const float v = std::clamp(linear, 0.0f, 1.0f);
            return v <= 0.0031308f ? 12.92f * v : 1.055f * std::pow(v, 1.0f / 2.4f) - 0.055f;
        };
        return juce::Colour::fromFloatRGBA(encode( 4.0767417f * l - 3.3077116f * m + 0.2309699f * s),
                                           encode(-1.2684380f * l + 2.6097574f * m - 0.3413194f * s),
                                           encode(-0.0041961f * l - 0.7034186f * m + 1.7076147f * s),
                                           1.0f);
    }
}

//==============================================================================
DispenserAudioProcessorEditor::DispenserAudioProcessorEditor(DispenserAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p), panel(p)
{
    setLookAndFeel(&lookAndFeel);
    panel.setBufferedToImage(true); // The background animates, so avoid redrawing the controls every frame
    addAndMakeVisible(panel);

    setResizable(true, true);
    setResizeLimits(BASE_WIDTH * 4 / 5, BASE_HEIGHT * 4 / 5, BASE_WIDTH * 3, BASE_HEIGHT * 3);
    getConstrainer()->setFixedAspectRatio(static_cast<double>(BASE_WIDTH) / BASE_HEIGHT);
    setSize(BASE_WIDTH, BASE_HEIGHT);

    startTimerHz(BACKGROUND_FPS);
}

DispenserAudioProcessorEditor::~DispenserAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

//==============================================================================
void DispenserAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(lookAndFeel.findColour(juce::ResizableWindow::backgroundColourId));

    const auto bounds = getLocalBounds().toFloat();

    g.fillAll(juce::Colours::black);

    // Each light drifts around its corner while its hue slowly shifts.
    // The periods all differ, so the motion does not visibly repeat.
    const double seconds = (juce::Time::getMillisecondCounterHiRes() - animationStart) * 0.001;
    const auto wave = [seconds](const double period)
    {
        return static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * seconds / period));
    };
    const auto drift = [&](const double periodX, const double periodY)
    {
        constexpr float amount = 0.13f; // Of the width and height, to each side
        return juce::Point(bounds.getWidth() * amount * wave(periodX), bounds.getHeight() * amount * wave(periodY));
    };

    const auto purpleCentre = bounds.getBottomLeft() + drift(13.0, 17.0);
    const float purpleRadius = bounds.getBottomLeft().getDistanceFrom(bounds.getCentre());
    const float purpleShift = wave(20.0);
    const auto purpleHue = purple + ((purpleShift < 0.0f ? violet : magenta) - purple) * std::abs(purpleShift);
    const juce::ColourGradient purpleGrad(
        fromOKLab(purpleLightness, purpleHue).withAlpha(0.8f), purpleCentre,
        juce::Colours::transparentBlack, purpleCentre.translated(purpleRadius, 0.0f),
        true); // true = radial
    g.setGradientFill(purpleGrad);
    g.fillAll();

    const auto blueCentre = bounds.getTopRight() + drift(18.0, 12.0);
    const float blueRadius = bounds.getWidth();
    const float blueWave = wave(52.0);
    const float blueShift = blueWave * blueWave; // Squaring halves the period to 26 s
    const juce::ColourGradient blueGrad(
        fromOKLab(blueLightness, blue + (azure - blue) * blueShift).withAlpha(0.8f), blueCentre,
        juce::Colours::transparentBlack, blueCentre.translated(-blueRadius, 0.0f),
        true);
    g.setGradientFill(blueGrad);
    g.fillAll();
}

void DispenserAudioProcessorEditor::timerCallback()
{
    if (isShowing())
        repaint();
}

void DispenserAudioProcessorEditor::resized()
{
    // Lay out at the base size and scale the whole panel, so text and line widths scale too
    panel.setBounds(0, 0, BASE_WIDTH, BASE_HEIGHT);
    panel.setTransform(juce::AffineTransform::scale(static_cast<float>(getWidth()) / BASE_WIDTH));
}

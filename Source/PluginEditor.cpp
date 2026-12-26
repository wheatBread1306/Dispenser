/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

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

    // Each light drifts around its corner while its radius slowly changes.
    // The periods all differ, so the motion does not visibly repeat.
    const double seconds = (juce::Time::getMillisecondCounterHiRes() - animationStart) * 0.001;
    const auto wave = [seconds](const double period)
    {
        return static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * seconds / period));
    };
    const auto drift = [&](const double periodX, const double periodY)
    {
        constexpr float amount = 0.075f; // Of the width and height, to each side
        return juce::Point(bounds.getWidth() * amount * wave(periodX), bounds.getHeight() * amount * wave(periodY));
    };

    const auto purpleCentre = bounds.getBottomLeft() + drift(23.0, 31.0);
    const float purpleRadius = bounds.getBottomLeft().getDistanceFrom(bounds.getCentre()) * (1.0f + 0.1f * wave(27.0));
    const juce::ColourGradient purpleGrad(
        juce::Colours::purple.withAlpha(0.8f), purpleCentre,
        juce::Colours::transparentBlack, purpleCentre.translated(purpleRadius, 0.0f),
        true); // true = radial
    g.setGradientFill(purpleGrad);
    g.fillAll();

    const auto blueCentre = bounds.getTopRight() + drift(34.0, 21.0);
    const float blueRadius = bounds.getWidth() * (1.0f + 0.1f * wave(25.0));
    const juce::ColourGradient blueGrad(
        juce::Colours::blue.withAlpha(0.8f), blueCentre,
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

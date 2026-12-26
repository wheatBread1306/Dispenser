/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "GUI/Component/DispenserPanel.h"
#include "GUI/LookAndFeel/DispenserLookAndFeel.h"

//==============================================================================
/**
*/
class DispenserAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit DispenserAudioProcessorEditor (DispenserAudioProcessor&);
    ~DispenserAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    static constexpr int BASE_WIDTH = 550;
    static constexpr int BASE_HEIGHT = 400;
    static constexpr int BACKGROUND_FPS = 30;

    void timerCallback() override;

    const double animationStart = juce::Time::getMillisecondCounterHiRes();

    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    DispenserAudioProcessor& audioProcessor;
    DispenserLookAndFeel lookAndFeel;
    DispenserPanel panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DispenserAudioProcessorEditor)
};

#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class PichonH3500AudioProcessorEditor : public juce::AudioProcessorEditor {
public:
    explicit PichonH3500AudioProcessorEditor(PichonH3500AudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    PichonH3500AudioProcessor& processor;
    juce::TextButton loadButton { "LOAD ROM CHECK" };
    juce::ToggleButton bypass { "BYPASS" };
    juce::Slider mix, mod, rate, delay, feedback, decay, width;
    juce::Label statusLabel;
    juce::TextButton soft1 { "PITCH" }, soft2 { "CHORUS" }, soft3 { "DELAY" }, soft4 { "HALL" };
    juce::TextButton programButtons[4] { juce::TextButton("1"), juce::TextButton("2"), juce::TextButton("3"), juce::TextButton("4") };
    juce::Label lcdTitle, lcdLine1, lcdLine2;
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> aMix, aMod, aRate, aDelay, aFeedback, aDecay, aWidth;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aBypass;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String status { "DSP READY  |  SELECT A FUNCTION" };
    juce::String selectedFunction { "PITCH / MODULATION" };
    int selectedProgram = 1;
    void setupKnob(juce::Slider&, const juce::String&);
    void chooseFunction(const juce::String&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PichonH3500AudioProcessorEditor)
};

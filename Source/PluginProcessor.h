#pragma once
#include <JuceHeader.h>
#include <array>
#include <vector>

class PichonH3500AudioProcessor : public juce::AudioProcessor {
public:
    PichonH3500AudioProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override;
#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout&) const override;
#endif
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;
    const juce::String getName() const override;
    bool acceptsMidi() const override; bool producesMidi() const override; bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;
    int getNumPrograms() override; int getCurrentProgram() override; void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override; void changeProgramName(int, const juce::String&) override;
    void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*, int) override;
    juce::String loadRomFolder(const juce::File& folder); juce::String getRomStatus() const;
    juce::AudioProcessorValueTreeState parameters;
private:
    struct DelayLine { std::vector<float> data; size_t pos=0; void init(size_t n){data.assign(n,0.f);pos=0;} float read(size_t d) const { if(data.empty()) return 0; d=juce::jlimit<size_t>(1,d,data.size()-1); return data[(pos+data.size()-d)%data.size()]; } void write(float x){data[pos]=x;pos=(pos+1)%data.size();} };
    std::array<DelayLine,2> chorus, echo, pitch;
    double pitchPhase[2] { 0.0, 0.0 };
    std::array<std::array<DelayLine,2>,4> comb;
    std::array<DelayLine,2> allpass;
    double sampleRate=44100.0; double lfoPhase=0.0;
    juce::File romFolder; juce::String romStatus { "ROM NOT LOADED — DSP ENGINE ACTIVE" };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PichonH3500AudioProcessor)
};

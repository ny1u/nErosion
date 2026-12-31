#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

class GrainProcessor final : public juce::AudioProcessor {
public:
    using State=juce::AudioProcessorValueTreeState;
    GrainProcessor();
    void prepareToPlay(double,int) override;
    void releaseResources() override { reset(); }
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override {return JucePlugin_Name;}
    bool acceptsMidi() const override {return false;}
    bool producesMidi() const override {return false;}
    bool isMidiEffect() const override {return false;}
    double getTailLengthSeconds() const override {return .004;}
    int getNumPrograms() override {return 1;}
    int getCurrentProgram() override {return 0;}
    void setCurrentProgram(int) override {}
   #if JUCE_MAC
    // The VST3 program list must name its single entry.
    const juce::String getProgramName(int) override {return "Default";}
   #else
    const juce::String getProgramName(int) override {return {};}
   #endif
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;

    static constexpr const char* ids[]={"frequency","filterWidth","amount","noiseBlend","stereoWidth"};
    State state;
    // Logical editor width only. JUCE applies the host's DPI transform.
    static constexpr int defaultWidth=305, minWidth=260, maxWidth=1040;
    std::atomic<int> editorWidth{defaultWidth};
    grain::Params values() const noexcept;
    // Single-producer mailbox. The audio thread skips frames while the GUI owns the buffer.
    static constexpr int frameSize=2048;
    std::array<float,frameSize> frame{};
    std::atomic<bool> ready{false},visible{false};
    std::atomic<float> rate{44100};
private:
    std::array<std::atomic<float>*,5> raw{};
    grain::Engine engine;
    uint32_t seed;
    int pos=0;
};


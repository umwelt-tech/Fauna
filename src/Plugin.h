#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Ensemble.h"

namespace fauna
{
class Instrument final : public juce::AudioProcessor
{
  public:
    using String = juce::String;
    Instrument();
    const String getName() const override { return "Fauna"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.5; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& b) const override
    {
        return b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    int getNumPrograms() override { return total; }
    int getCurrentProgram() override { return selected.load(); }
    const String getProgramName(int n) override;
    void changeProgramName(int, const String&) override {}
    void setCurrentProgram(int n) override;
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    String encode();
    bool decode(const String&);
    Patch snapshot() const;
    float get(int id) const { return params[id]->convertFrom0to1(params[id]->getValue()); }
    void set(int, float, bool gesture = true);
    bool writeLine(String, String&);
    String readLine(bool* enabled = nullptr) const;
    bool attached() const;
    void attach(bool);
    Display display() const;
    juce::RangedAudioParameter* params[N]{};
    juce::MidiKeyboardState keyboard;
    std::atomic<bool> stop{false}, preview{false};
    std::atomic<unsigned> revision{0};
    std::atomic<float> peak{0};

  private:
    struct Text
    {
        bool enabled = false;
        char content[241]{};
        helio::tract::Sequence score;
    };
    Text current;
    helio::tract::Sequence playing;
    unsigned version = 0;
    mutable juce::SpinLock lineLock, meterLock;
    std::atomic<int> selected{0};
    Display meter;
    Ensemble engine;
    int auditionKey = -1;
    double sampleRate = 48000;
    int64_t duration = 0;
    int previewStep = 0;
    void publish(const std::string&, const helio::tract::Sequence&, bool enabled = true);
};
} // namespace fauna

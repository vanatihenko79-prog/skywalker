#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include "DSP.h"
#include "Presets.h"

class SkywalkerProcessor : public juce::AudioProcessor {
public:
  SkywalkerProcessor();
  ~SkywalkerProcessor() override = default;

  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }

  const juce::String getName() const override { return "Skywalker"; }
  bool acceptsMidi() const override { return false; }
  bool producesMidi() const override { return false; }
  bool isMidiEffect() const override { return false; }
  double getTailLengthSeconds() const override { return 8.0; }

  int getNumPrograms() override;
  int getCurrentProgram() override { return currentProgram; }
  void setCurrentProgram(int index) override;
  const juce::String getProgramName(int index) override;
  void changeProgramName(int, const juce::String&) override {}

  void getStateInformation(juce::MemoryBlock& destData) override;
  void setStateInformation(const void* data, int sizeInBytes) override;

  void applyPreset(const sky::Preset& p);
  void randomize();

  juce::AudioProcessorValueTreeState apvts;

private:
  void setParam(int id, float realValue);

  sky::Engine engine;
  juce::Reverb reverb;
  std::array<std::atomic<float>*, sky::kCount> raw {};
  std::array<juce::RangedAudioParameter*, sky::kCount> params {};
  juce::AudioBuffer<float> dry;
  juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> inG, outG, mixS;
  int currentProgram = 0;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SkywalkerProcessor)
};

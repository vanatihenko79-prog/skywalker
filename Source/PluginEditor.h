#pragma once
#include "PluginProcessor.h"
#include "UI.h"
#include <memory>
#include <vector>

class SkywalkerEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
  explicit SkywalkerEditor(SkywalkerProcessor&);
  ~SkywalkerEditor() override;

  void paint(juce::Graphics&) override;
  void resized() override;

private:
  struct Section {
    juce::String title;
    juce::String onId;
    std::unique_ptr<skyui::ToggleBox> power;
    std::vector<std::unique_ptr<skyui::ChoiceBox>> combos;
    std::vector<std::unique_ptr<skyui::ToggleBox>> extras;
    std::vector<std::unique_ptr<skyui::KnobBox>> knobs;
    juce::Rectangle<int> rect;
  };

  Section& addSection(const juce::String& title, const char* onId);
  void knob(Section& s, const char* id, const juce::String& text);
  void combo(Section& s, const char* id);
  void extra(Section& s, const char* id, const juce::String& text);
  void layoutSection(Section& s);
  void fillPresetBox();
  void timerCallback() override;
  void drawTube(juce::Graphics&, juce::Rectangle<float>, float glow);

  SkywalkerProcessor& proc;
  skyui::SkyLookAndFeel laf;
  std::vector<std::unique_ptr<Section>> sections;

  juce::ComboBox presetBox;
  juce::TextButton prevBtn { "<" }, nextBtn { ">" }, diceBtn { "DICE" };
  std::unique_ptr<skyui::ChoiceBox> orderBox;
  std::unique_ptr<skyui::KnobBox> kIn, kOut, kMix;

  juce::Image woodL, woodR;
  juce::Rectangle<int> tubeArea;
  float flicker[3] = { 1.f, 1.f, 1.f };
  int lastProgram = -1;
  juce::Random rng;

  static constexpr int cheek = 74;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SkywalkerEditor)
};

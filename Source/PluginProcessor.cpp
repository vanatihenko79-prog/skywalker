#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout createLayout() {
  using namespace juce;
  AudioProcessorValueTreeState::ParameterLayout layout;
  for (const auto& d : sky::defs()) {
    const String id(d.id);
    if (d.kind == 0) {
      auto attr = AudioParameterFloatAttributes().withStringFromValueFunction(
          [](float v, int) { const float a = std::abs(v); return String(v, a >= 1000.f ? 0 : (a >= 100.f ? 1 : 2)); });
      layout.add(std::make_unique<AudioParameterFloat>(
          ParameterID{id, 1}, d.name, NormalisableRange<float>(d.min, d.max, d.step, d.skew), d.def, attr));
    } else if (d.kind == 1) {
      layout.add(std::make_unique<AudioParameterBool>(ParameterID{id, 1}, d.name, d.def > 0.5f));
    } else {
      StringArray items; items.addTokens(d.choices, "|", "");
      layout.add(std::make_unique<AudioParameterChoice>(ParameterID{id, 1}, d.name, items, (int) d.def));
    }
  }
  return layout;
}

SkywalkerProcessor::SkywalkerProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "SKYWALKER", createLayout()) {
  const auto& d = sky::defs();
  for (size_t i = 0; i < d.size(); ++i) {
    raw[i] = apvts.getRawParameterValue(d[i].id);
    params[i] = apvts.getParameter(d[i].id);
  }
  engine.reverbReset = [this] { reverb.reset(); };
  engine.reverbFn = [this](float* l, float* r, int n, const sky::Settings& S) {
    juce::Reverb::Parameters p;
    p.roomSize = S[sky::rvSize];
    p.damping = S[sky::rvDamp];
    p.wetLevel = S[sky::rvMix] * 0.33f;
    p.dryLevel = 1.0f;
    p.width = 1.0f;
    p.freezeMode = S[sky::rvFreeze] > 0.5f ? 1.0f : 0.0f;
    reverb.setParameters(p);
    reverb.processStereo(l, r, n);
  };
}

void SkywalkerProcessor::prepareToPlay(double sr, int blockSize) {
  engine.prepare((float) sr);
  reverb.setSampleRate(sr);
  reverb.reset();
  dry.setSize(2, std::max(blockSize, 512));
  inG.reset(sr, 0.03);  inG.setCurrentAndTargetValue(1.0f);
  outG.reset(sr, 0.03); outG.setCurrentAndTargetValue(1.0f);
  mixS.reset(sr, 0.03); mixS.setCurrentAndTargetValue(1.0f);
}

bool SkywalkerProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
  return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
      && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SkywalkerProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
  juce::ScopedNoDenormals noDenormals;
  const int n = buffer.getNumSamples();
  if (buffer.getNumChannels() < 2 || n == 0) return;

  sky::Settings S;
  for (int i = 0; i < sky::kCount; ++i) S.v[i] = raw[(size_t) i]->load();

  float* L = buffer.getWritePointer(0);
  float* R = buffer.getWritePointer(1);

  inG.setTargetValue(juce::Decibels::decibelsToGain(S[sky::gIn]));
  outG.setTargetValue(juce::Decibels::decibelsToGain(S[sky::gOut]));
  mixS.setTargetValue(S[sky::gMix]);
  for (int i = 0; i < n; ++i) { const float g = inG.getNextValue(); L[i] *= g; R[i] *= g; }

  if (dry.getNumSamples() < n) dry.setSize(2, n, false, false, true);
  dry.copyFrom(0, 0, L, n);
  dry.copyFrom(1, 0, R, n);

  engine.process(L, R, n, S);

  const float* dl = dry.getReadPointer(0);
  const float* dr = dry.getReadPointer(1);
  for (int i = 0; i < n; ++i) {
    const float m = mixS.getNextValue(), o = outG.getNextValue();
    L[i] = sky::softLimit((dl[i] * (1.f - m) + L[i] * m) * o);
    R[i] = sky::softLimit((dr[i] * (1.f - m) + R[i] * m) * o);
  }
}

juce::AudioProcessorEditor* SkywalkerProcessor::createEditor() { return new SkywalkerEditor(*this); }

int SkywalkerProcessor::getNumPrograms() { return (int) sky::allPresets().size(); }
const juce::String SkywalkerProcessor::getProgramName(int i) {
  const auto& p = sky::allPresets();
  return (i >= 0 && i < (int) p.size()) ? juce::String(p[(size_t) i].name) : juce::String();
}
void SkywalkerProcessor::setCurrentProgram(int i) {
  const auto& p = sky::allPresets();
  if (i < 0 || i >= (int) p.size()) return;
  currentProgram = i;
  applyPreset(p[(size_t) i]);
}

void SkywalkerProcessor::setParam(int id, float v) {
  if (auto* p = params[(size_t) id]) p->setValueNotifyingHost(p->convertTo0to1(v));
}

void SkywalkerProcessor::applyPreset(const sky::Preset& pr) {
  const auto& d = sky::defs();
  for (int i = 0; i < sky::kCount; ++i) {
    if (i == sky::gIn || i == sky::gOut) continue;   // keep the user's gain staging
    setParam(i, d[(size_t) i].def);
  }
  for (const auto& kv : pr.values) setParam(kv.first, kv.second);
}

void SkywalkerProcessor::randomize() {
  const uint32_t seed = juce::Time::getMillisecondCounter() * 2654435761u;
  applyPreset(sky::randomPreset(seed, (seed >> 7) % 4 == 0));
}

void SkywalkerProcessor::getStateInformation(juce::MemoryBlock& dest) {
  auto state = apvts.copyState();
  state.setProperty("program", currentProgram, nullptr);
  if (auto xml = state.createXml()) copyXmlToBinary(*xml, dest);
}
void SkywalkerProcessor::setStateInformation(const void* data, int size) {
  if (auto xml = getXmlFromBinary(data, size))
    if (xml->hasTagName(apvts.state.getType())) {
      auto vt = juce::ValueTree::fromXml(*xml);
      currentProgram = (int) vt.getProperty("program", 0);
      apvts.replaceState(vt);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SkywalkerProcessor(); }

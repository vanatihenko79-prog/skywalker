#include "PluginEditor.h"
#include <cctype>

using namespace skyui;

SkywalkerEditor::Section& SkywalkerEditor::addSection(const juce::String& title, const char* onId) {
  auto s = std::make_unique<Section>();
  s->title = title; s->onId = onId;
  s->power = std::make_unique<ToggleBox>(proc.apvts, onId, "");
  addAndMakeVisible(*s->power);
  sections.push_back(std::move(s));
  return *sections.back();
}
void SkywalkerEditor::knob(Section& s, const char* id, const juce::String& text) {
  s.knobs.push_back(std::make_unique<KnobBox>(proc.apvts, id, text));
  addAndMakeVisible(*s.knobs.back());
}
void SkywalkerEditor::combo(Section& s, const char* id) {
  s.combos.push_back(std::make_unique<ChoiceBox>(proc.apvts, id));
  addAndMakeVisible(*s.combos.back());
}
void SkywalkerEditor::extra(Section& s, const char* id, const juce::String& text) {
  s.extras.push_back(std::make_unique<ToggleBox>(proc.apvts, id, text));
  addAndMakeVisible(*s.extras.back());
}

SkywalkerEditor::SkywalkerEditor(SkywalkerProcessor& p) : juce::AudioProcessorEditor(&p), proc(p) {
  setLookAndFeel(&laf);

  woodL = makeWood(cheek * 2, 810 * 2, 3);
  woodR = makeWood(cheek * 2, 810 * 2, 11);

  { auto& s = addSection("DRIVE", "drv_on");
    combo(s, "drv_type"); knob(s, "drv_amt", "DRIVE"); knob(s, "drv_tone", "TONE"); }
  { auto& s = addSection("LADDER FILTER", "flt_on");
    combo(s, "flt_type"); knob(s, "flt_cut", "CUTOFF Hz"); knob(s, "flt_res", "RESO");
    knob(s, "flt_env", "ENV"); knob(s, "flt_lfo", "LFO"); knob(s, "flt_rate", "LFO Hz"); }
  { auto& s = addSection("MODULATOR", "mod_on");
    combo(s, "mod_type"); knob(s, "mod_rate", "RATE Hz"); knob(s, "mod_freq", "CARRIER Hz");
    knob(s, "mod_depth", "DEPTH"); knob(s, "mod_fm", "WARP"); }
  { auto& s = addSection("PHASER", "ph_on");
    combo(s, "ph_stages"); knob(s, "ph_rate", "RATE Hz"); knob(s, "ph_depth", "DEPTH");
    knob(s, "ph_fb", "FEEDBACK"); knob(s, "ph_mix", "MIX"); }
  { auto& s = addSection("CHORUS / FLANGER", "ch_on");
    combo(s, "ch_type"); knob(s, "ch_rate", "RATE Hz"); knob(s, "ch_depth", "DEPTH");
    knob(s, "ch_fb", "FEEDBACK"); knob(s, "ch_mix", "MIX"); }
  { auto& s = addSection("HARMONIZER", "hm_on");
    knob(s, "hm_a", "VOICE A st"); knob(s, "hm_b", "VOICE B st"); knob(s, "hm_mix", "MIX"); }
  { auto& s = addSection("RESAMPLER", "rs_on");
    combo(s, "rs_mode"); knob(s, "rs_size", "SIZE ms"); knob(s, "rs_hold", "REPEATS");
    knob(s, "rs_rand", "CHAOS"); knob(s, "rs_mix", "MIX"); }
  { auto& s = addSection("BBD / TAPE DELAY", "dl_on");
    extra(s, "dl_pp", "PING-PONG"); knob(s, "dl_time", "TIME ms"); knob(s, "dl_fb", "FEEDBACK");
    knob(s, "dl_tone", "TONE"); knob(s, "dl_wob", "WOBBLE"); knob(s, "dl_mix", "MIX"); }
  { auto& s = addSection("REVERB", "rv_on");
    extra(s, "rv_freeze", "FREEZE"); knob(s, "rv_size", "SIZE"); knob(s, "rv_damp", "DAMP"); knob(s, "rv_mix", "MIX"); }

  kIn  = std::make_unique<KnobBox>(proc.apvts, "gain_in",  "INPUT dB");
  kOut = std::make_unique<KnobBox>(proc.apvts, "gain_out", "OUTPUT dB");
  kMix = std::make_unique<KnobBox>(proc.apvts, "mix",      "DRY/WET");
  addAndMakeVisible(*kIn); addAndMakeVisible(*kOut); addAndMakeVisible(*kMix);
  orderBox = std::make_unique<ChoiceBox>(proc.apvts, "order");
  addAndMakeVisible(*orderBox);

  addAndMakeVisible(presetBox); addAndMakeVisible(prevBtn); addAndMakeVisible(nextBtn); addAndMakeVisible(diceBtn);
  fillPresetBox();
  presetBox.onChange = [this] {
    const int id = presetBox.getSelectedId();
    if (id > 0) { lastProgram = id - 1; proc.setCurrentProgram(id - 1); }
  };
  auto step = [this](int dir) {
    const int n = proc.getNumPrograms();
    const int next = (proc.getCurrentProgram() + dir + n) % n;
    lastProgram = next;
    proc.setCurrentProgram(next);
    presetBox.setSelectedId(next + 1, juce::dontSendNotification);
  };
  prevBtn.onClick = [step] { step(-1); };
  nextBtn.onClick = [step] { step(+1); };
  diceBtn.onClick = [this] {
    proc.randomize();
    presetBox.setText("~ dice ~", juce::dontSendNotification);
  };

  lastProgram = proc.getCurrentProgram();
  presetBox.setSelectedId(lastProgram + 1, juce::dontSendNotification);
  setSize(1180, 810);   // last: triggers resized(), which needs every child to exist
  startTimerHz(14);
}

SkywalkerEditor::~SkywalkerEditor() { stopTimer(); setLookAndFeel(nullptr); }

void SkywalkerEditor::fillPresetBox() {
  presetBox.clear(juce::dontSendNotification);
  const auto& list = sky::allPresets();
  std::string cat;
  for (size_t i = 0; i < list.size(); ++i) {
    if (list[i].category != cat) {
      cat = list[i].category;
      std::string shown = cat;                                  // strip the leading sort number
      const auto sp = shown.find(' ');
      if (sp != std::string::npos && std::isdigit((unsigned char) shown[0])) shown = shown.substr(sp + 1);
      presetBox.addSectionHeading(shown);
    }
    presetBox.addItem(list[i].name, (int) i + 1);
  }
}

void SkywalkerEditor::timerCallback() {
  for (float& f : flicker) f = 0.88f + 0.12f * rng.nextFloat();
  repaint(tubeArea);
  const int cur = proc.getCurrentProgram();
  if (cur != lastProgram) { lastProgram = cur; presetBox.setSelectedId(cur + 1, juce::dontSendNotification); }
}

void SkywalkerEditor::layoutSection(Section& s) {
  const auto r = s.rect;
  s.power->setBounds(r.getRight() - 40, r.getY() + 6, 28, 24);
  auto content = r.reduced(12, 0).withTrimmedTop(36).withTrimmedBottom(6);

  const int nTop = (int) (s.combos.size() + s.extras.size());
  if (nTop > 0) {
    auto row = content.removeFromTop(26);
    content.removeFromTop(6);
    const int w = row.getWidth() / nTop;
    for (auto& c : s.combos) c->setBounds(row.removeFromLeft(w).reduced(2, 0));
    for (auto& e : s.extras) e->setBounds(row.removeFromLeft(w).reduced(2, 0));
  }
  const int n = (int) s.knobs.size();
  if (n == 0) return;
  const int cols = n <= 5 ? n : (n + 1) / 2;
  const int rows = (n + cols - 1) / cols;
  const int cw = content.getWidth() / cols, ch = std::min(content.getHeight() / rows, 112);
  const int y0 = content.getY() + (content.getHeight() - ch * rows) / 2;
  for (int i = 0; i < n; ++i) {
    const int cx = content.getX() + (i % cols) * cw, cy = y0 + (i / cols) * ch;
    s.knobs[(size_t) i]->setBounds(cx + 1, cy, cw - 2, ch);
  }
}

void SkywalkerEditor::resized() {
  auto inner = getLocalBounds().withTrimmedLeft(cheek).withTrimmedRight(cheek);
  auto header = inner.removeFromTop(118);

  auto rk = header.removeFromRight(230).reduced(2, 6);
  const int kw = rk.getWidth() / 3;
  kIn->setBounds(rk.removeFromLeft(kw)); kOut->setBounds(rk.removeFromLeft(kw)); kMix->setBounds(rk);

  const int px = header.getX() + 360;
  prevBtn.setBounds(px, header.getY() + 24, 30, 28);
  presetBox.setBounds(px + 36, header.getY() + 24, 290, 28);
  nextBtn.setBounds(px + 332, header.getY() + 24, 30, 28);
  diceBtn.setBounds(px + 370, header.getY() + 24, 62, 28);
  orderBox->setBounds(px + 36, header.getY() + 68, 190, 26);
  tubeArea = juce::Rectangle<int>(px + 250, header.getY() + 58, 130, 56);

  auto grid = inner.reduced(12, 4);
  const int cw = grid.getWidth() / 3, ch = grid.getHeight() / 3;
  for (size_t i = 0; i < sections.size(); ++i) {
    sections[i]->rect = juce::Rectangle<int>(grid.getX() + (int) (i % 3) * cw, grid.getY() + (int) (i / 3) * ch, cw, ch).reduced(6);
    layoutSection(*sections[i]);
  }
}

void SkywalkerEditor::drawTube(juce::Graphics& g, juce::Rectangle<float> r, float glow) {
  using namespace juce;
  Path glass;
  glass.addRoundedRectangle(r.getX(), r.getY(), r.getWidth(), r.getHeight() * 0.82f,
                            r.getWidth() * 0.5f, r.getWidth() * 0.5f, true, true, false, false);
  const auto c = Point<float>(r.getCentreX(), r.getY() + r.getHeight() * 0.58f);
  g.setGradientFill(ColourGradient(amber().withAlpha(0.75f * glow), c.x, c.y, Colour(0xff1a0f08), c.x, r.getY(), true));
  g.fillPath(glass);
  g.setColour(Colour(0xffffd9a0).withAlpha(0.9f * glow));
  g.fillRect(c.x - 1.2f, c.y - r.getHeight() * 0.18f, 2.4f, r.getHeight() * 0.34f);       // filament
  g.setColour(Colours::black.withAlpha(0.55f));
  g.drawRect(c.x - r.getWidth() * 0.28f, c.y - r.getHeight() * 0.22f, r.getWidth() * 0.56f, r.getHeight() * 0.42f, 1.f);  // plate
  g.setColour(Colours::white.withAlpha(0.14f));
  g.fillRoundedRectangle(r.getX() + 3.f, r.getY() + 5.f, 3.f, r.getHeight() * 0.45f, 1.5f);   // glass sheen
  g.setColour(Colours::black.withAlpha(0.9f));
  g.strokePath(glass, juce::PathStrokeType(1.4f));
  g.setGradientFill(ColourGradient(Colour(0xff4a4036), r.getX(), 0.f, Colour(0xff17120e), r.getRight(), 0.f, false));
  g.fillRoundedRectangle(r.getX() + 1.f, r.getY() + r.getHeight() * 0.82f, r.getWidth() - 2.f, r.getHeight() * 0.18f, 2.f);
}

void SkywalkerEditor::paint(juce::Graphics& g) {
  using namespace juce;
  const auto full = getLocalBounds();
  g.fillAll(Colour(0xff0b0704));

  // metal panel
  const auto panel = full.withTrimmedLeft(cheek).withTrimmedRight(cheek).toFloat();
  g.setGradientFill(ColourGradient(Colour(0xff2d231c), panel.getX(), panel.getY(), Colour(0xff120c09), panel.getX(), panel.getBottom(), false));
  g.fillRect(panel);
  { Random r(7);
    for (int i = 0; i < 320; ++i) {
      g.setColour(Colours::white.withAlpha(r.nextFloat() * 0.03f));
      g.drawHorizontalLine((int) (panel.getY() + r.nextFloat() * panel.getHeight()), panel.getX(), panel.getRight());
    } }

  // wood cheeks
  g.drawImage(woodL, 0, 0, cheek, full.getHeight(), 0, 0, woodL.getWidth(), woodL.getHeight());
  g.drawImage(woodR, full.getWidth() - cheek, 0, cheek, full.getHeight(), 0, 0, woodR.getWidth(), woodR.getHeight());
  g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.5f), (float) cheek, 0.f, Colours::transparentBlack, (float) cheek - 22.f, 0.f, false));
  g.fillRect(Rectangle<float>((float) cheek - 22.f, 0.f, 22.f, (float) full.getHeight()));
  g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.5f), (float) full.getWidth() - cheek, 0.f, Colours::transparentBlack, (float) full.getWidth() - cheek + 22.f, 0.f, false));
  g.fillRect(Rectangle<float>((float) full.getWidth() - cheek, 0.f, 22.f, (float) full.getHeight()));
  g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.10f), 0.f, 0.f, Colours::transparentWhite, 26.f, 0.f, false));
  g.fillRect(Rectangle<float>(0.f, 0.f, 26.f, (float) full.getHeight()));
  g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.10f), (float) full.getWidth(), 0.f, Colours::transparentWhite, (float) full.getWidth() - 26.f, 0.f, false));
  g.fillRect(Rectangle<float>((float) full.getWidth() - 26.f, 0.f, 26.f, (float) full.getHeight()));

  // title
  const auto hx = cheek + 24;
  auto title = fnt(46.f, true).withExtraKerningFactor(0.10f);
  g.setFont(title);
  g.setColour(amber().withAlpha(0.25f));
  g.drawText("SKYWALKER", hx - 2, 10, 360, 56, Justification::centredLeft);
  g.drawText("SKYWALKER", hx + 2, 14, 360, 56, Justification::centredLeft);
  g.setColour(cream());
  g.drawText("SKYWALKER", hx, 12, 360, 56, Justification::centredLeft);
  g.setFont(fnt(11.f, true).withExtraKerningFactor(0.18f));
  g.setColour(amber());
  g.drawText("ANALOG MULTI-EFFECT  /  9 STAGES  /  TUBE ORANGE", hx + 2, 68, 340, 16, Justification::centredLeft);
  g.setFont(fnt(10.f));
  g.setColour(cream().withAlpha(0.55f));
  g.drawText("Minifooger-style chain  -  hand-built in wood", hx + 2, 84, 340, 14, Justification::centredLeft);
  g.setFont(fnt(10.f, true));
  g.setColour(amber());
  g.drawText("CHAIN ORDER", cheek + 360 + 38, 55, 120, 12, Justification::centredLeft);

  // tubes
  const float tw = 30.f, th = 56.f;
  for (int i = 0; i < 3; ++i)
    drawTube(g, Rectangle<float>((float) tubeArea.getX() + 40.f + (float) i * 38.f, (float) tubeArea.getY(), tw, th), flicker[i]);

  g.setColour(burnt().withAlpha(0.8f));
  g.fillRect(panel.getX() + 14.f, 122.f, panel.getWidth() - 28.f, 2.f);

  // screws
  for (auto p : { Point<float>(panel.getX() + 12.f, 12.f), Point<float>(panel.getRight() - 12.f, 12.f),
                  Point<float>(panel.getX() + 12.f, (float) full.getHeight() - 12.f), Point<float>(panel.getRight() - 12.f, (float) full.getHeight() - 12.f) }) {
    g.setGradientFill(ColourGradient(Colour(0xff8a8a8a), p.x - 3.f, p.y - 3.f, Colour(0xff222222), p.x + 5.f, p.y + 5.f, true));
    g.fillEllipse(p.x - 5.f, p.y - 5.f, 10.f, 10.f);
    g.setColour(Colours::black.withAlpha(0.8f));
    g.drawLine(p.x - 3.f, p.y + 1.f, p.x + 3.f, p.y - 1.f, 1.4f);
  }

  // sections
  for (auto& s : sections) {
    const auto r = s->rect.toFloat();
    const bool on = proc.apvts.getRawParameterValue(s->onId)->load() > 0.5f;
    g.setColour(Colour(0xff1a110c).withAlpha(0.88f));
    g.fillRoundedRectangle(r, 8.f);
    g.setColour((on ? amber() : burnt()).withAlpha(on ? 0.85f : 0.4f));
    g.drawRoundedRectangle(r.reduced(0.5f), 8.f, 1.4f);
    g.setFont(fnt(13.f, true).withExtraKerningFactor(0.12f));
    g.setColour(on ? amber() : cream().withAlpha(0.45f));
    g.drawText(s->title, (int) r.getX() + 14, (int) r.getY() + 6, (int) r.getWidth() - 60, 24, Justification::centredLeft);
    g.setColour(burnt().withAlpha(0.45f));
    g.fillRect(r.getX() + 12.f, r.getY() + 31.f, r.getWidth() - 24.f, 1.f);
  }
}

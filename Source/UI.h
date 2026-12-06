#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <cmath>
#include <memory>

namespace skyui {

// ---- palette: vintage tube orange ---------------------------------------------------------
inline juce::Colour amber()  { return juce::Colour(0xffff9a2e); }
inline juce::Colour burnt()  { return juce::Colour(0xffc4601a); }
inline juce::Colour cream()  { return juce::Colour(0xfff3e2c0); }
inline juce::Colour coal()   { return juce::Colour(0xff150e0a); }

inline juce::Font fnt(float h, bool bold = false) {
  return juce::Font(juce::FontOptions(h, bold ? juce::Font::bold : juce::Font::plain));
}

// ---- procedural wood (value-noise grain) --------------------------------------------------
inline float hash2(int x, int y) {
  uint32_t n = (uint32_t) x * 374761393u + (uint32_t) y * 668265263u;
  n = (n ^ (n >> 13)) * 1274126177u;
  return (float) ((n ^ (n >> 16)) & 0xffffu) / 65535.f;
}
inline float vnoise(float x, float y) {
  const int xi = (int) std::floor(x), yi = (int) std::floor(y);
  const float fx = x - (float) xi, fy = y - (float) yi;
  const float sx = fx * fx * (3.f - 2.f * fx), sy = fy * fy * (3.f - 2.f * fy);
  const float a = hash2(xi, yi), b = hash2(xi + 1, yi), c = hash2(xi, yi + 1), d = hash2(xi + 1, yi + 1);
  return (a + (b - a) * sx) + ((c + (d - c) * sx) - (a + (b - a) * sx)) * sy;
}
inline juce::Image makeWood(int w, int h, int seed) {
  juce::Image img(juce::Image::ARGB, w, h, true);
  juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
  const float ox = (float) seed * 17.3f;
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
      const float px = (float) x + ox, py = (float) y;
      const float warp = vnoise(px * 0.012f, py * 0.0035f) * 7.f + vnoise(px * 0.05f, py * 0.02f) * 0.7f;
      const float t = px * 0.05f + warp;
      float ring = 0.5f + 0.5f * std::sin(t * 6.2831853f);
      ring = std::pow(ring, 2.4f);
      const float streak = vnoise(px * 0.9f, py * 0.03f);
      const float pore = vnoise(px * 1.7f, py * 0.12f);
      float k = 0.30f + 0.50f * ring + 0.18f * streak - 0.10f * (pore > 0.82f ? 1.f : 0.f);
      k = juce::jlimit(0.f, 1.f, k);
      const float r = 88.f + k * 120.f, g = 42.f + k * 72.f, b = 14.f + k * 36.f;   // dark teak -> orange oak
      bd.setPixelColour(x, y, juce::Colour((juce::uint8) r, (juce::uint8) g, (juce::uint8) b));
    }
  return img;
}

// ---- look & feel --------------------------------------------------------------------------
class SkyLookAndFeel : public juce::LookAndFeel_V4 {
public:
  SkyLookAndFeel() {
    using namespace juce;
    setColour(ComboBox::textColourId, cream());
    setColour(ComboBox::arrowColourId, amber());
    setColour(PopupMenu::backgroundColourId, Colour(0xff1a110c));
    setColour(PopupMenu::textColourId, cream());
    setColour(PopupMenu::headerTextColourId, amber());
    setColour(PopupMenu::highlightedBackgroundColourId, burnt());
    setColour(PopupMenu::highlightedTextColourId, Colours::black);
    setColour(Label::textColourId, cream());
    setColour(TextButton::textColourOffId, cream());
    setColour(TextButton::textColourOnId, cream());
    setColour(Slider::textBoxTextColourId, cream());
  }
  juce::Font getComboBoxFont(juce::ComboBox&) override { return fnt(13.f); }
  juce::Font getPopupMenuFont() override { return fnt(13.f); }

  juce::Label* createSliderTextBox(juce::Slider& s) override {
    auto* l = LookAndFeel_V4::createSliderTextBox(s);
    l->setFont(fnt(11.f));
    l->setColour(juce::Label::textColourId, cream());
    l->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
    return l;
  }

  void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override {
    using namespace juce;
    const auto b = Rectangle<float>((float) x, (float) y, (float) w, (float) h);
    const float d = std::min(b.getWidth(), b.getHeight()) - 2.f;
    const auto c = b.getCentre();
    const float R = d * 0.5f;
    const float ang = a0 + pos * (a1 - a0);

    for (int i = 0; i <= 10; ++i) {   // tick ring
      const float a = a0 + (a1 - a0) * (float) i / 10.f;
      const Point<float> dir(std::sin(a), -std::cos(a));
      g.setColour(amber().withAlpha(i % 5 == 0 ? 0.95f : 0.45f));
      g.drawLine(Line<float>(c + dir * (R * 0.86f), c + dir * R), i % 5 == 0 ? 1.8f : 1.f);
    }
    const float sk = R * 0.78f;   // skirt
    g.setColour(Colours::black.withAlpha(0.55f));
    g.fillEllipse(c.x - sk + 1.5f, c.y - sk + 3.f, sk * 2.f, sk * 2.f);
    g.setGradientFill(ColourGradient(Colour(0xff3d3d3d), c.x - sk * 0.5f, c.y - sk * 0.8f,
                                     Colour(0xff0a0a0a), c.x + sk * 0.6f, c.y + sk, false));
    g.fillEllipse(c.x - sk, c.y - sk, sk * 2.f, sk * 2.f);
    const float cap = sk * 0.82f;   // cap
    g.setGradientFill(ColourGradient(Colour(0xff5a5a5a), c.x - cap * 0.6f, c.y - cap * 0.9f,
                                     Colour(0xff161616), c.x + cap * 0.5f, c.y + cap, false));
    g.fillEllipse(c.x - cap, c.y - cap, cap * 2.f, cap * 2.f);
    g.setColour(Colours::black.withAlpha(0.7f));
    g.drawEllipse(c.x - cap, c.y - cap, cap * 2.f, cap * 2.f, 1.f);
    const Point<float> dir(std::sin(ang), -std::cos(ang));   // pointer
    g.setColour(Colour(0xfff7efdc));
    g.drawLine(Line<float>(c + dir * (cap * 0.22f), c + dir * (cap * 0.95f)), 2.6f);
  }

  void drawToggleButton(juce::Graphics& g, juce::ToggleButton& bt, bool, bool) override {
    using namespace juce;
    const auto r = bt.getLocalBounds().toFloat();
    const float d = std::min(r.getHeight() - 2.f, 16.f);
    const Rectangle<float> led(r.getX() + 3.f, r.getCentreY() - d * 0.5f, d, d);
    if (bt.getToggleState()) {
      const auto c = led.getCentre();
      g.setGradientFill(ColourGradient(amber().withAlpha(0.6f), c.x, c.y, Colours::transparentBlack, c.x + d * 1.3f, c.y, true));
      g.fillEllipse(led.expanded(d * 0.9f));
      g.setGradientFill(ColourGradient(Colour(0xffffe2a0), c.x - 2.f, c.y - 2.f, Colour(0xffff8a1e), c.x + d * 0.5f, c.y + d * 0.5f, true));
      g.fillEllipse(led);
    } else {
      g.setColour(Colour(0xff3a281c));
      g.fillEllipse(led);
    }
    g.setColour(Colours::black.withAlpha(0.85f));
    g.drawEllipse(led, 1.6f);
    if (bt.getButtonText().isNotEmpty()) {
      g.setColour(bt.getToggleState() ? cream() : cream().withAlpha(0.6f));
      g.setFont(fnt(12.f, true));
      g.drawText(bt.getButtonText(), r.withTrimmedLeft(d + 9.f), Justification::centredLeft);
    }
  }

  void drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override {
    using namespace juce;
    const auto r = Rectangle<float>(0.f, 0.f, (float) w, (float) h).reduced(0.5f);
    g.setGradientFill(ColourGradient(Colour(0xff241812), 0.f, 0.f, Colour(0xff0f0a07), 0.f, (float) h, false));
    g.fillRoundedRectangle(r, 4.f);
    g.setColour(burnt().withAlpha(box.hasKeyboardFocus(true) ? 1.f : 0.7f));
    g.drawRoundedRectangle(r, 4.f, 1.2f);
    Path p;
    const float cx = (float) w - 13.f, cy = (float) h * 0.5f;
    p.addTriangle(cx - 4.f, cy - 2.f, cx + 4.f, cy - 2.f, cx, cy + 3.f);
    g.setColour(amber());
    g.fillPath(p);
  }

  void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hover, bool down) override {
    using namespace juce;
    const auto r = b.getLocalBounds().toFloat().reduced(0.5f);
    g.setGradientFill(ColourGradient(down ? Colour(0xff8a4410) : (hover ? Colour(0xffe07a22) : burnt()), 0.f, 0.f,
                                     Colour(0xff6b3010), 0.f, r.getHeight(), false));
    g.fillRoundedRectangle(r, 4.f);
    g.setColour(Colours::black.withAlpha(0.6f));
    g.drawRoundedRectangle(r, 4.f, 1.f);
  }
  juce::Font getTextButtonFont(juce::TextButton&, int) override { return fnt(13.f, true); }
};

// ---- widgets ------------------------------------------------------------------------------
using APVTS = juce::AudioProcessorValueTreeState;

class KnobBox : public juce::Component {
public:
  KnobBox(APVTS& s, const char* id, const juce::String& text) : att(s, id, slider) {
    addAndMakeVisible(slider);
    addAndMakeVisible(label);
    slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 66, 15);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(fnt(10.5f, true));
    label.setColour(juce::Label::textColourId, amber());
    if (auto* p = s.getParameter(id))
      slider.setDoubleClickReturnValue(true, p->convertFrom0to1(p->getDefaultValue()));
  }
  void resized() override {
    auto r = getLocalBounds();
    label.setBounds(r.removeFromTop(14));
    slider.setBounds(r);
  }
  juce::Slider slider;
  juce::Label label;
private:
  APVTS::SliderAttachment att;
};

class ChoiceBox : public juce::Component {
public:
  ChoiceBox(APVTS& s, const char* id) {
    addAndMakeVisible(box);
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(s.getParameter(id))) box.addItemList(p->choices, 1);
    att = std::make_unique<APVTS::ComboBoxAttachment>(s, id, box);   // items must exist first
  }
  void resized() override { box.setBounds(getLocalBounds()); }
  juce::ComboBox box;
private:
  std::unique_ptr<APVTS::ComboBoxAttachment> att;
};

class ToggleBox : public juce::Component {
public:
  ToggleBox(APVTS& s, const char* id, const juce::String& text) : att(s, id, button) {
    addAndMakeVisible(button);
    button.setButtonText(text);
  }
  void resized() override { button.setBounds(getLocalBounds()); }
  juce::ToggleButton button;
private:
  APVTS::ButtonAttachment att;
};

} // namespace skyui

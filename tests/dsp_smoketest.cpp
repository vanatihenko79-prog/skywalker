// Runs every preset through the DSP engine and checks for NaN / runaway levels.
#include "DSP.h"
#include "Presets.h"
#include <cstdio>
#include <cmath>

static int run(const sky::Preset& p, float fs, float& peakOut) {
  sky::Settings S;
  for (int i = 0; i < sky::kCount; ++i) S.v[i] = sky::defs()[(size_t)i].def;
  for (auto& kv : p.values) S.v[kv.first] = kv.second;
  sky::Engine e; e.prepare(fs);
  const int block = 480; float l[480], r[480]; double ph = 0; float peak = 0; int bad = 0;
  uint32_t rng = 1;
  for (int b = 0; b < (int)(fs * 3.f / block); ++b) {
    for (int i = 0; i < block; ++i) {
      rng = rng * 1664525u + 1013904223u;
      const float noise = ((rng >> 8) * (1.f / 16777216.f) - 0.5f) * 0.1f;
      const bool burst = ((b / 20) % 3) != 2;
      const float s = burst ? 0.5f * std::sin((float)ph) + noise : 0.f;
      ph += 6.2831853 * 220.0 / fs;
      l[i] = s; r[i] = s * 0.9f;
    }
    e.process(l, r, block, S);
    for (int i = 0; i < block; ++i) {
      if (!std::isfinite(l[i]) || !std::isfinite(r[i])) ++bad;
      peak = std::max(peak, std::max(std::fabs(l[i]), std::fabs(r[i])));
    }
  }
  peakOut = peak;
  return bad + (peak > 60.f ? 1 : 0);
}

int main() {
  const auto& list = sky::allPresets();
  int fails = 0; float worst = 0; const char* worstName = "";
  for (float fs : {44100.f, 96000.f}) {
    for (const auto& p : list) {
      float pk = 0; const int bad = run(p, fs, pk);
      if (pk > worst) { worst = pk; worstName = p.name.c_str(); }
      if (bad) { std::printf("FAIL: %s @%.0f (peak %.2f)\n", p.name.c_str(), fs, pk); ++fails; }
    }
  }
  for (uint32_t s = 1; s <= 300; ++s) {
    float pk = 0; const int bad = run(sky::randomPreset(s * 77u, s % 3 == 0), 48000.f, pk);
    if (bad) { std::printf("FAIL random %u (peak %.2f)\n", s, pk); ++fails; }
    if (pk > worst) { worst = pk; worstName = "random"; }
  }
  std::printf("%zu presets, worst peak %.2f (%s), failures: %d\n", list.size(), worst, worstName, fails);
  return fails ? 1 : 0;
}

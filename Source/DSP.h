#pragma once
// Skywalker DSP. Pure C++17, no JUCE dependency (so CI can smoke-test it).
#include "ParamTable.h"
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <functional>

namespace sky {

constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline float fastTanh(float x) {
  if (x > 3.f) return 1.f;
  if (x < -3.f) return -1.f;
  const float x2 = x * x;
  return x * (27.f + x2) / (27.f + 9.f * x2);
}
inline float softLimit(float x) {
  const float a = std::fabs(x);
  if (a < 0.9f) return x;
  const float y = 0.9f + 0.1f * fastTanh((a - 0.9f) / 0.1f);
  return x < 0.f ? -y : y;
}
inline int nextPow2(int v) { int p = 1; while (p < v) p <<= 1; return p; }

struct Rng {
  uint32_t s = 22222u;
  float next() { s = s * 1664525u + 1013904223u; return (float)(s >> 8) * (1.f / 16777216.f); }
};

// read from circular buffer; w = next write index, d >= 1 samples back
inline float readLin(const float* b, int mask, int w, float d) {
  const float rp = (float)w - d;
  const int i0 = (int)std::floor(rp);
  const float fr = rp - (float)i0;
  const float a = b[i0 & mask];
  const float c = b[(i0 + 1) & mask];
  return a + fr * (c - a);
}

// ------------------------------------------------------------------ DRIVE
struct Drive {
  float fs = 44100.f;
  float tz[2] = {0, 0}, dcx[2] = {0, 0}, dcy[2] = {0, 0}, hold[2] = {0, 0};
  int cnt = 0;
  void prepare(float f) { fs = f; reset(); }
  void reset() { for (int c = 0; c < 2; ++c) tz[c] = dcx[c] = dcy[c] = hold[c] = 0.f; cnt = 0; }

  static float shape(float x, int type, float amt) {
    switch (type) {
      case 0: return fastTanh(x * (1.f + amt * 14.f)) * 0.9f;
      case 1: { const float v = x * (1.f + amt * 45.f) + 0.25f * amt; return v / (1.f + std::fabs(v)) * 0.8f; }
      case 2: { const float v = x * (1.f + amt * 12.f);
                return v > 0.f ? (1.f - std::exp(-v)) : -0.7f * (1.f - std::exp(0.9f * v)); }
      case 3: { const float v = x * (1.f + amt * 10.f) * 1.3f; return std::sin(v) * 0.9f; }
      default: { const float lv = std::exp2(14.f - amt * 11.f); return std::round(x * lv) / lv; }
    }
  }
  void process(float* l, float* r, int n, const Settings& S) {
    const int type = (int)S[drvType];
    const float amt = S[drvAmt];
    const float fc = 600.f * std::pow(26.f, S[drvTone]);
    const float a = 1.f - std::exp(-kTwoPi * std::min(fc, 0.45f * fs) / fs);
    const int dec = 1 + (int)(amt * 24.f);
    float* ch[2] = {l, r};
    for (int i = 0; i < n; ++i) {
      if (type == 4) { if (cnt == 0) { hold[0] = l[i]; hold[1] = r[i]; } cnt = (cnt + 1) % dec; }
      for (int c = 0; c < 2; ++c) {
        const float in = (type == 4) ? hold[c] : ch[c][i];
        float y = shape(in, type, amt);
        tz[c] += a * (y - tz[c]);
        y = tz[c];
        const float o = y - dcx[c] + 0.995f * dcy[c];
        dcx[c] = y; dcy[c] = o;
        ch[c][i] = o;
      }
    }
  }
};

// ------------------------------------------------------------------ MOOG LADDER FILTER
struct Filter {
  float fs = 44100.f;
  float s[2][4] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
  float env = 0.f, lfoPh = 0.f, cutS = 1000.f;
  void prepare(float f) { fs = f; reset(); }
  void reset() { for (auto& a : s) for (auto& v : a) v = 0.f; env = 0.f; lfoPh = 0.f; cutS = 1000.f; }
  void process(float* l, float* r, int n, const Settings& S) {
    const int type = (int)S[fltType];
    const float k = S[fltRes] * 4.0f;
    const float aEnv = 1.f - std::exp(-1.f / (0.005f * fs));
    const float rEnv = 1.f - std::exp(-1.f / (0.12f * fs));
    const float maxF = std::min(18000.f, 0.45f * fs);
    float* ch[2] = {l, r};
    for (int i = 0; i < n; ++i) {
      const float ab = std::max(std::fabs(l[i]), std::fabs(r[i]));
      env += (ab > env ? aEnv : rEnv) * (ab - env);
      lfoPh += S[fltRate] / fs; if (lfoPh >= 1.f) lfoPh -= 1.f;
      const float lfo = std::sin(kTwoPi * lfoPh);
      const float target = clampf(S[fltCut] * std::exp2(S[fltEnv] * clampf(env * 4.f, 0.f, 1.f) * 5.f + S[fltLfo] * lfo * 3.f), 20.f, maxF);
      cutS += 0.02f * (target - cutS);
      const float g = 1.f - std::exp(-kTwoPi * cutS / fs);
      for (int c = 0; c < 2; ++c) {
        float* st = s[c];
        const float x = ch[c][i];
        const float u = fastTanh(x - k * st[3]);
        const float t0 = fastTanh(st[0]), t1 = fastTanh(st[1]), t2 = fastTanh(st[2]), t3 = fastTanh(st[3]);
        st[0] += g * (u - t0);
        st[1] += g * (fastTanh(st[0]) - t1);
        st[2] += g * (fastTanh(st[1]) - t2);
        st[3] += g * (fastTanh(st[2]) - t3);
        float y;
        switch (type) {
          case 0: y = st[3]; break;
          case 1: y = st[1]; break;
          case 2: y = x - st[3]; break;
          default: y = (st[1] - st[3]) * 2.f; break;
        }
        ch[c][i] = y;
      }
    }
    for (auto& a : s) for (auto& v : a) if (!std::isfinite(v)) v = 0.f;
  }
};

// ------------------------------------------------------------------ MODULATOR
struct Mod {
  float fs = 44100.f, carPh = 0.f, lfoPh = 0.f, shPh = 0.f, shVal = 1.f, shSm = 1.f;
  Rng rng;
  void prepare(float f) { fs = f; reset(); }
  void reset() { carPh = lfoPh = shPh = 0.f; shVal = shSm = 1.f; }
  void process(float* l, float* r, int n, const Settings& S) {
    const int type = (int)S[modType];
    const float d = S[modDepth];
    for (int i = 0; i < n; ++i) {
      lfoPh += S[modRate] / fs; if (lfoPh >= 1.f) lfoPh -= 1.f;
      const float lfo = std::sin(kTwoPi * lfoPh);
      float xl = l[i], xr = r[i];
      switch (type) {
        case 0: case 1: {
          const float f = std::min(S[modFreq] * std::exp2(S[modFm] * 3.f * lfo), 0.45f * fs);
          carPh += f / fs; carPh -= std::floor(carPh);
          const float c = std::sin(kTwoPi * carPh);
          const float gain = (type == 0) ? ((1.f - d) + d * c) : ((1.f - d) + d * (0.5f + 0.5f * c));
          xl *= gain; xr *= gain; break; }
        case 2: { const float g = 1.f - d * (0.5f + 0.5f * lfo); xl *= g; xr *= g; break; }
        case 3: { xl *= 1.f - d * (0.5f + 0.5f * lfo); xr *= 1.f - d * (0.5f - 0.5f * lfo); break; }
        default: {
          shPh += S[modRate] / fs;
          if (shPh >= 1.f) { shPh -= 1.f; shVal = rng.next() > 0.45f ? 1.f : 0.f; }
          shSm += 0.004f * (shVal - shSm);
          const float g = (1.f - d) + d * shSm; xl *= g; xr *= g; break; }
      }
      l[i] = xl; r[i] = xr;
    }
  }
};

// ------------------------------------------------------------------ PHASER
struct Phaser {
  float fs = 44100.f, lfoPh = 0.f;
  float z[2][12]; float fbs[2] = {0, 0};
  Phaser() { reset(); }
  void prepare(float f) { fs = f; reset(); }
  void reset() { for (auto& a : z) for (auto& v : a) v = 0.f; fbs[0] = fbs[1] = 0.f; lfoPh = 0.f; }
  void process(float* l, float* r, int n, const Settings& S) {
    static const int stg[4] = {4, 6, 8, 12};
    const int stages = stg[(int)S[phStages] & 3];
    const float depth = S[phDepth], fb = S[phFb], mix = S[phMix];
    float* ch[2] = {l, r};
    for (int i = 0; i < n; ++i) {
      lfoPh += S[phRate] / fs; if (lfoPh >= 1.f) lfoPh -= 1.f;
      for (int c = 0; c < 2; ++c) {
        float p = lfoPh + (c ? 0.25f : 0.f); p -= std::floor(p);
        const float lfo = 0.5f + 0.5f * std::sin(kTwoPi * p);
        const float f = clampf(300.f * std::exp2((lfo - 0.5f) * depth * 6.f + 2.f), 40.f, 0.45f * fs);
        const float t = std::tan(kPi * f / fs);
        const float a = (t - 1.f) / (t + 1.f);
        const float in = ch[c][i];
        float x = in + fbs[c] * fb;
        for (int s = 0; s < stages; ++s) { const float y = a * x + z[c][s]; z[c][s] = x - a * y; x = y; }
        fbs[c] = fastTanh(x);
        ch[c][i] = (in + mix * x) / (1.f + mix);
      }
    }
  }
};

// ------------------------------------------------------------------ CHORUS / FLANGER / VIBRATO / ENSEMBLE
struct Chorus {
  float fs = 44100.f, ph = 0.f;
  std::vector<float> buf[2]; int mask = 0, w = 0; float fbs[2] = {0, 0};
  void prepare(float f) {
    fs = f; const int sz = nextPow2((int)(0.08f * f) + 8);
    for (auto& b : buf) b.assign((size_t)sz, 0.f);
    mask = sz - 1; reset();
  }
  void reset() { for (auto& b : buf) std::fill(b.begin(), b.end(), 0.f); w = 0; ph = 0.f; fbs[0] = fbs[1] = 0.f; }
  void process(float* l, float* r, int n, const Settings& S) {
    const int type = (int)S[chType] & 3;
    static const float base[4] = {14.f, 2.5f, 6.f, 16.f};
    static const float modA[4] = {5.f, 2.2f, 5.f, 6.f};
    static const int voices[4] = {2, 1, 1, 3};
    const float b = base[type], m = modA[type] * S[chDepth];
    const int V = voices[type];
    const float fb = (type == 1) ? S[chFb] : (type == 0 ? S[chFb] * 0.3f : 0.f), mix = S[chMix];
    float* ch[2] = {l, r};
    for (int i = 0; i < n; ++i) {
      ph += S[chRate] / fs; if (ph >= 1.f) ph -= 1.f;
      const float in[2] = {l[i], r[i]};
      for (int c = 0; c < 2; ++c) buf[c][(size_t)w] = in[c] + fbs[c] * fb;
      w = (w + 1) & mask;
      for (int c = 0; c < 2; ++c) {
        float wet = 0.f;
        for (int v = 0; v < V; ++v) {
          float p = ph + (float)v / (float)V + (c ? 0.25f : 0.f); p -= std::floor(p);
          const float d = clampf((b + m * std::sin(kTwoPi * p)) * fs * 0.001f, 1.f, (float)(mask - 2));
          wet += readLin(buf[c].data(), mask, w, d);
        }
        wet /= (float)V; fbs[c] = wet;
        ch[c][i] = in[c] * (1.f - mix) + wet * mix;
      }
    }
  }
};

// ------------------------------------------------------------------ HARMONIZER (crossfaded delay-line pitch shifter)
struct PitchShifter {
  std::vector<float> buf; int mask = 0, w = 0; float ph = 0.f, W = 2048.f;
  void prepare(float fs) { const int sz = nextPow2((int)(0.12f * fs) + 8); buf.assign((size_t)sz, 0.f); mask = sz - 1; W = 0.05f * fs; reset(); }
  void reset() { std::fill(buf.begin(), buf.end(), 0.f); w = 0; ph = 0.f; }
  float process(float x, float ratio) {
    buf[(size_t)w] = x; w = (w + 1) & mask;
    float p2 = ph + 0.5f; if (p2 >= 1.f) p2 -= 1.f;
    const float g1 = 0.5f - 0.5f * std::cos(kTwoPi * ph), g2 = 0.5f - 0.5f * std::cos(kTwoPi * p2);
    const float y = readLin(buf.data(), mask, w, ph * W + 1.f) * g1 + readLin(buf.data(), mask, w, p2 * W + 1.f) * g2;
    ph += (1.f - ratio) / W; ph -= std::floor(ph);
    return y;
  }
};
struct Harmonizer {
  PitchShifter a, b;
  void prepare(float fs) { a.prepare(fs); b.prepare(fs); }
  void reset() { a.reset(); b.reset(); }
  void process(float* l, float* r, int n, const Settings& S) {
    const float ra = std::exp2(S[hmA] / 12.f), rb = std::exp2(S[hmB] / 12.f), mix = S[hmMix];
    for (int i = 0; i < n; ++i) {
      const float m = 0.5f * (l[i] + r[i]);
      const float va = a.process(m, ra), vb = b.process(m, rb);
      const float dry = 1.f - mix * 0.3f;
      l[i] = l[i] * dry + mix * (va * 0.8f + vb * 0.4f);
      r[i] = r[i] * dry + mix * (va * 0.4f + vb * 0.8f);
    }
  }
};

// ------------------------------------------------------------------ RESAMPLER (Shaperbox / Looperator-ish chunk grabber)
struct Resampler {
  float fs = 44100.f;
  std::vector<float> rec[2], chunk[2];
  int mask = 0, wr = 0, N = 0, cnt = 0, cycle = 0, maxLen = 1000;
  double rp = 0.0; float speed = 1.f; bool have = false; Rng rng;
  void prepare(float f) {
    fs = f; const int sz = nextPow2((int)(1.05f * f) + 8);
    for (int c = 0; c < 2; ++c) { rec[c].assign((size_t)sz, 0.f); chunk[c].assign((size_t)sz, 0.f); }
    mask = sz - 1; maxLen = (int)(1.0f * f); reset();
  }
  void reset() {
    for (int c = 0; c < 2; ++c) { std::fill(rec[c].begin(), rec[c].end(), 0.f); std::fill(chunk[c].begin(), chunk[c].end(), 0.f); }
    wr = 0; N = 0; cnt = 0; cycle = 0; rp = 0.0; speed = 1.f; have = false;
  }
  void process(float* l, float* r, int n, const Settings& S) {
    static const float rt[6] = {1.f, -1.f, 0.5f, 2.f, -0.5f, -2.f};
    const int mode = (int)S[rsMode];
    const int Nt = (int)clampf(S[rsSize] * fs * 0.001f, 64.f, (float)maxLen);
    const int hold = std::max(1, (int)(S[rsHold] + 0.5f));
    const float rnd = S[rsRand], mix = S[rsMix];
    const float fadeLen = 0.004f * fs + 1.f;
    for (int i = 0; i < n; ++i) {
      rec[0][(size_t)wr] = l[i]; rec[1][(size_t)wr] = r[i]; wr = (wr + 1) & mask;
      if (!have || cnt >= N) {
        cnt = 0; ++cycle;
        if (!have || cycle >= hold) {
          cycle = 0; N = Nt;
          for (int k = 0; k < N; ++k) {
            const size_t idx = (size_t)((wr - N + k) & mask);
            chunk[0][(size_t)k] = rec[0][idx]; chunk[1][(size_t)k] = rec[1][idx];
          }
          have = true;
        }
        switch (mode) {
          case 0: speed = 1.f; break; case 1: speed = -1.f; break; case 2: speed = 0.5f; break;
          case 3: speed = 2.f; break; case 4: speed = 1.f; break;
          default: speed = rt[(int)(rng.next() * 6.f) % 6]; break;
        }
        if (mode != 5 && rng.next() < rnd * 0.6f) speed = rt[(int)(rng.next() * 6.f) % 6];
        rp = speed < 0.f ? (double)(N - 1) : 0.0;
      }
      const float spd = (mode == 4) ? 1.f - (float)cnt / (float)N : speed;
      const int i0 = (int)rp; int i1 = i0 + 1; if (i1 >= N) i1 -= N;
      const float fr = (float)(rp - (double)i0);
      const float fade = clampf((float)std::min(cnt, N - cnt) / fadeLen, 0.f, 1.f);
      for (int c = 0; c < 2; ++c) {
        const float a = chunk[c][(size_t)i0], b = chunk[c][(size_t)i1];
        const float wet = (a + fr * (b - a)) * fade;
        float* o = c ? r : l;
        o[i] = o[i] * (1.f - mix) + wet * mix;
      }
      rp += spd;
      while (rp >= (double)N) rp -= (double)N;
      while (rp < 0.0) rp += (double)N;
      ++cnt;
    }
  }
};

// ------------------------------------------------------------------ TAPE / BBD DELAY
struct Delay {
  float fs = 44100.f;
  std::vector<float> buf[2]; int mask = 0, w = 0;
  float tS = 0.f, wp1 = 0.f, wp2 = 0.f, tone[2] = {0, 0}; bool init = false;
  void prepare(float f) {
    fs = f; const int sz = nextPow2((int)(2.2f * f) + 8);
    for (auto& b : buf) b.assign((size_t)sz, 0.f);
    mask = sz - 1; reset();
  }
  void reset() { for (auto& b : buf) std::fill(b.begin(), b.end(), 0.f); w = 0; tone[0] = tone[1] = 0.f; init = false; wp1 = wp2 = 0.f; }
  void process(float* l, float* r, int n, const Settings& S) {
    const float target = S[dlTime] * fs * 0.001f;
    if (!init) { tS = target; init = true; }
    const float fb = S[dlFb], wob = S[dlWob], mix = S[dlMix];
    const bool pp = S[dlPP] > 0.5f;
    const float fc = 400.f * std::pow(40.f, S[dlTone]);
    const float a = 1.f - std::exp(-kTwoPi * std::min(fc, 0.45f * fs) / fs);
    for (int i = 0; i < n; ++i) {
      tS += 0.0006f * (target - tS);
      wp1 += 0.37f / fs; if (wp1 >= 1.f) wp1 -= 1.f;
      wp2 += 5.3f / fs;  if (wp2 >= 1.f) wp2 -= 1.f;
      const float m = wob * (2.5f * std::sin(kTwoPi * wp1) + 0.5f * std::sin(kTwoPi * wp2));
      const float d = clampf(tS + m * fs * 0.001f, 1.f, (float)(mask - 2));
      const float wl = readLin(buf[0].data(), mask, w, d), wr = readLin(buf[1].data(), mask, w, d);
      tone[0] += a * (fastTanh(wl) * fb - tone[0]);
      tone[1] += a * (fastTanh(wr) * fb - tone[1]);
      const float inL = l[i], inR = r[i];
      if (pp) { buf[0][(size_t)w] = (inL + inR) * 0.5f + tone[1]; buf[1][(size_t)w] = tone[0]; }
      else    { buf[0][(size_t)w] = inL + tone[0];               buf[1][(size_t)w] = inR + tone[1]; }
      w = (w + 1) & mask;
      l[i] = inL + wl * mix; r[i] = inR + wr * mix;
    }
  }
};

// ------------------------------------------------------------------ ENGINE
struct Engine {
  float fs = 44100.f;
  Drive drive; Filter filt; Mod mod; Phaser ph; Chorus ch; Harmonizer hm; Resampler rs; Delay dl;
  bool prev[9] = {false, false, false, false, false, false, false, false, false};
  std::function<void(float*, float*, int, const Settings&)> reverbFn;
  std::function<void()> reverbReset;

  void prepare(float f) {
    fs = f; drive.prepare(f); filt.prepare(f); mod.prepare(f); ph.prepare(f);
    ch.prepare(f); hm.prepare(f); rs.prepare(f); dl.prepare(f);
    for (bool& p : prev) p = false;
    if (reverbReset) reverbReset();
  }
  void resetStage(int s) {
    switch (s) {
      case 0: drive.reset(); break; case 1: filt.reset(); break; case 2: mod.reset(); break;
      case 3: ph.reset(); break; case 4: ch.reset(); break; case 5: hm.reset(); break;
      case 6: rs.reset(); break; case 7: dl.reset(); break; default: if (reverbReset) reverbReset(); break;
    }
  }
  void resetAll() { for (int s = 0; s < 9; ++s) resetStage(s); }

  void process(float* l, float* r, int n, const Settings& S) {
    static const int orders[4][9] = {
      {0, 1, 2, 3, 4, 5, 6, 7, 8},
      {6, 5, 2, 0, 1, 3, 4, 7, 8},
      {1, 0, 3, 4, 2, 7, 5, 6, 8},
      {7, 8, 0, 1, 5, 6, 2, 3, 4}};
    const bool on[9] = {S[drvOn] > .5f, S[fltOn] > .5f, S[modOn] > .5f, S[phOn] > .5f, S[chOn] > .5f,
                        S[hmOn] > .5f, S[rsOn] > .5f, S[dlOn] > .5f, S[rvOn] > .5f};
    for (int k = 0; k < 9; ++k) { if (on[k] && !prev[k]) resetStage(k); prev[k] = on[k]; }
    const int* ord = orders[(int)S[gOrder] & 3];
    for (int j = 0; j < 9; ++j) {
      const int st = ord[j];
      if (!on[st]) continue;
      switch (st) {
        case 0: drive.process(l, r, n, S); break; case 1: filt.process(l, r, n, S); break;
        case 2: mod.process(l, r, n, S); break;   case 3: ph.process(l, r, n, S); break;
        case 4: ch.process(l, r, n, S); break;    case 5: hm.process(l, r, n, S); break;
        case 6: rs.process(l, r, n, S); break;    case 7: dl.process(l, r, n, S); break;
        default: if (reverbFn) reverbFn(l, r, n, S); break;
      }
    }
    bool bad = false;
    for (int i = 0; i < n; ++i)
      if (!std::isfinite(l[i]) || !std::isfinite(r[i])) { l[i] = r[i] = 0.f; bad = true; }
    if (bad) resetAll();
  }
};

} // namespace sky

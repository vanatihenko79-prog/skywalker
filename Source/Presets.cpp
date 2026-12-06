#include "Presets.h"
#include <cmath>
#include <cstdio>
#include <algorithm>

using namespace sky;

namespace {

typedef std::vector<std::pair<int, float>> V;

struct R {
  uint32_t s;
  explicit R(uint32_t x) : s(x * 2654435761u + 12345u) { next(); next(); }
  float next() { s = s * 1664525u + 1013904223u; return (float)(s >> 8) * (1.f / 16777216.f); }
};

const V& allOn() {
  static const V v = {{drvOn, 1.f}, {fltOn, 1.f}, {modOn, 1.f}, {phOn, 1.f}, {chOn, 1.f},
                      {hmOn, 1.f}, {rsOn, 1.f}, {dlOn, 1.f}, {rvOn, 1.f}};
  return v;
}

void add(std::vector<Preset>& list, const char* cat, const char* name, const V& vals, bool everything = false) {
  Preset p; p.category = cat; p.name = name;
  if (everything) p.values = allOn();
  p.values.insert(p.values.end(), vals.begin(), vals.end());
  list.push_back(p);
}

float randomFor(int id, R& r) {
  const Def& d = defs()[(size_t)id];
  if (d.kind == 1) return r.next() > 0.5f ? 1.f : 0.f;
  if (d.kind == 2) return (float)(int)(r.next() * (float)choiceCount(d.choices));
  const float u = r.next();
  return d.min + (d.max - d.min) * std::pow(u, 1.f / d.skew);
}

Preset makeRandom(uint32_t seed, bool single, const std::string& category, const std::string& name) {
  R r(seed);
  Preset p; p.category = category; p.name = name;
  static const int enableIds[9] = {drvOn, fltOn, modOn, phOn, chOn, hmOn, rsOn, dlOn, rvOn};
  bool on[9];
  if (!single) {
    for (bool& o : on) o = true;
  } else {
    const int a = (int)(r.next() * 9.f) % 9, b = (int)(r.next() * 9.f) % 9;
    const bool two = r.next() > 0.5f;
    for (int k = 0; k < 9; ++k) on[k] = (k == a) || (two && k == b);
  }
  for (int k = 0; k < 9; ++k) p.values.push_back({enableIds[k], on[k] ? 1.f : 0.f});

  static const int ids[] = {gOrder, drvType, drvAmt, drvTone, fltType, fltCut, fltRes, fltEnv, fltLfo, fltRate,
                            modType, modRate, modFreq, modDepth, modFm, phStages, phRate, phDepth, phFb, phMix,
                            chType, chRate, chDepth, chFb, chMix, hmA, hmB, hmMix, rsMode, rsSize, rsHold,
                            rsRand, rsMix, dlTime, dlFb, dlTone, dlWob, dlPP, dlMix, rvSize, rvDamp, rvFreeze, rvMix};
  static const float semis[] = {-12, -7, -5, -3, 0, 3, 4, 5, 7, 12, 19, 24};
  for (int id : ids) {
    float v = randomFor(id, r);
    switch (id) {
      case drvAmt: v *= 0.8f; break;
      case fltRes: v *= 0.9f; break;
      case dlFb: v = std::min(v, 0.85f); break;
      case modDepth: v = 0.3f + 0.7f * v; break;
      case rvFreeze: v = r.next() < 0.06f ? 1.f : 0.f; break;
      case hmA: case hmB: v = semis[(int)(r.next() * 12.f) % 12]; break;
      case rsMix: case phMix: case chMix: v = 0.3f + 0.6f * v; break;
      case hmMix: v = 0.2f + 0.6f * v; break;
      case dlMix: case rvMix: v = 0.15f + 0.5f * v; break;
      case chFb: v = std::min(v, 0.7f); break;
      case phFb: v = std::max(-0.85f, std::min(0.85f, v)); break;
      default: break;
    }
    p.values.push_back({id, v});
  }
  return p;
}

const char* kAdj[16] = {"Rusty", "Molten", "Amber", "Haunted", "Glass", "Velvet", "Neon", "Feral",
                        "Cosmic", "Smoky", "Tungsten", "Hollow", "Sunburnt", "Electric", "Dusty", "Warped"};
const char* kNoun[16] = {"Wookiee", "Jedi", "Hangar", "Tatooine", "Droid", "Saber", "Cantina", "Reactor",
                         "Nebula", "Hyperdrive", "Podracer", "Temple", "Cargo", "Dagobah", "Falcon", "Outpost"};

std::string genName(const char* prefix, int i, uint32_t seed) {
  R r(seed);
  char buf[96];
  snprintf(buf, sizeof(buf), "%s %02d - %s %s", prefix, i + 1, kAdj[(int)(r.next() * 16.f) % 16], kNoun[(int)(r.next() * 16.f) % 16]);
  return buf;
}

std::vector<Preset> build() {
  std::vector<Preset> L;

  // ================================================================= CLASSIC MOOG
  const char* C = "1 Classic Moog";
  add(L, C, "MF Ladder Sweep",      {{fltOn,1},{fltType,0},{fltCut,400},{fltRes,.55f},{fltEnv,.6f},{drvOn,1},{drvType,0},{drvAmt,.25f}});
  add(L, C, "Minifooger OD Warm",   {{drvOn,1},{drvType,0},{drvAmt,.55f},{drvTone,.45f},{fltOn,1},{fltType,1},{fltCut,6000},{fltRes,.1f}});
  add(L, C, "Envelope Wah 108M",    {{fltOn,1},{fltType,3},{fltCut,500},{fltRes,.7f},{fltEnv,.8f},{drvOn,1},{drvAmt,.2f}});
  add(L, C, "MF Flange 07 Jet",     {{chOn,1},{chType,1},{chRate,.25f},{chDepth,.8f},{chFb,.6f},{chMix,.5f}});
  add(L, C, "Slow Phase Silk",      {{phOn,1},{phStages,0},{phRate,.35f},{phDepth,.7f},{phFb,.3f},{phMix,.6f}});
  add(L, C, "Cluster Flux Chorus",  {{chOn,1},{chType,0},{chRate,.8f},{chDepth,.6f},{chMix,.5f},{dlOn,1},{dlTime,90},{dlFb,.2f},{dlMix,.25f},{dlWob,.5f}});
  add(L, C, "BBD Slapback",         {{dlOn,1},{dlTime,120},{dlFb,.25f},{dlTone,.4f},{dlWob,.3f},{dlMix,.45f}});
  add(L, C, "Ring Moog Bell",       {{modOn,1},{modType,0},{modFreq,440},{modDepth,.7f},{modFm,.1f},{rvOn,1},{rvSize,.4f},{rvMix,.2f}});
  add(L, C, "Fat Bass Ladder",      {{fltOn,1},{fltType,0},{fltCut,180},{fltRes,.45f},{fltEnv,.7f},{drvOn,1},{drvType,2},{drvAmt,.45f},{drvTone,.35f}});
  add(L, C, "MF Tremolo Amp",       {{modOn,1},{modType,2},{modRate,5.5f},{modDepth,.65f},{drvOn,1},{drvAmt,.2f},{rvOn,1},{rvSize,.3f},{rvMix,.18f}});

  // ================================================================= NICO BARAN-STYLE (spacey, shimmering, glitchy vocals/keys)
  const char* N = "2 Nico Baran Style";
  add(L, N, "Halo Vox",             {{hmOn,1},{hmA,12},{hmB,7},{hmMix,.5f},{rvOn,1},{rvSize,.85f},{rvDamp,.4f},{rvMix,.45f},{dlOn,1},{dlTime,380},{dlFb,.45f},{dlTone,.5f},{dlMix,.3f}});
  add(L, N, "Glass Stutter",        {{rsOn,1},{rsMode,0},{rsSize,140},{rsHold,2},{rsRand,.3f},{rsMix,.6f},{chOn,1},{chType,3},{chDepth,.5f},{chMix,.4f},{rvOn,1},{rvSize,.7f},{rvMix,.3f}});
  add(L, N, "Dream Wash",           {{phOn,1},{phStages,2},{phRate,.2f},{phDepth,.8f},{phMix,.6f},{chOn,1},{chType,3},{chMix,.5f},{rvOn,1},{rvSize,.95f},{rvDamp,.3f},{rvMix,.5f},{fltOn,1},{fltType,0},{fltCut,4500},{fltRes,.2f}});
  add(L, N, "Pitch Rain",           {{hmOn,1},{hmA,19},{hmB,-12},{hmMix,.5f},{dlOn,1},{dlTime,520},{dlFb,.6f},{dlPP,1},{dlMix,.4f},{rvOn,1},{rvSize,.8f},{rvMix,.35f},{fltOn,1},{fltType,1},{fltCut,7000}});
  add(L, N, "Tape Bloom",           {{dlOn,1},{dlTime,600},{dlFb,.7f},{dlWob,.8f},{dlTone,.35f},{dlMix,.5f},{rvOn,1},{rvSize,.9f},{rvMix,.4f},{chOn,1},{chType,2},{chDepth,.4f},{chMix,.5f}});
  add(L, N, "Hyper Gate",           {{modOn,1},{modType,4},{modRate,8},{modDepth,1},{drvOn,1},{drvType,4},{drvAmt,.4f},{hmOn,1},{hmA,12},{hmB,0},{hmMix,.3f},{rvOn,1},{rvSize,.5f},{rvMix,.25f}});
  add(L, N, "Crystal Pad Maker",    {{hmOn,1},{hmA,12},{hmB,19},{hmMix,.6f},{chOn,1},{chType,3},{chDepth,.7f},{chMix,.6f},{rvOn,1},{rvSize,1},{rvDamp,.2f},{rvMix,.6f},{phOn,1},{phStages,3},{phRate,.1f},{phMix,.4f}});

  // ================================================================= DEZWRIGHT-STYLE (eerie, crushed, detuned, unhinged melodies)
  const char* D = "3 Dezwright Style";
  add(L, D, "Cursed Bells",         {{modOn,1},{modType,0},{modFreq,880},{modDepth,.8f},{modFm,.5f},{modRate,3},{hmOn,1},{hmA,-5},{hmB,7},{hmMix,.5f},{rvOn,1},{rvSize,.8f},{rvMix,.4f},{chOn,1},{chType,3},{chMix,.4f}});
  add(L, D, "Broken Music Box",     {{drvOn,1},{drvType,4},{drvAmt,.6f},{rsOn,1},{rsMode,2},{rsSize,300},{rsHold,3},{rsRand,.5f},{rsMix,.7f},{dlOn,1},{dlTime,250},{dlFb,.5f},{dlMix,.35f},{rvOn,1},{rvSize,.6f},{rvMix,.3f}});
  add(L, D, "Alien Choir",          {{hmOn,1},{hmA,3},{hmB,-4},{hmMix,.7f},{phOn,1},{phStages,3},{phRate,.3f},{phDepth,1},{phMix,.7f},{chOn,1},{chType,3},{chMix,.6f},{rvOn,1},{rvSize,.9f},{rvMix,.5f}});
  add(L, D, "Warped Tape",          {{chOn,1},{chType,2},{chRate,.6f},{chDepth,1},{chMix,1},{dlOn,1},{dlTime,320},{dlFb,.5f},{dlWob,1},{dlMix,.4f},{rsOn,1},{rsMode,4},{rsSize,500},{rsHold,1},{rsMix,.5f}});
  add(L, D, "Void Fold",            {{drvOn,1},{drvType,3},{drvAmt,.8f},{fltOn,1},{fltType,0},{fltCut,900},{fltRes,.8f},{fltLfo,.6f},{fltRate,.3f},{rvOn,1},{rvFreeze,1},{rvSize,.9f},{rvMix,.4f}});
  add(L, D, "Haunted Stutter",      {{rsOn,1},{rsMode,5},{rsSize,90},{rsHold,1},{rsRand,1},{rsMix,.8f},{modOn,1},{modType,3},{modRate,.7f},{modDepth,1},{hmOn,1},{hmA,-3},{hmB,5},{hmMix,.3f},{rvOn,1},{rvSize,.7f},{rvMix,.35f}});
  add(L, D, "Detuned Lullaby",      {{hmOn,1},{hmA,.35f},{hmB,-.4f},{hmMix,.8f},{chOn,1},{chType,2},{chRate,.4f},{chDepth,.8f},{chMix,.8f},{rvOn,1},{rvSize,.75f},{rvMix,.4f},{drvOn,1},{drvType,4},{drvAmt,.2f}});

  // ================================================================= KANYE-STYLE (soul chops, chipmunk, tape grit, gospel space)
  const char* K = "4 Kanye Style";
  add(L, K, "Chipmunk Soul",        {{hmOn,1},{hmA,12},{hmB,12},{hmMix,.85f},{drvOn,1},{drvType,0},{drvAmt,.2f},{fltOn,1},{fltType,1},{fltCut,7000},{rvOn,1},{rvSize,.3f},{rvMix,.15f}});
  add(L, K, "Dusty Chop",           {{rsOn,1},{rsMode,0},{rsSize,220},{rsHold,4},{rsRand,.15f},{rsMix,.8f},{drvOn,1},{drvType,2},{drvAmt,.35f},{fltOn,1},{fltType,1},{fltCut,3500},{fltRes,.15f}});
  add(L, K, "Gospel Choir Verb",    {{rvOn,1},{rvSize,.9f},{rvMix,.5f},{chOn,1},{chType,3},{chMix,.4f},{hmOn,1},{hmA,7},{hmB,12},{hmMix,.3f},{dlOn,1},{dlTime,450},{dlFb,.35f},{dlMix,.2f}});
  add(L, K, "Lo-Fi Pitch Down",     {{hmOn,1},{hmA,-12},{hmB,-7},{hmMix,.7f},{drvOn,1},{drvType,4},{drvAmt,.15f},{fltOn,1},{fltType,1},{fltCut,3000}});
  add(L, K, "Distorted Yeezus",     {{drvOn,1},{drvType,1},{drvAmt,.85f},{drvTone,.5f},{fltOn,1},{fltType,2},{fltCut,150},{modOn,1},{modType,0},{modFreq,60},{modDepth,.4f}});
  add(L, K, "Slow Burn Tape",       {{dlOn,1},{dlTime,300},{dlFb,.3f},{dlWob,.4f},{phOn,1},{phRate,.15f},{phMix,.35f},{drvOn,1},{drvAmt,.3f},{rvOn,1},{rvSize,.6f},{rvMix,.25f}});
  add(L, K, "Vinyl Flip",           {{rsOn,1},{rsMode,2},{rsSize,400},{rsHold,2},{rsMix,.6f},{drvOn,1},{drvType,0},{drvAmt,.3f},{fltOn,1},{fltType,1},{fltCut,2500},{fltRes,.1f},{hmOn,1},{hmA,5},{hmB,0},{hmMix,.2f}});

  // ================================================================= MULTI (everything on)
  const char* M = "5 Multi - Everything On";
  add(L, M, "Mothership",           {{gOrder,0},{drvType,0},{drvAmt,.3f},{fltType,0},{fltCut,2500},{fltRes,.35f},{fltEnv,.3f},{modType,2},{modRate,4},{modDepth,.3f},{phStages,1},{phMix,.35f},{chType,3},{chMix,.4f},{hmA,12},{hmB,7},{hmMix,.25f},{rsMode,0},{rsSize,300},{rsMix,.2f},{dlTime,380},{dlFb,.4f},{dlMix,.25f},{rvSize,.7f},{rvMix,.3f}}, true);
  add(L, M, "Tube Cathedral",       {{gOrder,0},{drvType,2},{drvAmt,.45f},{fltType,1},{fltCut,5000},{fltRes,.25f},{modType,1},{modFreq,200},{modDepth,.2f},{phStages,2},{phMix,.3f},{chType,0},{chMix,.4f},{hmA,12},{hmB,-12},{hmMix,.3f},{rsMode,2},{rsSize,500},{rsMix,.15f},{dlTime,500},{dlFb,.5f},{dlPP,1},{dlMix,.3f},{rvSize,.95f},{rvMix,.5f}}, true);
  add(L, M, "Orange Nebula",        {{gOrder,1},{drvType,3},{drvAmt,.35f},{fltType,3},{fltCut,1500},{fltRes,.5f},{fltLfo,.5f},{fltRate,.4f},{modType,0},{modFreq,660},{modDepth,.4f},{modFm,.3f},{phStages,3},{phMix,.5f},{chType,1},{chFb,.5f},{chMix,.4f},{hmA,19},{hmB,5},{hmMix,.35f},{rsMode,5},{rsSize,180},{rsRand,.5f},{rsMix,.3f},{dlTime,420},{dlFb,.55f},{dlWob,.5f},{dlMix,.35f},{rvSize,.85f},{rvMix,.4f}}, true);
  add(L, M, "Rusty Spaceship",      {{gOrder,2},{drvType,4},{drvAmt,.35f},{fltType,0},{fltCut,800},{fltRes,.7f},{fltEnv,.5f},{modType,4},{modRate,6},{modDepth,.5f},{phStages,0},{phFb,.6f},{phMix,.5f},{chType,2},{chDepth,.7f},{chMix,.6f},{hmA,-7},{hmB,-12},{hmMix,.4f},{rsMode,1},{rsSize,260},{rsMix,.35f},{dlTime,260},{dlFb,.6f},{dlWob,.8f},{dlMix,.4f},{rvSize,.75f},{rvMix,.35f}}, true);
  add(L, M, "Basement Hermit",      {{gOrder,3},{drvType,0},{drvAmt,.5f},{fltType,1},{fltCut,1800},{fltRes,.4f},{modType,3},{modRate,.5f},{modDepth,.7f},{phStages,2},{phMix,.4f},{chType,3},{chMix,.5f},{hmA,-12},{hmB,3},{hmMix,.45f},{rsMode,0},{rsSize,200},{rsHold,3},{rsMix,.3f},{dlTime,330},{dlFb,.5f},{dlMix,.3f},{rvSize,.9f},{rvMix,.45f}}, true);
  add(L, M, "Wookiee Roar",         {{gOrder,0},{drvType,1},{drvAmt,.75f},{drvTone,.35f},{fltType,0},{fltCut,500},{fltRes,.6f},{fltEnv,.7f},{modType,0},{modFreq,90},{modDepth,.6f},{modFm,.6f},{phStages,3},{phMix,.4f},{chType,1},{chMix,.3f},{hmA,-12},{hmB,-24},{hmMix,.55f},{rsMode,4},{rsSize,400},{rsMix,.25f},{dlTime,180},{dlFb,.35f},{dlMix,.2f},{rvSize,.6f},{rvMix,.25f}}, true);
  add(L, M, "Death Star Choir",     {{gOrder,0},{drvType,3},{drvAmt,.3f},{fltType,1},{fltCut,3500},{fltRes,.3f},{modType,1},{modFreq,110},{modDepth,.3f},{phStages,3},{phMix,.5f},{chType,3},{chDepth,.8f},{chMix,.7f},{hmA,3},{hmB,10},{hmMix,.6f},{rsMode,2},{rsSize,600},{rsMix,.2f},{dlTime,700},{dlFb,.55f},{dlPP,1},{dlMix,.35f},{rvSize,1},{rvDamp,.25f},{rvMix,.6f}}, true);
  add(L, M, "Dark Side Breath",     {{gOrder,1},{drvType,2},{drvAmt,.55f},{fltType,0},{fltCut,350},{fltRes,.65f},{fltLfo,.4f},{fltRate,.2f},{modType,2},{modRate,.3f},{modDepth,.5f},{phStages,2},{phRate,.1f},{phMix,.5f},{chType,0},{chMix,.4f},{hmA,-5},{hmB,-12},{hmMix,.5f},{rsMode,1},{rsSize,450},{rsMix,.3f},{dlTime,640},{dlFb,.6f},{dlWob,.6f},{dlMix,.4f},{rvSize,.9f},{rvMix,.5f}}, true);

  // ================================================================= WEIRD / INSANE
  const char* W = "6 Weird & Unhinged";
  add(L, W, "Infinite Spiral",      {{dlOn,1},{dlTime,220},{dlFb,1.05f},{dlTone,.4f},{dlWob,.5f},{dlMix,.6f},{fltOn,1},{fltType,3},{fltCut,1200},{fltRes,.7f},{fltLfo,.7f},{fltRate,.7f}});
  add(L, W, "Self-Osc Whistle",     {{fltOn,1},{fltType,0},{fltCut,1800},{fltRes,.98f},{fltEnv,.4f},{rvOn,1},{rvSize,.6f},{rvMix,.3f}});
  add(L, W, "Reverse Cathedral",    {{rsOn,1},{rsMode,1},{rsSize,900},{rsHold,1},{rsMix,.8f},{rvOn,1},{rvSize,1},{rvMix,.6f},{hmOn,1},{hmA,12},{hmB,7},{hmMix,.4f}});
  add(L, W, "Glitch Dice",          {{rsOn,1},{rsMode,5},{rsSize,60},{rsHold,1},{rsRand,1},{rsMix,1},{drvOn,1},{drvType,4},{drvAmt,.5f},{modOn,1},{modType,4},{modRate,12},{modDepth,.6f}});
  add(L, W, "Pitch Spiral Down",    {{hmOn,1},{hmA,-12},{hmB,-24},{hmMix,.8f},{dlOn,1},{dlTime,260},{dlFb,.8f},{dlMix,.6f},{drvOn,1},{drvType,3},{drvAmt,.5f}});
  add(L, W, "Phase Tornado",        {{phOn,1},{phStages,3},{phRate,6},{phDepth,1},{phFb,.9f},{phMix,1},{chOn,1},{chType,1},{chRate,.07f},{chDepth,1},{chFb,.85f},{chMix,.6f},{fltOn,1},{fltType,3},{fltCut,2500},{fltRes,.6f}});
  add(L, W, "Ring Insanity",        {{modOn,1},{modType,0},{modFreq,1400},{modDepth,1},{modFm,1},{modRate,7},{hmOn,1},{hmA,24},{hmB,-5},{hmMix,.5f},{rvOn,1},{rvSize,.8f},{rvMix,.4f}});
  add(L, W, "Frozen Moment",        {{rvOn,1},{rvSize,.9f},{rvFreeze,1},{rvMix,.7f},{hmOn,1},{hmA,12},{hmB,7},{hmMix,.4f}});

  // ================================================================= SINGLES
  const char* S;
  S = "7 Single - Drive";
  add(L, S, "Warm Tube Push",       {{drvOn,1},{drvType,0},{drvAmt,.35f},{drvTone,.5f}});
  add(L, S, "Fuzz Wall",            {{drvOn,1},{drvType,1},{drvAmt,.8f},{drvTone,.55f}});
  add(L, S, "Diode Crunch",         {{drvOn,1},{drvType,2},{drvAmt,.55f},{drvTone,.6f}});
  add(L, S, "Sine Folder Scream",   {{drvOn,1},{drvType,3},{drvAmt,.7f},{drvTone,.7f}});
  add(L, S, "8-Bit Rust",           {{drvOn,1},{drvType,4},{drvAmt,.5f},{drvTone,.8f}});
  S = "8 Single - Filter";
  add(L, S, "Ladder Sub Squeeze",   {{fltOn,1},{fltType,0},{fltCut,220},{fltRes,.6f},{fltEnv,.5f}});
  add(L, S, "Auto-Wah Funk",        {{fltOn,1},{fltType,3},{fltCut,700},{fltRes,.6f},{fltEnv,.9f}});
  add(L, S, "LFO Gate Sweep",       {{fltOn,1},{fltType,1},{fltCut,900},{fltRes,.5f},{fltLfo,.8f},{fltRate,2}});
  add(L, S, "Highpass Thin",        {{fltOn,1},{fltType,2},{fltCut,1200},{fltRes,.3f}});
  add(L, S, "Closing Door",         {{fltOn,1},{fltType,0},{fltCut,3000},{fltRes,.3f},{fltEnv,-.8f}});
  S = "9 Single - Modulator";
  add(L, S, "Classic Ring",         {{modOn,1},{modType,0},{modFreq,300},{modDepth,1}});
  add(L, S, "Metallic Bells",       {{modOn,1},{modType,0},{modFreq,1200},{modDepth,.8f},{modFm,.3f},{modRate,2}});
  add(L, S, "Opto Tremolo",         {{modOn,1},{modType,2},{modRate,5},{modDepth,.7f}});
  add(L, S, "Slow Auto Pan",        {{modOn,1},{modType,3},{modRate,.4f},{modDepth,1}});
  add(L, S, "Random Gate",          {{modOn,1},{modType,4},{modRate,9},{modDepth,1}});
  S = "10 Single - Phaser";
  add(L, S, "Mellow 4-Stage",       {{phOn,1},{phStages,0},{phRate,.4f},{phDepth,.6f},{phFb,.2f},{phMix,.6f}});
  add(L, S, "Deep 12-Stage",        {{phOn,1},{phStages,3},{phRate,.25f},{phDepth,.9f},{phFb,.75f},{phMix,.7f}});
  add(L, S, "Slow Jet",             {{phOn,1},{phStages,2},{phRate,.08f},{phDepth,1},{phFb,.6f},{phMix,1}});
  add(L, S, "Fast Rotor",           {{phOn,1},{phStages,1},{phRate,6},{phDepth,.5f},{phFb,.4f},{phMix,.6f}});
  S = "11 Single - Chorus & Flanger";
  add(L, S, "Silky Chorus",         {{chOn,1},{chType,0},{chRate,.7f},{chDepth,.5f},{chMix,.5f}});
  add(L, S, "Jet Flanger",          {{chOn,1},{chType,1},{chRate,.2f},{chDepth,.9f},{chFb,.7f},{chMix,.5f}});
  add(L, S, "Tape Vibrato",         {{chOn,1},{chType,2},{chRate,5},{chDepth,.3f},{chMix,1}});
  add(L, S, "Wide Ensemble",        {{chOn,1},{chType,3},{chRate,.5f},{chDepth,.7f},{chMix,.7f}});
  S = "12 Single - Harmonizer";
  add(L, S, "Octave Up",            {{hmOn,1},{hmA,12},{hmB,12},{hmMix,.6f}});
  add(L, S, "Fifths Stack",         {{hmOn,1},{hmA,7},{hmB,-5},{hmMix,.55f}});
  add(L, S, "Octave Down Sub",      {{hmOn,1},{hmA,-12},{hmB,-24},{hmMix,.6f}});
  add(L, S, "Minor Third Shimmer",  {{hmOn,1},{hmA,3},{hmB,15},{hmMix,.5f}});
  S = "13 Single - Resampler";
  add(L, S, "Stutter 1/8",          {{rsOn,1},{rsMode,0},{rsSize,250},{rsHold,4},{rsMix,.8f}});
  add(L, S, "Reverse Swell",        {{rsOn,1},{rsMode,1},{rsSize,500},{rsHold,1},{rsMix,.8f}});
  add(L, S, "Half-Speed Smear",     {{rsOn,1},{rsMode,2},{rsSize,350},{rsHold,2},{rsMix,.7f}});
  add(L, S, "Tape Stop Drop",       {{rsOn,1},{rsMode,4},{rsSize,700},{rsHold,1},{rsMix,.9f}});
  add(L, S, "Random Slicer",        {{rsOn,1},{rsMode,5},{rsSize,120},{rsHold,1},{rsRand,.7f},{rsMix,.9f}});
  S = "14 Single - Delay";
  add(L, S, "Slap 90",              {{dlOn,1},{dlTime,90},{dlFb,.15f},{dlTone,.5f},{dlWob,.1f},{dlMix,.4f}});
  add(L, S, "Dotted Echo",          {{dlOn,1},{dlTime,450},{dlFb,.45f},{dlTone,.45f},{dlMix,.35f}});
  add(L, S, "Ping-Pong Space",      {{dlOn,1},{dlTime,380},{dlFb,.55f},{dlPP,1},{dlMix,.4f}});
  add(L, S, "Tape Wobble Dub",      {{dlOn,1},{dlTime,380},{dlFb,.7f},{dlTone,.3f},{dlWob,.7f},{dlMix,.45f}});
  S = "15 Single - Reverb";
  add(L, S, "Small Wood Room",      {{rvOn,1},{rvSize,.25f},{rvDamp,.6f},{rvMix,.25f}});
  add(L, S, "Tube Hall",            {{rvOn,1},{rvSize,.7f},{rvDamp,.45f},{rvMix,.35f}});
  add(L, S, "Cathedral",            {{rvOn,1},{rvSize,.95f},{rvDamp,.3f},{rvMix,.5f}});
  add(L, S, "Frozen Wash",          {{rvOn,1},{rvSize,.9f},{rvFreeze,1},{rvMix,.6f}});

  // ================================================================= PROCEDURAL
  for (int i = 0; i < 64; ++i) {
    const uint32_t seed = 1000u + (uint32_t)i * 7919u;
    L.push_back(makeRandom(seed, false, "16 Chaos Multi (all stages)", genName("Chaos", i, seed + 5u)));
  }
  for (int i = 0; i < 40; ++i) {
    const uint32_t seed = 9000u + (uint32_t)i * 104729u;
    L.push_back(makeRandom(seed, true, "17 Chaos Single (1-2 stages)", genName("Lab", i, seed + 9u)));
  }
  return L;
}

} // namespace

namespace sky {

const std::vector<Preset>& allPresets() {
  static const std::vector<Preset> p = build();
  return p;
}

Preset randomPreset(uint32_t seed, bool single) {
  return makeRandom(seed, single, "Random", single ? "Dice (single)" : "Dice (multi)");
}

} // namespace sky

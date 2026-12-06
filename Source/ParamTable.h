#pragma once
// Single source of truth for every parameter. Pure C++ (no JUCE) so it can be unit-tested.
#include <vector>
#include <cstddef>

namespace sky {

// F(enum,id,name,min,max,default,skew,step)  B(enum,id,name,default)  C(enum,id,name,"a|b|c",default)
#define SKY_PARAMS(F,B,C) \
 F(gIn,"gain_in","Input",-24.f,24.f,0.f,1.f,0.1f) \
 F(gOut,"gain_out","Output",-24.f,12.f,0.f,1.f,0.1f) \
 F(gMix,"mix","Dry/Wet",0.f,1.f,1.f,1.f,0.001f) \
 C(gOrder,"order","Chain Order","Classic|Resample First|Filter First|Time First",0) \
 B(drvOn,"drv_on","Drive On",0) \
 C(drvType,"drv_type","Drive Type","Moog OD|Fuzz|Diode|Folder|Crusher",0) \
 F(drvAmt,"drv_amt","Drive",0.f,1.f,0.3f,1.f,0.001f) \
 F(drvTone,"drv_tone","Drive Tone",0.f,1.f,0.6f,1.f,0.001f) \
 B(fltOn,"flt_on","Filter On",0) \
 C(fltType,"flt_type","Filter Type","Ladder 24|Ladder 12|Highpass|Bandpass",0) \
 F(fltCut,"flt_cut","Cutoff",20.f,18000.f,1200.f,0.3f,0.1f) \
 F(fltRes,"flt_res","Resonance",0.f,1.f,0.2f,1.f,0.001f) \
 F(fltEnv,"flt_env","Env Amount",-1.f,1.f,0.f,1.f,0.001f) \
 F(fltLfo,"flt_lfo","Filter LFO",0.f,1.f,0.f,1.f,0.001f) \
 F(fltRate,"flt_rate","Filter LFO Rate",0.05f,20.f,0.5f,0.4f,0.01f) \
 B(modOn,"mod_on","Modulator On",0) \
 C(modType,"mod_type","Mod Type","Ring|AM|Tremolo|Autopan|S&H Gate",0) \
 F(modRate,"mod_rate","Mod Rate",0.05f,30.f,4.f,0.4f,0.01f) \
 F(modFreq,"mod_freq","Mod Carrier",20.f,4000.f,440.f,0.35f,0.1f) \
 F(modDepth,"mod_depth","Mod Depth",0.f,1.f,0.5f,1.f,0.001f) \
 F(modFm,"mod_fm","Mod Warp",0.f,1.f,0.f,1.f,0.001f) \
 B(phOn,"ph_on","Phaser On",0) \
 C(phStages,"ph_stages","Phaser Stages","4|6|8|12",0) \
 F(phRate,"ph_rate","Phaser Rate",0.05f,10.f,0.5f,0.4f,0.01f) \
 F(phDepth,"ph_depth","Phaser Depth",0.f,1.f,0.7f,1.f,0.001f) \
 F(phFb,"ph_fb","Phaser Feedback",-0.95f,0.95f,0.3f,1.f,0.001f) \
 F(phMix,"ph_mix","Phaser Mix",0.f,1.f,0.6f,1.f,0.001f) \
 B(chOn,"ch_on","Chorus On",0) \
 C(chType,"ch_type","Chorus Type","Chorus|Flanger|Vibrato|Ensemble",0) \
 F(chRate,"ch_rate","Chorus Rate",0.05f,10.f,0.8f,0.4f,0.01f) \
 F(chDepth,"ch_depth","Chorus Depth",0.f,1.f,0.5f,1.f,0.001f) \
 F(chFb,"ch_fb","Chorus Feedback",0.f,0.9f,0.3f,1.f,0.001f) \
 F(chMix,"ch_mix","Chorus Mix",0.f,1.f,0.5f,1.f,0.001f) \
 B(hmOn,"hm_on","Harmonizer On",0) \
 F(hmA,"hm_a","Voice A",-24.f,24.f,7.f,1.f,0.01f) \
 F(hmB,"hm_b","Voice B",-24.f,24.f,-12.f,1.f,0.01f) \
 F(hmMix,"hm_mix","Harm Mix",0.f,1.f,0.5f,1.f,0.001f) \
 B(rsOn,"rs_on","Resampler On",0) \
 C(rsMode,"rs_mode","Resampler Mode","Stutter|Reverse|Half Speed|Double Speed|Tape Stop|Random",0) \
 F(rsSize,"rs_size","Chunk Size",20.f,1000.f,250.f,0.5f,1.f) \
 F(rsHold,"rs_hold","Repeats",1.f,8.f,2.f,1.f,1.f) \
 F(rsRand,"rs_rand","Chaos",0.f,1.f,0.f,1.f,0.001f) \
 F(rsMix,"rs_mix","Resampler Mix",0.f,1.f,0.6f,1.f,0.001f) \
 B(dlOn,"dl_on","Delay On",0) \
 F(dlTime,"dl_time","Delay Time",1.f,2000.f,350.f,0.4f,0.1f) \
 F(dlFb,"dl_fb","Delay Feedback",0.f,1.1f,0.4f,1.f,0.001f) \
 F(dlTone,"dl_tone","Delay Tone",0.f,1.f,0.5f,1.f,0.001f) \
 F(dlWob,"dl_wob","Tape Wobble",0.f,1.f,0.2f,1.f,0.001f) \
 B(dlPP,"dl_pp","Ping-Pong",0) \
 F(dlMix,"dl_mix","Delay Mix",0.f,1.f,0.35f,1.f,0.001f) \
 B(rvOn,"rv_on","Reverb On",0) \
 F(rvSize,"rv_size","Reverb Size",0.f,1.f,0.6f,1.f,0.001f) \
 F(rvDamp,"rv_damp","Reverb Damping",0.f,1.f,0.5f,1.f,0.001f) \
 B(rvFreeze,"rv_freeze","Reverb Freeze",0) \
 F(rvMix,"rv_mix","Reverb Mix",0.f,1.f,0.3f,1.f,0.001f)

enum Id {
#define F(e,...) e,
#define B(e,...) e,
#define C(e,...) e,
  SKY_PARAMS(F,B,C)
#undef F
#undef B
#undef C
  kCount
};

struct Def {
  const char* id; const char* name;
  float min, max, def, skew, step;
  int kind; // 0 float, 1 bool, 2 choice
  const char* choices;
};

inline const std::vector<Def>& defs() {
  static const std::vector<Def> d = {
#define F(e,id,nm,mn,mx,df,sk,st) { id, nm, mn, mx, df, sk, st, 0, "" },
#define B(e,id,nm,df) { id, nm, 0.f, 1.f, (float)(df), 1.f, 1.f, 1, "" },
#define C(e,id,nm,ch,df) { id, nm, 0.f, 0.f, (float)(df), 1.f, 1.f, 2, ch },
    SKY_PARAMS(F,B,C)
#undef F
#undef B
#undef C
  };
  return d;
}

inline int choiceCount(const char* s) { int n = 1; for (; *s; ++s) if (*s == '|') ++n; return n; }

struct Settings {
  float v[kCount];
  float operator[](int i) const { return v[i]; }
};

} // namespace sky

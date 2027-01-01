#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "lv2/core/lv2.h"
#include "lv2/atom/atom.h"
#include "lv2/atom/util.h"

enum VoiceType { KICK, SNARE, HIHAT, TOM, CLAP, SUB808 };

static const char* URIS[] = {
    "https://github.com/AsierT/drumsynth#kick",
    "https://github.com/AsierT/drumsynth#snare",
    "https://github.com/AsierT/drumsynth#hihat",
    "https://github.com/AsierT/drumsynth#tom",
    "https://github.com/AsierT/drumsynth#clap",
    "https://github.com/AsierT/drumsynth#sub808",
};

#if defined(DRUMSYNTH_SINGLE_INDEX) && DRUMSYNTH_SINGLE_INDEX != 5
#define DRUMSYNTH_HAS_GLIDE_PORT 0
#else
#define DRUMSYNTH_HAS_GLIDE_PORT 1
#endif

enum PortIndex : uint32_t {
#ifdef DRUMSYNTH_INSERT_PORTS
  IN_L = 0, IN_R, OUT_L, OUT_R, PITCH, OCTAVE, TONE, AMP_ATTACK, AMP_DECAY, AMP_RELEASE,
  FILTER_TYPE, CUTOFF, RESONANCE, DRIVE, FILT_ENV_AMT, FILT_ATTACK, FILT_DECAY,
  FILT_RELEASE, DIST_TYPE, DIST_MIX,
#if DRUMSYNTH_HAS_GLIDE_PORT
  GLIDE,
#endif
  MIDI_IN
#else
  OUT_L = 0, OUT_R, PITCH, OCTAVE, TONE, AMP_ATTACK, AMP_DECAY, AMP_RELEASE,
  FILTER_TYPE, CUTOFF, RESONANCE, DRIVE, FILT_ENV_AMT, FILT_ATTACK, FILT_DECAY,
  FILT_RELEASE, DIST_TYPE, DIST_MIX, GLIDE, MIDI_IN
#endif
};

#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 1 || DRUMSYNTH_SINGLE_INDEX == 2 || DRUMSYNTH_SINGLE_INDEX == 3 || DRUMSYNTH_SINGLE_INDEX == 4)
struct Hit {
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 5)
// One slot per MIDI channel and key. Zero is the empty link.
struct Key { uint16_t older, newer; };
struct Plugin {
  VoiceType type;
  float sr;
#else
struct Plugin {
  VoiceType type;
  float sr;
#endif
  float phase;
  float freq;
  float target_freq;
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 0)
  // Kick only: excess frequency ratio, independent of both level envelopes.
  float kick_sweep, kick_decay;
  uint32_t midi_type;
#endif
  float amp_target;
  float filt_target;
  float amp_env;
  float filt_env;
  float filt_lp;
  float filt_bp;
  float age;
  float declick;
  uint32_t noise;
  uint8_t amp_attacking;
  uint8_t filt_attacking;

#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 1)
  float overtone, body, ring, wires;
  float body_decay, ring_decay, wire_decay;
  float low, high, slow, fast, normalize;
};

struct Plugin : Hit {
  VoiceType type;
  float sr;
  Hit outgoing;
  uint32_t midi_type;
  float fade, head_gain, wire_gain;
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 2)
  float z1[2], z2[2], energy[2];
};

struct Band { float gain, a1, a2, decay, level; };
struct Plugin : Hit {
  Band band[2];
  VoiceType type;
  float sr;
  Hit outgoing;
  uint32_t midi_type;
  float fade;
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 3)
  float rim_phase, upper_phase, rim, upper, bend;
};

struct Plugin : Hit {
  float step, rim_decay, upper_decay, tension_decay, brightness;
  VoiceType type;
  float sr;
  Hit outgoing;
  uint32_t midi_type;
  float fade;
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 4)
  float start[4], z1[2], z2[2], tail;
};

struct Band { float gain, a1, a2; };
struct Plugin : Hit {
  Band band[2];
  float diffuse_decay;
  VoiceType type;
  float sr;
  Hit outgoing;
  uint32_t midi_type;
  float fade;
#endif
  const float *in_l, *in_r;
  float *out_l, *out_r;
  const float *tone, *pitch, *octave, *amp_attack, *amp_decay, *amp_release;
  const float *filt_attack, *filt_decay, *filt_release, *cutoff, *filt_env_amt, *filter_type;
  const float *resonance, *drive, *glide, *dist_type, *dist_mix;
  const LV2_Atom_Sequence* midi_in;
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 5)
  uint32_t midi_type, remaining;
  double sliding, factor;
  Key keys[16*128+1];
  uint16_t last;
#endif
};

static constexpr float kPi = 3.14159265358979323846f;
static constexpr float kTwoPi = 2.0f * kPi;
static constexpr float kRefSampleRate = 48000.0f;

static bool finite_float(float x) {
  return __builtin_isfinite(x);
}

static bool finite_double(double x) {
  return __builtin_isfinite(x);
}

static float finite_or(float x, float fallback) {
  return finite_float(x) ? x : fallback;
}

static float clamp(float x, float lo, float hi) {
  x = finite_or(x, lo);
  return x < lo ? lo : (x > hi ? hi : x);
}

static float control_value(const float* value, float fallback, float lo, float hi) {
  return clamp(finite_or(value ? *value : fallback, fallback), lo, hi);
}

static float sample_rate(const Plugin* p) {
  return (p && finite_float(p->sr) && p->sr >= 1000.0f && p->sr <= 384000.0f) ? p->sr : kRefSampleRate;
}

static int control_int(const float* value, int fallback, int lo, int hi) {
  const float v = control_value(value, static_cast<float>(fallback), static_cast<float>(lo), static_cast<float>(hi));
  int i = static_cast<int>(v >= 0.0f ? v + 0.5f : v - 0.5f);
  if (i < lo) i = lo;
  if (i > hi) i = hi;
  return i;
}

static float semitone_ratio(float semitones) {
  return finite_or(powf(2.0f, semitones / 12.0f), 1.0f);
}

static float time_coef_ms(const Plugin* p, float ms) {
  const float sr = sample_rate(p);
  ms = clamp(ms, 0.1f, 5000.0f);
  return finite_or(expf(-1.0f / (0.001f * ms * sr)), 0.0f);
}

static float frand(Plugin* p) {
  p->noise = p->noise * 1664525u + 1013904223u;
  return ((p->noise >> 8) & 0xFFFF) / 32768.0f - 1.0f;
}

static float clip(float x) {
  x = finite_or(x, 0.0f);
  const float y = x / (1.0f + fabsf(x));
  return finite_or(y, 0.0f);
}

static float limit_output(float x) {
  return clamp(finite_or(x, 0.0f), -1.0f, 1.0f);
}

static float wrap_positive(float x, float period) {
  if (!finite_float(x) || period <= 0.0f) return 0.0f;
  while (x >= period) x -= period;
  while (x < 0.0f) x += period;
  return x;
}

static void reset_state(Plugin* p) {
  if (!p) return;
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 1 || DRUMSYNTH_SINGLE_INDEX == 2 || DRUMSYNTH_SINGLE_INDEX == 3 || DRUMSYNTH_SINGLE_INDEX == 4)
  static_cast<Hit&>(*p)=Hit{};
  p->outgoing=Hit{};
  p->fade=1.f;
#endif
  p->phase = 0.0f;
  p->freq = 55.0f;
  p->target_freq = 55.0f;
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 0)
  p->kick_sweep=0;
  p->kick_decay=0;
#endif
  p->amp_target = 0.0f;
  p->filt_target = 0.0f;
  p->amp_env = 0.0f;
  p->filt_env = 0.0f;
  p->filt_lp = 0.0f;
  p->filt_bp = 0.0f;
  p->age = 0.0f;
  p->declick = 1.0f;
  p->noise = 0x1234ABCD;
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 5)
  p->remaining=0;
  p->sliding=p->freq;
  p->factor=1;
  p->last=0;
  memset(p->keys,0,sizeof p->keys);
#endif
  p->amp_attacking = 0;
  p->filt_attacking = 0;
}

static void init_plugin(Plugin* p, VoiceType type, float sr) {
  p->type = type;
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 0 || DRUMSYNTH_SINGLE_INDEX == 1 || DRUMSYNTH_SINGLE_INDEX == 2 || DRUMSYNTH_SINGLE_INDEX == 3 || DRUMSYNTH_SINGLE_INDEX == 4 || DRUMSYNTH_SINGLE_INDEX == 5)
  p->midi_type=0;
#endif
  p->sr = sr;
  p->in_l = nullptr;
  p->in_r = nullptr;
  p->out_l = nullptr;
  p->out_r = nullptr;
  p->tone = nullptr;
  p->pitch = nullptr;
  p->octave = nullptr;
  p->amp_attack = nullptr;
  p->amp_decay = nullptr;
  p->amp_release = nullptr;
  p->filt_attack = nullptr;
  p->filt_decay = nullptr;
  p->filt_release = nullptr;
  p->cutoff = nullptr;
  p->filt_env_amt = nullptr;
  p->filter_type = nullptr;
  p->resonance = nullptr;
  p->drive = nullptr;
  p->glide = nullptr;
  p->dist_type = nullptr;
  p->dist_mix = nullptr;
  p->midi_in = nullptr;
  reset_state(p);
}

static void trigger(Plugin* p, float vel = 1.0f) {
  vel = clamp(vel, 0.0f, 1.0f);
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 1)
  if (p->type==SNARE) {
    // Retire one outgoing strike over the existing 1.5 ms attack ramp.
    if (p->fade>=.5f) p->outgoing=static_cast<const Hit&>(*p);
    p->fade=p->outgoing.amp_env>0 ? 0.f : 1.f;
    p->amp_env=p->filt_env=p->filt_lp=p->filt_bp=0;
    p->body=p->ring=p->wires=1;
    p->overtone=p->low=p->high=0;
    const float t=control_value(p->tone,.5f,0,1);
    p->body_decay=time_coef_ms(p,310.f);
    p->ring_decay=time_coef_ms(p,86.f);
    p->wire_decay=time_coef_ms(p,55.f+145.f*t);
    const float sr=sample_rate(p);
    // Difference of two lowpasses. Velocity opens the upper corner.
    const float lo=fminf(850.f+650.f*t,.14f*sr);
    const float hi=fminf(3500.f+vel*8500.f,.44f*sr);
    const float a=p->slow=1.f-expf(-kTwoPi*lo/sr);
    const float b=p->fast=1.f-expf(-kTwoPi*hi/sr);
    // Exact white-noise variance for two correlated one-pole outputs.
    const float variance=(a/(2-a)+b/(2-b)-2*a*b/(a+b-a*b))/3.f;
    p->normalize=1.f/sqrtf(variance);
  }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 2)
  if (p->type==HIHAT) {
    // Retire one outgoing strike over the existing 1.5 ms attack ramp.
    if (p->fade>=.5f) p->outgoing=static_cast<const Hit&>(*p);
    p->fade=p->outgoing.amp_env>0 ? 0.f : 1.f;
    p->amp_env=p->filt_env=p->filt_lp=p->filt_bp=0;
    for(int j=0;j<2;++j) {
      p->energy[j]=1;
      p->z1[j]=p->z2[j]=0;
    }
  }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 3)
  if (p->type==TOM) {
    // Retire one outgoing strike over the existing 1.5 ms attack ramp.
    if (p->fade>=.5f) p->outgoing=static_cast<const Hit&>(*p);
    p->fade=p->outgoing.amp_env>0 ? 0.f : 1.f;
    p->amp_env=p->filt_env=p->filt_lp=p->filt_bp=0;
    p->rim_phase=p->upper_phase=0;
    p->rim=p->upper=1.f;
    p->bend=.18f*vel*vel;
  }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 4)
  if (p->type==CLAP) {
    // Retire one outgoing strike over the existing 1.5 ms attack ramp.
    if (p->fade>=.5f) p->outgoing=static_cast<const Hit&>(*p);
    p->fade=p->outgoing.amp_env>0 ? 0.f : 1.f;
    p->amp_env=p->filt_env=p->filt_lp=p->filt_bp=0;
    // Latch spacing at note-on. Changing Tone cannot repeat a burst.
    const float gap=.010f+.012f*control_value(p->tone,.5f,0,1);
    p->start[0]=0;
    p->start[1]=gap;
    p->start[2]=2.1f*gap;
    p->start[3]=3.4f*gap;
    p->tail=1.f;
    for(int j=0;j<2;j++) p->z1[j]=p->z2[j]=0;
  }
#endif
  p->phase = 0.0f;
  p->age = 0.0f;
  p->declick = 0.0f;
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 0)
  if (p->type==KICK) {
    // Latch Tone for this strike: zero to three octaves, 16..28 ms.
    const float tone=control_value(p->tone,.5f,0,1);
    p->kick_sweep=semitone_ratio(36.f*tone)-1.f;
    p->kick_decay=time_coef_ms(p,16.f+12.f*tone);
    p->noise=0x1234ABCDu;
    p->amp_env=p->filt_env=0;
    p->filt_lp=p->filt_bp=0;
  }
#endif
  p->amp_target = vel;
  p->filt_target = vel;
  p->amp_attacking = 1;
  p->filt_attacking = 1;
}

static void handle_midi(Plugin* p) {
  if (!p->midi_in) return;
  if (p->midi_in->atom.size < 8) return;

  LV2_ATOM_SEQUENCE_FOREACH(p->midi_in, ev) {
    const uint8_t* m = reinterpret_cast<const uint8_t*>(ev + 1);
    if (ev->body.size < 3) continue;
    if ((m[0] & 0xF0) == 0x90 && m[2] > 0) {
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 5)
#else
      if (p->type == SUB808) {
        const float n = static_cast<float>(m[1]);
        const float max_freq = sample_rate(p) * 0.45f;
        p->target_freq = clamp(440.0f * powf(2.0f, (n - 69.0f) / 12.0f), 8.0f, max_freq);
        const float glide = control_value(p->glide, 0.0f, 0.0f, 1.0f);
        if (glide <= 0.0001f || p->amp_env <= 0.0001f) {
          p->freq = p->target_freq;
        }
      }
#endif
      trigger(p, clamp(m[2] / 127.0f, 0.0f, 1.0f));
    }
  }
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 5)
}

static void unlink_key(Plugin* p, uint16_t id) {
  const Key k=p->keys[id];
  if (k.older) p->keys[k.older].newer=k.newer;
  if (k.newer) p->keys[k.newer].older=k.older;
  if (id==p->last) p->last=k.older;
  p->keys[id]={};
}

static void tune(Plugin* p, float glide) {
  const int note=(p->last-1)%128;
  p->target_freq=clamp(440.f*exp2f((note-69)/12.f),8.f,.45f*sample_rate(p));
  if (glide<=.0001f || p->freq==p->target_freq) {
    p->freq=p->target_freq;
    p->remaining=0;
    return;
  }
  // Constant semitone speed. Compute the ratio only on a note change.
  p->remaining=uint32_t((.003+1.8*glide*glide)*sample_rate(p)+.5);
  p->sliding=p->freq;
  p->factor=1.0+expm1f(logf(p->target_freq/p->freq)/p->remaining);
}

static void sub_event(Plugin* p,const uint8_t* m,float glide) {
  const int op=m[0]&240;
  const uint16_t first=1+128*(m[0]&15);
  const uint16_t id=first+m[1];
  if (op==144 && m[2] && p->last && !p->amp_attacking && p->amp_env==0) {
    // Drop stale keys from one-shot sequencers after a completed envelope.
    memset(p->keys,0,sizeof p->keys);
    p->last=0;
  }
  const uint16_t prior=p->last;
  if (op==144 && m[2]) {
    const bool slide=prior && prior!=id && glide>.0001f && p->amp_env>.0001f;
    unlink_key(p,id);
    p->keys[id].older=p->last;
    if (p->last) p->keys[p->last].newer=id;
    p->last=id;
    tune(p,slide ? glide : 0.f);
    if (!slide) trigger(p,m[2]/127.f);
    return;
  }
  if (op==128 || op==144) unlink_key(p,id);
  else if (op==176 && (m[1]==123 || m[1]==120)) {
    for(uint16_t k=first;k<first+128;++k) unlink_key(p,k);
    if (m[1]==120 && prior>=first && prior<first+128 && !p->last) {
      p->amp_env=p->amp_target=0;
      p->amp_attacking=0;
    }
  } else return;
  // Last key released: let the drum envelope finish normally.
  if (prior!=p->last && p->last && glide>.0001f) tune(p,glide);
#endif
}

static float osc(Plugin* p, float t, float pitch_ratio) {
  const float sr = sample_rate(p);
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 2)
  if (p->type==HIHAT) {
    if (p->amp_env<=0 && !p->amp_attacking) return 0;
    float sum=0;
    for(int j=0;j<2;++j) {
      const auto& c=p->band[j];
      // Independent exciters keep level predictable as the bands overlap.
      const float in=c.gain*frand(p);
      const float y=in+p->z1[j];
      p->z1[j]=p->z2[j]-c.a1*y;
      p->z2[j]=-in-c.a2*y;
      sum+=y*p->energy[j]*c.level;
      p->energy[j]*=c.decay;
    }
    return sum;
  }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 3)
  if (p->type==TOM) {
    if (p->amp_env<=0 && !p->amp_attacking) return 0;
    const float delta=p->step*(1.f+p->bend);
    p->bend*=p->tension_decay;
    auto mode=[](float& phase,float step) {
      phase+=step;
      if (phase>=kTwoPi) phase=wrap_positive(phase,kTwoPi);
      // Taper modes nearing Nyquist, retaining phase while inaudible.
      const float u=clamp((.48f-step/kTwoPi)/.08f,0.f,1.f);
      return sinf(phase)*u*u*(3.f-2.f*u);
    };
    const float body=mode(p->phase,delta);
    const float rim=mode(p->rim_phase,1.59f*delta);
    const float upper=mode(p->upper_phase,2.14f*delta);
    const float t=p->brightness;
    const float y=(.95f-.15f*t)*body+(.12f+.35f*t)*p->rim*rim
                 +(.05f+.25f*t)*p->upper*upper;
    p->rim*=p->rim_decay;
    p->upper*=p->upper_decay;
    return y;
  }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 4)
  if (p->type==CLAP) {
    if (p->amp_env<=0 && !p->amp_attacking) return 0;
    const int k=(p->age>=p->start[1])+(p->age>=p->start[2])+(p->age>=p->start[3]);
    const float elapsed=p->age-p->start[k];
    const float strength[]={1.f,.85f,.74f,.67f};
    const float fall=clamp(1.f-elapsed/.009f,0,1);
    float diffuse=0;
    if (k==3) {
      diffuse=.22f*p->tail*clamp((elapsed-.003f)/.005f,0,1);
      p->tail*=p->diffuse_decay;
    }
    float sum=0;
    for(int j=0;j<2;j++) {
      const auto& c=p->band[j];
      const float in=c.gain*frand(p);
      const float y=in+p->z1[j];
      p->z1[j]=p->z2[j]-c.a1*y;
      p->z2[j]=-in-c.a2*y;
      const float rise=clamp((elapsed+1.f/sr)/(j ? .0012f : .00035f),0,1);
      const float direct=rise*fall*strength[k];
      sum+=y*(j ? .48f*direct+.42f*diffuse : .72f*direct+.85f*diffuse);
    }
    return sum;
  }
#endif
  float f0 = 55.0f * pitch_ratio;

#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 0)
  if (p->type == KICK) {
    f0 *= 1.f+p->kick_sweep;
    // Once adding the residual cannot change the float ratio, stay at base.
    p->kick_sweep *= p->kick_decay;
    if (1.f+p->kick_sweep==1.f) p->kick_sweep=0;
  }
#else
  if (p->type == KICK) f0 = 55.0f * pitch_ratio;
#endif
  if (p->type == SNARE) f0 = 220.0f * pitch_ratio;
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 2)

  if (p->type == TOM) f0 = 110.0f * pitch_ratio;
  if (p->type == CLAP) f0 = 1200.0f * pitch_ratio * (0.5f + t * 1.7f);
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 3)
  if (p->type == HIHAT) f0 = 2200.0f * pitch_ratio * (1.0f + t * 7.0f);

  if (p->type == CLAP) f0 = 1200.0f * pitch_ratio * (0.5f + t * 1.7f);
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 4)
  if (p->type == HIHAT) f0 = 2200.0f * pitch_ratio * (1.0f + t * 7.0f);
  if (p->type == TOM) f0 = 110.0f * pitch_ratio;

#else
  if (p->type == HIHAT) f0 = 2200.0f * pitch_ratio * (1.0f + t * 7.0f);
  if (p->type == TOM) f0 = 110.0f * pitch_ratio;
  if (p->type == CLAP) f0 = 1200.0f * pitch_ratio * (0.5f + t * 1.7f);
#endif
  if (p->type == SUB808) f0 = p->freq * pitch_ratio;

  f0 = clamp(f0, 1.0f, sr * 0.45f);
  p->phase += (kTwoPi * f0) / sr;
  if (!finite_float(p->phase)) {
    p->phase = 0.0f;
  } else if (p->phase >= kTwoPi || p->phase < 0.0f) {
    p->phase = wrap_positive(p->phase, kTwoPi);
  }

  switch (p->type) {
    case KICK: {
      const float click = (p->age < 0.004f) ? (1.0f - p->age * 250.0f) * t * frand(p) : 0.0f;
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 0)
      // Keep the 4 ms noise transient and phase-lock the second harmonic.
      const float margin=clamp((.5f-2.f*f0/sr)/.05f,0.f,1.f);
      const float harmonic=margin*margin*(3.f-2.f*margin);
      return sinf(p->phase)+.45f*t*harmonic*sinf(2.f*p->phase)+.55f*click;
#else
      return sinf(p->phase + 20.0f * p->amp_env) + 0.45f * t * sinf(2.0f * p->phase) + 0.55f * click;
#endif
    }
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 1)
    case SNARE: {
      if (p->amp_env<=0 && !p->amp_attacking) return 0;
      // The second membrane mode follows the body, not the MIDI key.
      const float upper=1.59f*f0;
      const float band=clamp((.45f-upper/sr)/.05f,0,1);
      p->overtone=wrap_positive(p->overtone+kTwoPi*upper/sr,kTwoPi);
      const float head=.83f*sinf(p->phase)*p->body+
                       .40f*band*band*(3-2*band)*sinf(p->overtone)*p->ring;
      const float white=frand(p);
      p->low+=p->slow*(white-p->low);
      p->high+=p->fast*(white-p->high);
      const float wire=(p->high-p->low)*p->normalize*p->wires;
      p->body*=p->body_decay;
      p->ring*=p->ring_decay;
      p->wires*=p->wire_decay;
      // Equal-power arc, retaining a little of the other component.
      return p->head_gain*head+p->wire_gain*wire;
    }
    case HIHAT:
      return (sinf(p->phase * (1.0f + t * 3.0f)) > 0.0f ? 1.0f : -1.0f) * (0.50f - 0.35f * t) + frand(p) * (0.35f + 1.15f * t);
    case TOM:
      return (1.0f - 0.35f * t) * sinf(p->phase) + 0.45f * t * sinf(2.0f * p->phase) + 0.20f * t * sinf(3.0f * p->phase);
    case CLAP: {
      const float a = p->age;
      const float spread = 0.010f + t * 0.012f;
      float burst = 0.0f;
      if (a < 0.009f) burst += 1.00f - a / 0.009f;
      if (a >= spread && a < spread + 0.010f) burst += 0.85f * (1.0f - (a - spread) / 0.010f);
      if (a >= spread * 2.1f && a < spread * 2.1f + 0.012f) burst += 0.70f * (1.0f - (a - spread * 2.1f) / 0.012f);
      if (a >= spread * 3.4f && a < spread * 3.4f + 0.018f) burst += 0.50f * (1.0f - (a - spread * 3.4f) / 0.018f);
      const float tail = (a < 0.170f) ? (0.28f + 0.45f * t) * (1.0f - a / 0.170f) : 0.0f;
      const float body = frand(p) * (burst + tail);
      const float snap = (sinf(p->phase) > 0.0f ? 1.0f : -1.0f) * burst * (0.08f + 0.14f * t);
      return body + snap;
    }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 2)
    case SNARE:
      return (0.75f - 0.65f * t) * sinf(p->phase) + (0.25f + 1.25f * t) * frand(p);
    case HIHAT: return 0; // Handled before the pitched oscillator.
    case TOM:
      return (1.0f - 0.35f * t) * sinf(p->phase) + 0.45f * t * sinf(2.0f * p->phase) + 0.20f * t * sinf(3.0f * p->phase);
    case CLAP: {
      const float a = p->age;
      const float spread = 0.010f + t * 0.012f;
      float burst = 0.0f;
      if (a < 0.009f) burst += 1.00f - a / 0.009f;
      if (a >= spread && a < spread + 0.010f) burst += 0.85f * (1.0f - (a - spread) / 0.010f);
      if (a >= spread * 2.1f && a < spread * 2.1f + 0.012f) burst += 0.70f * (1.0f - (a - spread * 2.1f) / 0.012f);
      if (a >= spread * 3.4f && a < spread * 3.4f + 0.018f) burst += 0.50f * (1.0f - (a - spread * 3.4f) / 0.018f);
      const float tail = (a < 0.170f) ? (0.28f + 0.45f * t) * (1.0f - a / 0.170f) : 0.0f;
      const float body = frand(p) * (burst + tail);
      const float snap = (sinf(p->phase) > 0.0f ? 1.0f : -1.0f) * burst * (0.08f + 0.14f * t);
      return body + snap;
    }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 3)
    case SNARE:
      return (0.75f - 0.65f * t) * sinf(p->phase) + (0.25f + 1.25f * t) * frand(p);
    case HIHAT:
      return (sinf(p->phase * (1.0f + t * 3.0f)) > 0.0f ? 1.0f : -1.0f) * (0.50f - 0.35f * t) + frand(p) * (0.35f + 1.15f * t);
    case TOM: return 0; // Rendered before the shared oscillator.
    case CLAP: {
      const float a = p->age;
      const float spread = 0.010f + t * 0.012f;
      float burst = 0.0f;
      if (a < 0.009f) burst += 1.00f - a / 0.009f;
      if (a >= spread && a < spread + 0.010f) burst += 0.85f * (1.0f - (a - spread) / 0.010f);
      if (a >= spread * 2.1f && a < spread * 2.1f + 0.012f) burst += 0.70f * (1.0f - (a - spread * 2.1f) / 0.012f);
      if (a >= spread * 3.4f && a < spread * 3.4f + 0.018f) burst += 0.50f * (1.0f - (a - spread * 3.4f) / 0.018f);
      const float tail = (a < 0.170f) ? (0.28f + 0.45f * t) * (1.0f - a / 0.170f) : 0.0f;
      const float body = frand(p) * (burst + tail);
      const float snap = (sinf(p->phase) > 0.0f ? 1.0f : -1.0f) * burst * (0.08f + 0.14f * t);
      return body + snap;
    }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 4)
    case SNARE:
      return (0.75f - 0.65f * t) * sinf(p->phase) + (0.25f + 1.25f * t) * frand(p);
    case HIHAT:
      return (sinf(p->phase * (1.0f + t * 3.0f)) > 0.0f ? 1.0f : -1.0f) * (0.50f - 0.35f * t) + frand(p) * (0.35f + 1.15f * t);
    case TOM:
      return (1.0f - 0.35f * t) * sinf(p->phase) + 0.45f * t * sinf(2.0f * p->phase) + 0.20f * t * sinf(3.0f * p->phase);
    case CLAP: return 0; // Handled before the shared oscillator.
#else
    case SNARE:
      return (0.75f - 0.65f * t) * sinf(p->phase) + (0.25f + 1.25f * t) * frand(p);
    case HIHAT:
      return (sinf(p->phase * (1.0f + t * 3.0f)) > 0.0f ? 1.0f : -1.0f) * (0.50f - 0.35f * t) + frand(p) * (0.35f + 1.15f * t);
    case TOM:
      return (1.0f - 0.35f * t) * sinf(p->phase) + 0.45f * t * sinf(2.0f * p->phase) + 0.20f * t * sinf(3.0f * p->phase);
    case CLAP: {
      const float a = p->age;
      const float spread = 0.010f + t * 0.012f;
      float burst = 0.0f;
      if (a < 0.009f) burst += 1.00f - a / 0.009f;
      if (a >= spread && a < spread + 0.010f) burst += 0.85f * (1.0f - (a - spread) / 0.010f);
      if (a >= spread * 2.1f && a < spread * 2.1f + 0.012f) burst += 0.70f * (1.0f - (a - spread * 2.1f) / 0.012f);
      if (a >= spread * 3.4f && a < spread * 3.4f + 0.018f) burst += 0.50f * (1.0f - (a - spread * 3.4f) / 0.018f);
      const float tail = (a < 0.170f) ? (0.28f + 0.45f * t) * (1.0f - a / 0.170f) : 0.0f;
      const float body = frand(p) * (burst + tail);
      const float snap = (sinf(p->phase) > 0.0f ? 1.0f : -1.0f) * burst * (0.08f + 0.14f * t);
      return body + snap;
    }
#endif
    case SUB808: return sinf(p->phase) + 0.55f * t * sinf(2.0f * p->phase);
  }
  return 0.0f;
}

static float filter(Plugin* p, float x, float cutoff_ctl, float env_amt, int filter_type, float res, float& last_cutoff, float& f) {
  const float sr = sample_rate(p);
  x = finite_or(x, 0.0f);
  if (!finite_float(p->filt_lp)) p->filt_lp = 0.0f;
  if (!finite_float(p->filt_bp)) p->filt_bp = 0.0f;

  float cutoff = cutoff_ctl + p->filt_env * env_amt * 20000.0f;
  cutoff = clamp(cutoff, 0.0f, 20000.0f);
  cutoff = clamp(cutoff, 0.0f, sr * 0.45f);
  if (cutoff != last_cutoff) {
    last_cutoff = cutoff;
    f = clamp(2.0f * sinf(kPi * cutoff / sr), 0.00001f, 0.95f);
  }

  const float damping = clamp(1.55f - res * 1.45f, 0.10f, 1.55f);

  p->filt_lp += f * p->filt_bp;
  float hp = x - p->filt_lp - damping * p->filt_bp;
  p->filt_bp += f * hp;

  p->filt_lp = finite_or(clamp(p->filt_lp, -4.0f, 4.0f), 0.0f);
  p->filt_bp = finite_or(clamp(p->filt_bp, -4.0f, 4.0f), 0.0f);
  hp = finite_or(clamp(hp, -4.0f, 4.0f), 0.0f);

  float y = p->filt_lp;
  if (filter_type == 1) y = hp;
  if (filter_type == 2) y = p->filt_bp * (1.0f + res);
  return finite_or(y, 0.0f);
}

static float distort_signal(Plugin* p, float x, float mix, int t) {
  x = finite_or(x, 0.0f);
  float wet = x;

  if (t == 0) {
    return x;
  } else if (t == 1) {
    wet = tanhf(x * 3.2f);
  } else if (t == 2) {
    wet = clip(x * 6.0f);
  } else if (t == 3) {
    const float k = 20.0f;
    wet = ((1.0f + k) * x) / (1.0f + k * fabsf(x));
  } else if (t == 4) {
    const float a = x + 0.2f * x * x;
    wet = tanhf(a * 2.8f);
  } else {
    float a = x * 4.0f;
    while (a > 1.0f) a = 2.0f - a;
    while (a < -1.0f) a = -2.0f - a;
    wet = tanhf(a * 2.2f);
  }
  return finite_or(x * (1.0f - mix) + wet * mix, 0.0f);
}

static void advance_env(float* env, float* level, uint8_t* attacking, float attack_coef, float decay_coef, float release_coef) {
  float value = clamp(env ? *env : 0.0f, 0.0f, 1.0f);
  float target = clamp(level ? *level : 0.0f, 0.0f, 1.0f);

  if (attacking && *attacking) {
    const float attack_step = clamp(1.0f - attack_coef, 0.00001f, 1.0f);
    value += (target - value) * attack_step;
    if (value >= target * 0.995f || target <= 0.0001f || value >= 0.9999f) {
      value = target;
      *attacking = 0;
    }
  } else {
    value = target;
  }

  target *= (target > 0.2f) ? decay_coef : release_coef;
  target = clamp(target, 0.0f, 1.0f);
  if (target < 0.0001f) target = 0.0f;

  value = clamp(value, 0.0f, 1.0f);
  if (value < 0.0001f && (!attacking || !*attacking)) value = 0.0f;
  if (level) *level = target;
  if (env) *env = value;
}

#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 0 || DRUMSYNTH_SINGLE_INDEX == 1 || DRUMSYNTH_SINGLE_INDEX == 2 || DRUMSYNTH_SINGLE_INDEX == 3 || DRUMSYNTH_SINGLE_INDEX == 4 || DRUMSYNTH_SINGLE_INDEX == 5)
static LV2_Handle instantiate(const LV2_Descriptor* d, double rate, const char*, const LV2_Feature* const* features) {
#else
static LV2_Handle instantiate(const LV2_Descriptor* d, double rate, const char*, const LV2_Feature* const*) {
#endif
  Plugin* p = static_cast<Plugin*>(malloc(sizeof(Plugin)));
  if (!p) return nullptr;

  VoiceType type = KICK;
  if (d && d->URI) {
    for (int i = 0; i < 6; ++i) {
      if (strcmp(d->URI, URIS[i]) == 0) {
        type = static_cast<VoiceType>(i);
        break;
      }
    }
  }

  const float sr = (finite_double(rate) && rate >= 1000.0 && rate <= 384000.0) ? static_cast<float>(rate) : kRefSampleRate;
  init_plugin(p, type, sr);
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 0)
  struct Map {void* handle;uint32_t (*map)(void*,const char*);};
  if (type==KICK) for(auto f=features;f && *f;++f) {
    if ((*f)->data && !strcmp((*f)->URI,"http://lv2plug.in/ns/ext/urid#map")) {
      auto map=static_cast<const Map*>((*f)->data);
      if (map->map) p->midi_type=map->map(map->handle,"http://lv2plug.in/ns/ext/midi#MidiEvent");
    }
  }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 1)
  struct Map {void* handle;uint32_t (*map)(void*,const char*);};
  if (type==SNARE) for(auto f=features;f && *f;++f) {
    if ((*f)->data && !strcmp((*f)->URI,"http://lv2plug.in/ns/ext/urid#map")) {
      auto map=static_cast<const Map*>((*f)->data);
      if (map->map) p->midi_type=map->map(map->handle,"http://lv2plug.in/ns/ext/midi#MidiEvent");
    }
  }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 2)
  struct Map {void* handle;uint32_t (*map)(void*,const char*);};
  if (type==HIHAT) for(auto f=features;f && *f;++f) {
    if ((*f)->data && !strcmp((*f)->URI,"http://lv2plug.in/ns/ext/urid#map")) {
      auto map=static_cast<const Map*>((*f)->data);
      if (map->map) p->midi_type=map->map(map->handle,"http://lv2plug.in/ns/ext/midi#MidiEvent");
    }
  }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 3)
  struct Map {void* handle;uint32_t (*map)(void*,const char*);};
  if (type==TOM) for(auto f=features;f && *f;++f) {
    if ((*f)->data && !strcmp((*f)->URI,"http://lv2plug.in/ns/ext/urid#map")) {
      auto map=static_cast<const Map*>((*f)->data);
      if (map->map) p->midi_type=map->map(map->handle,"http://lv2plug.in/ns/ext/midi#MidiEvent");
    }
  }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 4)
  struct Map {void* handle;uint32_t (*map)(void*,const char*);};
  if (type==CLAP) for(auto f=features;f && *f;++f) {
    if ((*f)->data && !strcmp((*f)->URI,"http://lv2plug.in/ns/ext/urid#map")) {
      auto map=static_cast<const Map*>((*f)->data);
      if (map->map) p->midi_type=map->map(map->handle,"http://lv2plug.in/ns/ext/midi#MidiEvent");
    }
  }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 5)
  struct Map {void* handle;uint32_t (*map)(void*,const char*);};
  if (type==SUB808) for(auto f=features;f && *f;++f) {
    if ((*f)->data && !strcmp((*f)->URI,"http://lv2plug.in/ns/ext/urid#map")) {
      auto map=static_cast<const Map*>((*f)->data);
      if (map->map) p->midi_type=map->map(map->handle,"http://lv2plug.in/ns/ext/midi#MidiEvent");
    }
  }
#endif
  return p;
}

static void connect_port(LV2_Handle instance, uint32_t port, void* data) {
  Plugin* p = static_cast<Plugin*>(instance);
  if (!p) return;

  switch (port) {
#ifdef DRUMSYNTH_INSERT_PORTS
    case IN_L: p->in_l = static_cast<const float*>(data); break;
    case IN_R: p->in_r = static_cast<const float*>(data); break;
#endif
    case OUT_L: p->out_l = static_cast<float*>(data); break;
    case OUT_R: p->out_r = static_cast<float*>(data); break;
    case TONE: p->tone = static_cast<const float*>(data); break;
    case PITCH: p->pitch = static_cast<const float*>(data); break;
    case OCTAVE: p->octave = static_cast<const float*>(data); break;
    case AMP_ATTACK: p->amp_attack = static_cast<const float*>(data); break;
    case AMP_DECAY: p->amp_decay = static_cast<const float*>(data); break;
    case AMP_RELEASE: p->amp_release = static_cast<const float*>(data); break;
    case FILT_ATTACK: p->filt_attack = static_cast<const float*>(data); break;
    case FILT_DECAY: p->filt_decay = static_cast<const float*>(data); break;
    case FILT_RELEASE: p->filt_release = static_cast<const float*>(data); break;
    case CUTOFF: p->cutoff = static_cast<const float*>(data); break;
    case FILT_ENV_AMT: p->filt_env_amt = static_cast<const float*>(data); break;
    case FILTER_TYPE: p->filter_type = static_cast<const float*>(data); break;
    case RESONANCE: p->resonance = static_cast<const float*>(data); break;
    case DRIVE: p->drive = static_cast<const float*>(data); break;
#if DRUMSYNTH_HAS_GLIDE_PORT
    case GLIDE: p->glide = static_cast<const float*>(data); break;
#endif
    case DIST_TYPE: p->dist_type = static_cast<const float*>(data); break;
    case DIST_MIX: p->dist_mix = static_cast<const float*>(data); break;
    case MIDI_IN: p->midi_in = static_cast<const LV2_Atom_Sequence*>(data); break;
  }
}

static void activate(LV2_Handle instance) {
  reset_state(static_cast<Plugin*>(instance));
}

static void run(LV2_Handle instance, uint32_t n) {
  Plugin* p = static_cast<Plugin*>(instance);
  if (!p || !p->out_l || !p->out_r) {
    return;
  }

#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 0)
  if (p->type!=KICK) handle_midi(p);
  const auto* seq=p->type==KICK ? p->midi_in : nullptr;
  size_t bytes=seq && seq->atom.size>=8 ? seq->atom.size-8 : 0;
  const uint8_t* next=bytes ? reinterpret_cast<const uint8_t*>(seq)+sizeof(LV2_Atom)+8 : nullptr;
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 1)
  if (p->type!=SNARE) handle_midi(p);
  else {
    const float angle=.13f+1.31f*control_value(p->tone,.5f,0,1);
    p->head_gain=cosf(angle);
    p->wire_gain=.69f*sinf(angle);
  }
  const auto* seq=p->type==SNARE ? p->midi_in : nullptr;
  size_t bytes=seq && seq->atom.size>=8 ? seq->atom.size-8 : 0;
  const uint8_t* next=bytes ? reinterpret_cast<const uint8_t*>(seq)+sizeof(LV2_Atom)+8 : nullptr;
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 2)
  if (p->type!=HIHAT) handle_midi(p);
  else {
    const float sr=sample_rate(p);
    const float tone=control_value(p->tone,.5f,0,1);
    const int steps=control_int(p->pitch,0,-36,36)+12*control_int(p->octave,0,-3,3);
    const float ratio=semitone_ratio(float(steps));
    const float angle=.24f+1.12f*tone;
    for(int j=0;j<2;++j) {
      // Softly compress extreme transpositions below the Nyquist region.
      const float centre=j ? 8300.f+3400.f*tone : 3300.f+2400.f*tone;
      const float ceiling=.44f*sr;
      const float base=fminf(centre,.38f*sr);
      const float hz=base*ratio/(1.f+(ratio-1.f)*base/ceiling);
      const float w=kTwoPi*hz/sr;
      const float q=j ? 1.55f : 5.2f;
      const float alpha=sinf(w)/(2.f*q);
      const float inv=1.f/(1.f+alpha);
      auto& c=p->band[j];
      // Bandpass noise power is alpha/(1+alpha) for unit variance input.
      c.gain=sqrtf(3.f*alpha*inv);
      c.a1=-2.f*cosf(w)*inv;
      c.a2=(1.f-alpha)*inv;
      c.level=.60f*(j ? sinf(angle) : cosf(angle));
      c.decay=time_coef_ms(p,j ? 215.f : 74.f);
    }
  }
  const auto* seq=p->type==HIHAT ? p->midi_in : nullptr;
  size_t bytes=seq && seq->atom.size>=8 ? seq->atom.size-8 : 0;
  const uint8_t* next=bytes ? reinterpret_cast<const uint8_t*>(seq)+sizeof(LV2_Atom)+8 : nullptr;
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 3)
  if (p->type!=TOM) handle_midi(p);
  else {
    const int steps=control_int(p->pitch,0,-36,36)+12*control_int(p->octave,0,-3,3);
    p->step=kTwoPi*110.f*semitone_ratio(float(steps))/sample_rate(p);
    const float t=p->brightness=control_value(p->tone,.5f,0,1);
    p->rim_decay=time_coef_ms(p,42.f+192.f*t);
    p->upper_decay=time_coef_ms(p,18.f+84.f*t);
    p->tension_decay=time_coef_ms(p,19.f);
  }
  const auto* seq=p->type==TOM ? p->midi_in : nullptr;
  size_t bytes=seq && seq->atom.size>=8 ? seq->atom.size-8 : 0;
  const uint8_t* next=bytes ? reinterpret_cast<const uint8_t*>(seq)+sizeof(LV2_Atom)+8 : nullptr;
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 4)
  if (p->type!=CLAP) handle_midi(p);
  else {
    const float sr=sample_rate(p);
    const int steps=control_int(p->pitch,0,-36,36)+12*control_int(p->octave,0,-3,3);
    const float ratio=semitone_ratio(float(steps));
    for(int j=0;j<2;j++) {
      const float centre=fminf(j ? 4700.f : 1250.f,.38f*sr);
      const float hz=centre*ratio/(1.f+(ratio-1.f)*centre/(.44f*sr));
      const float w=kTwoPi*hz/sr;
      const float alpha=sinf(w)/(2.f*(j ? .93f : 1.65f));
      const float inv=1.f/(1.f+alpha);
      auto& c=p->band[j];
      c.gain=sqrtf(3.f*alpha*inv);
      c.a1=-2.f*cosf(w)*inv;
      c.a2=(1.f-alpha)*inv;
    }
    p->diffuse_decay=time_coef_ms(p,105.f);
  }
  const auto* seq=p->type==CLAP ? p->midi_in : nullptr;
  size_t bytes=seq && seq->atom.size>=8 ? seq->atom.size-8 : 0;
  const uint8_t* next=bytes ? reinterpret_cast<const uint8_t*>(seq)+sizeof(LV2_Atom)+8 : nullptr;
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 5)
  if (p->type!=SUB808) handle_midi(p);
  const auto* seq=p->type==SUB808 ? p->midi_in : nullptr;
  size_t bytes=seq && seq->atom.size>=8 ? seq->atom.size-8 : 0;
  const uint8_t* next=bytes ? reinterpret_cast<const uint8_t*>(seq)+sizeof(LV2_Atom)+8 : nullptr;
#else
  handle_midi(p);
#endif

  // Pitch, filter routing and distortion controls are scalar LV2 ports.
  const float osc_tone = control_value(p->tone, 0.5f, 0.0f, 1.0f);
  const int pitch = control_int(p->pitch, 0, -36, 36);
  const int octave = control_int(p->octave, 0, -3, 3);
  const float pitch_ratio = semitone_ratio(static_cast<float>(pitch + octave * 12));
  const float cutoff_ctl = control_value(p->cutoff, 20000.0f, 0.0f, 20000.0f);
  const float env_amt = control_value(p->filt_env_amt, 0.0f, -1.0f, 1.0f);
  const int filter_type = control_int(p->filter_type, 0, 0, 2);
  const float res = control_value(p->resonance, 0.0f, 0.0f, 0.98f);
  const float mix = control_value(p->dist_mix, 0.0f, 0.0f, 1.0f);
  const int dist_type = control_int(p->dist_type, 0, 0, 5);
  float last_cutoff = -1.f, filter_gain = 0.f;
  const float amp_attack = control_value(p->amp_attack, 0.0f, 0.0f, 1.0f);
  const float amp_decay = control_value(p->amp_decay, 0.0f, 0.0f, 1.0f);
  const float amp_release = control_value(p->amp_release, 0.0f, 0.0f, 1.0f);
  const float filt_attack = control_value(p->filt_attack, 0.0f, 0.0f, 1.0f);
  const float filt_decay = control_value(p->filt_decay, 0.0f, 0.0f, 1.0f);
  const float filt_release = control_value(p->filt_release, 0.0f, 0.0f, 1.0f);
  const float aa = time_coef_ms(p, 0.02f + amp_attack * amp_attack * 250.0f);
  const float ad = time_coef_ms(p, 3.0f + amp_decay * amp_decay * 450.0f);
  const float ar = time_coef_ms(p, 3.0f + amp_release * amp_release * 700.0f);
  const float fa = time_coef_ms(p, 0.02f + filt_attack * filt_attack * 250.0f);
  const float fd = time_coef_ms(p, 4.0f + filt_decay * filt_decay * 500.0f);
  const float fr = time_coef_ms(p, 4.0f + filt_release * filt_release * 900.0f);
  const float drv = 1.0f + control_value(p->drive, 0.0f, 0.0f, 1.0f) * 8.0f;
  const float glide = (p->type == SUB808) ? control_value(p->glide, 0.0f, 0.0f, 1.0f) : 0.0f;
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 5)
#else
  const float glide_ms = 3.0f + glide * glide * 1800.0f;
  const float glide_amt = (glide <= 0.0001f) ? 1.0f : (1.0f - time_coef_ms(p, glide_ms));
#endif
  const float sr = sample_rate(p);
  const float declick_step = 1.0f / (sr * 0.0015f);
  p->amp_env = clamp(p->amp_env, 0.0f, 1.0f);
  p->filt_env = clamp(p->filt_env, 0.0f, 1.0f);
  p->declick = clamp(p->declick, 0.0f, 1.0f);

  for (uint32_t i = 0; i < n; ++i) {
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 0 || DRUMSYNTH_SINGLE_INDEX == 1 || DRUMSYNTH_SINGLE_INDEX == 2 || DRUMSYNTH_SINGLE_INDEX == 3 || DRUMSYNTH_SINGLE_INDEX == 4)
    // Consume ordered LV2 frames without staging or allocating events.
    while (bytes>=sizeof(LV2_Atom_Event)) {
      const auto* ev=reinterpret_cast<const LV2_Atom_Event*>(next);
      if (ev->time.frames>i) break;
      const size_t padded=(size_t(ev->body.size)+7)&~size_t(7);
      if (padded>bytes-sizeof(*ev)) { bytes=0; break; }
      const uint8_t* m=next+sizeof(*ev);
      if (ev->body.size>=3 && (!p->midi_type || ev->body.type==p->midi_type) &&
          (m[0]&240)==144 && m[1]<128 && m[2]>0 && m[2]<128)
        trigger(p,m[2]/127.f);
      next+=sizeof(*ev)+padded;
      bytes-=sizeof(*ev)+padded;
    }
    if (p->type == SUB808) {
      if (!finite_float(p->freq)) p->freq = 55.0f;
      p->freq += (p->target_freq - p->freq) * glide_amt;
      p->freq = clamp(p->freq, 8.0f, sample_rate(p) * 0.45f);
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 5)
    // Consume ordered LV2 frames without staging or allocating events.
    while (bytes>=sizeof(LV2_Atom_Event)) {
      const auto* ev=reinterpret_cast<const LV2_Atom_Event*>(next);
      if (ev->time.frames>i) break;
      const size_t padded=(size_t(ev->body.size)+7)&~size_t(7);
      if (padded>bytes-sizeof(*ev)) { bytes=0; break; }
      const uint8_t* m=next+sizeof(*ev);
      if (ev->body.size>=3 && (!p->midi_type || ev->body.type==p->midi_type) &&
          m[1]<128 && m[2]<128)
        sub_event(p,m,glide);
      next+=sizeof(*ev)+padded;
      bytes-=sizeof(*ev)+padded;
    }
    if (p->remaining) {
      if (glide<=.0001f || --p->remaining==0) {
        p->remaining=0;
        p->freq=p->target_freq;
      } else {
        p->sliding*=p->factor;
        p->freq=float(p->sliding);
      }
#else
    if (p->type == SUB808) {
      if (!finite_float(p->freq)) p->freq = 55.0f;
      p->freq += (p->target_freq - p->freq) * glide_amt;
      p->freq = clamp(p->freq, 8.0f, sample_rate(p) * 0.45f);
#endif
    }

#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 1 || DRUMSYNTH_SINGLE_INDEX == 2 || DRUMSYNTH_SINGLE_INDEX == 3)
    auto render=[&]() {
      advance_env(&p->amp_env, &p->amp_target, &p->amp_attacking, aa, ad, ar);
      advance_env(&p->filt_env, &p->filt_target, &p->filt_attacking, fa, fd, fr);
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 4)
    auto render=[&]() {
      // Preserve the attack setting but start amplitude decay after the group.
      const bool group=p->type==CLAP && p->age<p->start[3]+.006f;
      advance_env(&p->amp_env, &p->amp_target, &p->amp_attacking, aa,
                  group ? 1.f : ad, group ? 1.f : ar);
      advance_env(&p->filt_env, &p->filt_target, &p->filt_attacking, fa, fd, fr);
#else
    advance_env(&p->amp_env, &p->amp_target, &p->amp_attacking, aa, ad, ar);
    advance_env(&p->filt_env, &p->filt_target, &p->filt_attacking, fa, fd, fr);
#endif

#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 1)
      const float raw = osc(p, osc_tone, pitch_ratio);
      const float shaped = filter(p, raw, cutoff_ctl, env_amt, filter_type, res, last_cutoff, filter_gain);
      float y = clip(shaped * drv) * p->amp_env;
      y = distort_signal(p, y, mix, dist_type);
      p->declick = clamp(p->declick + declick_step, 0.0f, 1.0f);
      y *= p->declick;
      y = limit_output(y);

      p->age+=1.f/sr;
      if (!finite_float(p->age) || p->age>10.f) p->age=10.f;
      return y;
    };
    float y=render();
    if (p->type==SNARE && p->fade<1) {
      // Only swap synthesis state. Port addresses always belong to this block.
      const Hit current=static_cast<const Hit&>(*p);
      static_cast<Hit&>(*p)=p->outgoing;
      const float old=render();
      p->outgoing=static_cast<const Hit&>(*p);
      static_cast<Hit&>(*p)=current;
      const float u=p->fade;
      y+=old*(1-u*u*(3-2*u));
      p->fade=fminf(1.f,u+declick_step);
      y=limit_output(y);
    }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 2)
      const float raw = osc(p, osc_tone, pitch_ratio);
      const float shaped = filter(p, raw, cutoff_ctl, env_amt, filter_type, res, last_cutoff, filter_gain);
      float y = clip(shaped * drv) * p->amp_env;
      y = distort_signal(p, y, mix, dist_type);
      p->declick = clamp(p->declick + declick_step, 0.0f, 1.0f);
      y *= p->declick;
      y = limit_output(y);

      p->age+=1.f/sr;
      if (!finite_float(p->age) || p->age>10.f) p->age=10.f;
      return y;
    };
    float y=render();
    if (p->type==HIHAT && p->fade<1) {
      // Only swap synthesis state. Port addresses always belong to this block.
      const Hit current=static_cast<const Hit&>(*p);
      static_cast<Hit&>(*p)=p->outgoing;
      const float old=render();
      p->outgoing=static_cast<const Hit&>(*p);
      static_cast<Hit&>(*p)=current;
      const float u=p->fade;
      y+=old*(1-u*u*(3-2*u));
      p->fade=fminf(1.f,u+declick_step);
      y=limit_output(y);
    }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 3)
      const float raw = osc(p, osc_tone, pitch_ratio);
      const float shaped = filter(p, raw, cutoff_ctl, env_amt, filter_type, res, last_cutoff, filter_gain);
      float y = clip(shaped * drv) * p->amp_env;
      y = distort_signal(p, y, mix, dist_type);
      p->declick = clamp(p->declick + declick_step, 0.0f, 1.0f);
      y *= p->declick;
      y = limit_output(y);

      p->age+=1.f/sr;
      if (!finite_float(p->age) || p->age>10.f) p->age=10.f;
      return y;
    };
    float y=render();
    if (p->type==TOM && p->fade<1) {
      // Only swap synthesis state. Port addresses always belong to this block.
      const Hit current=static_cast<const Hit&>(*p);
      static_cast<Hit&>(*p)=p->outgoing;
      const float old=render();
      p->outgoing=static_cast<const Hit&>(*p);
      static_cast<Hit&>(*p)=current;
      const float u=p->fade;
      y+=old*(1-u*u*(3-2*u));
      p->fade=fminf(1.f,u+declick_step);
      y=limit_output(y);
    }
#elif defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 4)
      const float raw = osc(p, osc_tone, pitch_ratio);
      const float shaped = filter(p, raw, cutoff_ctl, env_amt, filter_type, res, last_cutoff, filter_gain);
      float y = clip(shaped * drv) * p->amp_env;
      y = distort_signal(p, y, mix, dist_type);
      p->declick = clamp(p->declick + declick_step, 0.0f, 1.0f);
      y *= p->declick;
      y = limit_output(y);

      p->age+=1.f/sr;
      if (!finite_float(p->age) || p->age>10.f) p->age=10.f;
      return y;
    };
    float y=render();
    if (p->type==CLAP && p->fade<1) {
      // Only swap synthesis state. Port addresses always belong to this block.
      const Hit current=static_cast<const Hit&>(*p);
      static_cast<Hit&>(*p)=p->outgoing;
      const float old=render();
      p->outgoing=static_cast<const Hit&>(*p);
      static_cast<Hit&>(*p)=current;
      const float u=p->fade;
      y+=old*(1-u*u*(3-2*u));
      p->fade=fminf(1.f,u+declick_step);
      y=limit_output(y);
    }
#else
    const float raw = osc(p, osc_tone, pitch_ratio);
    const float shaped = filter(p, raw, cutoff_ctl, env_amt, filter_type, res, last_cutoff, filter_gain);
    float y = clip(shaped * drv) * p->amp_env;
    y = distort_signal(p, y, mix, dist_type);
    p->declick = clamp(p->declick + declick_step, 0.0f, 1.0f);
    y *= p->declick;
    y = limit_output(y);
#endif

#ifdef DRUMSYNTH_INSERT_PORTS
    const float in_l = p->in_l ? finite_or(p->in_l[i], 0.0f) : 0.0f;
    const float in_r = p->in_r ? finite_or(p->in_r[i], 0.0f) : 0.0f;
    p->out_l[i] = limit_output(in_l + y);
    p->out_r[i] = limit_output(in_r + y);
#else
    p->out_l[i] = y;
    p->out_r[i] = y;
#endif
#if defined(DRUMSYNTH_SINGLE_INDEX) && (DRUMSYNTH_SINGLE_INDEX == 1 || DRUMSYNTH_SINGLE_INDEX == 2 || DRUMSYNTH_SINGLE_INDEX == 3 || DRUMSYNTH_SINGLE_INDEX == 4)
#else
    p->age += 1.0f / sr;
    if (!finite_float(p->age) || p->age > 10.0f) p->age = 10.0f;
#endif
  }
}

static void cleanup(LV2_Handle i) {
  free(i);
}

static const LV2_Descriptor descriptors[] = {
  {URIS[0], instantiate, connect_port, activate, run, nullptr, cleanup, nullptr},
  {URIS[1], instantiate, connect_port, activate, run, nullptr, cleanup, nullptr},
  {URIS[2], instantiate, connect_port, activate, run, nullptr, cleanup, nullptr},
  {URIS[3], instantiate, connect_port, activate, run, nullptr, cleanup, nullptr},
  {URIS[4], instantiate, connect_port, activate, run, nullptr, cleanup, nullptr},
  {URIS[5], instantiate, connect_port, activate, run, nullptr, cleanup, nullptr},
};

extern "C" LV2_SYMBOL_EXPORT const LV2_Descriptor* lv2_descriptor(uint32_t index) {
#ifdef DRUMSYNTH_SINGLE_INDEX
#if DRUMSYNTH_SINGLE_INDEX < 0 || DRUMSYNTH_SINGLE_INDEX > 5
#error "DRUMSYNTH_SINGLE_INDEX must be between 0 and 5"
#endif
  return index == 0 ? &descriptors[DRUMSYNTH_SINGLE_INDEX] : nullptr;
#else
  return index < 6 ? &descriptors[index] : nullptr;
#endif
}

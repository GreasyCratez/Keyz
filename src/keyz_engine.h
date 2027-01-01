// keyz_engine.h - the nine keyboards and mallets of Keyz. SPDX-License-Identifier: MIT
//
//   in -> harmonic bank: a body that follows your hands or is struck like a bar, and tine / mallet partials on each attack
//      -> pickup curve (lopsided, so hard playing barks) -> that instrument's tremolo, phaser, chorus or rotating speaker
//      -> nine_tail.h (chorus, room, tone, bends, level, blend)
#pragma once

#include "nine_tail.h"

namespace key {

using nine::clampf;
using nine::fastSin;

enum VoiceId { kTine, kReed, kPhase, kMarimba, kStage, kTriple, kVibes, kPerc, kSteel };

inline float speedHz(int voice, float x)
{
    if (voice == kPhase) return 0.08f * std::pow(50.0f, x);
    if (voice == kMarimba || voice == kTriple || voice == kSteel) return 0.12f * std::pow(38.0f, x);
    if (voice == kPerc) return 0.7f + 6.1f * x;
    return 1.2f + 8.3f * x;                                       // tremolos
}

class Voices {
public:
    static constexpr double kBright = 2.0;
    static float target(int v) { static const float t[9] = { 0.47f, 0.47f, 0.45f, 0.6f, 0.45f, 0.43f, 0.5f, 0.47f, 0.6f }; return t[v]; }

    void prepare(float fs) { fs_ = fs; reset(); rot_.xover.set(800.0f, 0.707f, fs); }
    void reset()
    {
        rot_.clear(); rot_.xover.set(800.0f, 0.707f, fs_); cho_.clear(); pha_.clear(); ph_ = 0.0f;
        for (nine::AdaaDrive* d : { &pl_, &pr_ }) d->clear();
        o_ = 0.0f;
    }
    float extraDrive() const { return 0.0f; }

    float setup(const nine::Knobs& k, nine::BankCtl& bc)
    {
        using namespace nine;
        const float hit = 0.35f + 1.3f * k.own;                   // STRIKE: how hard the hammer partials speak (50 = stock)
        auto body = [&](float f1, float f2, float f3, float f4, float f5) { bc.bar[d8] = f1; bc.bar[d4] = f2; bc.bar[d223] = f3; bc.bar[d2] = f4; bc.bar[d135] = f5; };
        float perc = 0.6f;
        switch (k.voice)
        {
            case kTine:
                body(1.0f, 0.20f, 0.07f, 0.03f, 0.0f); bc.bar[d16] = 0.95f * k.c1; bc.subLowOnly = true;
                bc.pw[d113] = 0.55f; bc.pw[d1] = 1.0f; bc.pw[d2] = 0.25f; perc = 2.6f * k.c2; bc.percDecay = 0.16f; bc.strike = 0.25f; bc.strikeDecay = 1.1f; break;
            case kReed:
                body(0.80f, 0.34f, 0.42f, 0.14f, 0.20f); bc.pw[d223] = 0.5f; bc.pw[d135] = 0.7f; bc.pw[d113] = 0.4f; perc = 1.1f; bc.percDecay = 0.055f; bc.strike = 0.30f; bc.strikeDecay = 0.65f; break;
            case kPhase:
                body(1.0f, 0.26f, 0.09f, 0.04f, 0.0f); bc.bar[d16] = 0.55f * k.c1; bc.pw[d113] = 0.5f; bc.pw[d1] = 0.9f; perc = 0.3f + 2.0f * k.c1; bc.percDecay = 0.13f; bc.strike = 0.25f; bc.strikeDecay = 1.1f; break;
            case kMarimba:
                body(1.0f, 0.0f, 0.0f, 0.30f, 0.0f); bc.pw[d2] = 0.8f; bc.pw[d1] = 0.9f; bc.pw[d113] = 0.3f; perc = 1.5f; bc.percDecay = 0.028f; bc.strike = 1.0f; bc.strikeDecay = 0.20f; break;
            case kStage:
                body(1.0f, 0.30f, 0.10f, 0.03f, 0.0f); bc.pw[d113] = 0.4f; bc.pw[d1] = 0.7f; perc = 0.9f; bc.percDecay = 0.10f; bc.strike = 0.20f; bc.strikeDecay = 1.3f; break;
            case kTriple:
                body(1.0f, 0.24f, 0.07f, 0.07f, 0.0f); bc.pw[d113] = 0.6f; bc.pw[d1] = 1.0f; perc = 1.7f; bc.percDecay = 0.20f; bc.strike = 0.25f; bc.strikeDecay = 1.2f; break;
            case kVibes:
                body(1.0f, 0.0f, 0.0f, 0.24f, 0.0f); bc.pw[d2] = 0.9f; bc.pw[d1] = 1.0f; perc = 2.4f * k.c1; bc.percDecay = 0.09f; bc.strike = 0.55f; bc.strikeDecay = 1.5f; break;
            case kPerc:
                bc.bar[d16] = 0.55f; body(0.90f, 0.10f + 0.45f * k.c1, 0.05f + 0.30f * k.c1, 0.35f * k.c1, 0.18f * k.c1); bc.bar[d113] = 0.18f * k.c1; bc.bar[d1] = 0.22f * k.c1;
                bc.pw[d223] = 1.0f; bc.pw[d4] = 0.5f; perc = 1.5f; bc.percDecay = 0.16f; break;
            default:
                body(0.85f, 0.75f, 0.34f, 0.18f, 0.10f); bc.pw[d4] = 0.5f; bc.pw[d223] = 0.8f; bc.pw[d135] = 0.7f; perc = 1.2f; bc.percDecay = 0.07f; bc.strike = 1.0f; bc.strikeDecay = 0.38f; break;
        }
        bc.percAmt = perc * hit;
        return k.wet;
    }

    void render(const nine::Knobs& k, const float* /*in*/, const nine::BankOut* bo, float* outL, float* outR, int n)
    {
        const float fs = fs_, hz = speedHz(k.voice, k.c2), spr = k.spread;
        float trem = 0.0f, pan = 0.0f, ch = 0.0f, chHz = hz, rot = 0.0f, ph = 0.0f, bark = 0.35f, bias = 0.30f;
        switch (k.voice)
        {
            case kReed: trem = k.c1; bark = 0.75f; bias = 0.16f; break;
            case kPhase: ph = 0.9f; break;
            case kMarimba: ch = k.c1; bark = 0.0f; break;
            case kStage: trem = k.c1; pan = 1.0f; bark = 0.5f; break;
            case kTriple: ch = 0.15f + 0.85f * k.c1; break;
            case kVibes: trem = k.c2 > 0.01f ? 0.55f : 0.0f; pan = 0.35f; bark = 0.0f; break;
            case kPerc: rot = 0.75f; bark = 0.2f; bias = 0.0f; break;
            case kSteel: ch = k.c1; bark = 0.15f; break;
            default: break;
        }
        const float g = 1.0f + 5.0f * bark, o = bias * bark * 1.5f, back = 1.0f / (1.0f + 0.62f * (g - 1.0f)), rest = o / std::sqrt(1.0f + o * o);
        if (bark > 0.0f && o != o_) { pl_.shift(o - o_); pr_.shift(o - o_); o_ = o; }
        for (int i = 0; i < n; ++i)
        {
            const float s = bo[i].organ + bo[i].perc, side = bo[i].side * spr * 0.5f;
            float l = s + side, r = s - side;
            if (bark > 0.0f) { l = (pl_.tick(l * g + o) - rest) * back; r = (pr_.tick(r * g + o) - rest) * back; }
            if (trem > 0.0f)
            {
                ph_ += hz / fs; if (ph_ >= 1.0f) ph_ -= 1.0f;
                const float a = fastSin(6.2831853f * ph_), sh = a * (1.5f - 0.5f * a * a);
                const float w = pan * spr;
                l *= 1.0f - trem * 0.44f * (1.0f + sh); r *= 1.0f - trem * 0.44f * (1.0f + sh * (1.0f - 2.0f * w));
            }
            if (ph > 0.0f) pha_.tick(l, r, hz, ph, fs);
            if (ch > 0.005f) cho_.tick(l, r, 0.35f + 0.65f * ch, chHz, ch / (1.0f + 0.35f * chHz), 0.0f, fs);
            if (rot > 0.0f) { float a, b; rot_.tick(0.5f * (l + r), 0.5f * (l - r), 3, hz, 0.0f, rot, 0.3f + 0.7f * spr, fs, a, b); l = a; r = b; }
            outL[i] = l; outR[i] = r;
        }
    }

private:
    float fs_ = 44100.0f;
    nine::ModRotary rot_;
    nine::TriChorus cho_;
    nine::Phaser pha_;
    nine::AdaaDrive pl_, pr_;
    float ph_ = 0, o_ = 0;
};

typedef nine::Pedal<Voices, false> Engine;

}  // namespace key

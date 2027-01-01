// dsp_test.cpp - Keyz. SPDX-License-Identifier: MIT
#include "keyz_engine.h"
#include "keyz_params.h"
#include "test_util.h"
using namespace keyp;

static nine::Settings base(int voice = 0)
{
    nine::Settings s; const float d[] = { 0, 0, 100, 50, 50, (float)voice, 1, 50, 50, 0, 0, 0, 0, 0 };
    for (int i = 0; i < 14; ++i) s.v[i] = d[i];
    return s;
}
int main()
{
    const double fs = 44100;
    common<key::Engine>(kVoice, 9, kEngage, kBSlip, kBTines, kBend, base());
    auto e = std::make_unique<key::Engine>();
    e->prepare(fs);
    Buf one; pluck(one, fs, 0, 1.5, 220, 0.3);
    Buf low; pluck(low, fs, 0, 1.5, 98, 0.3);
    Buf chord; for (double f : { 130.81, 164.81, 196.0 }) pluck(chord, fs, 0, 1.2, f, 0.18);
    bool poly = true;
    for (int v = 0; v < 9; ++v)
    {
        nine::Settings s = base(v); s.v[kCtrl1] = v == key::kVibes || v == key::kPerc ? 50.0f : 0.0f;
        Out o = play(*e, s, chord, fs);
        for (double f : { 130.81, 164.81, 196.0 }) { const double t = tone(o.l, fs, 0.05, 0.5, f), g = tone(o.l, fs, 0.05, 0.5, f * 1.0905); if (t < 0.006 || g > 0.5 * t) { poly = false; std::printf("    voice %d, %.0f Hz: %.4f, between %.4f\n", v + 1, f, t, g); } }
    }
    check(poly, "a chord stays a chord on every voice");
    {   // marimba and steel drum are struck: gone while the string still rings
        Buf hold; hold.resize((size_t)(1.5 * fs)); for (size_t i = 0; i < hold.size(); ++i) hold[i] = (float)(0.25 * std::sin(2 * PI * 220 * (double)i / fs) * std::min(1.0, (double)i / 60.0));
        auto fall = [&](int v) { nine::Settings s = base(v); s.v[kCtrl1] = 0; Out o = play(*e, s, hold, fs); return 20 * std::log10(rms(o.l, fs, 1.2, 0.2) / rms(o.l, fs, 0.03, 0.1)); };
        const double m = fall(key::kMarimba), st = fall(key::kSteel), t = fall(key::kTine);
        std::printf("    held note, 1.2 s later: marimba %.1f dB, steel %.1f dB, tine %.1f dB\n", m, st, t);
        check(m < -18 && st < -8 && t > -8, "struck voices decay by themselves, pianos sing on");
    }
    {   // the added bass belongs to low notes only
        nine::Settings a = base(key::kTine), b = a; a.v[kCtrl1] = 0; b.v[kCtrl1] = 100;
        const double l = tone(play(*e, b, low, fs).l, fs, 0.1, 0.5, 49), l0 = tone(play(*e, a, low, fs).l, fs, 0.1, 0.5, 49), h = tone(play(*e, b, one, fs).l, fs, 0.1, 0.5, 110);
        std::printf("    octave below 98 Hz: %.4f (off %.4f), below 220 Hz: %.4f\n", l, l0, h);
        check(l > 0.02 && l0 < 0.2 * l && h < 0.85 * l, "BRIGHT TINE: CTRL 1 adds bass under low notes");
    }
    {   // tremolo rate
        bool ok = true;
        for (int v : { (int)key::kReed, (int)key::kStage, (int)key::kVibes })
        {
            nine::Settings s = base(v); s.v[kCtrl1] = 80; s.v[kCtrl2] = 40; s.v[kSpread] = 60;
            Buf y((size_t)(4 * fs)); for (size_t i = 0; i < y.size(); ++i) y[i] = (float)(0.25 * std::sin(2 * PI * 220 * (double)i / fs));
            Out o = play(*e, s, y, fs); Buf env(o.l.size()); double z = 0; for (size_t i = 0; i < env.size(); ++i) { z += 0.004 * (std::fabs(o.l[i]) - z); env[i] = (float)z; }
            const double hz = key::speedHz(v, 0.4f), t = tone(env, fs, 1, 3, hz), u = tone(env, fs, 1, 3, hz * 1.5);
            if (t < 4 * u) { ok = false; std::printf("    voice %d: %.4f at %.2f Hz, %.4f beside\n", v + 1, t, hz, u); }
        }
        check(ok, "the tremolos run at the speed the knob shows");
    }
    {   // every CTRL does something on every voice
        bool ok = true;
        for (int v = 0; v < 9; ++v) for (int c : { (int)kCtrl1, (int)kCtrl2 })
        {
            nine::Settings a = base(v), b = a; a.v[c] = 10; b.v[c] = 90; const double d = diff(play(*e, a, one, fs).l, play(*e, b, one, fs).l);
            if (d < 0.05) { ok = false; std::printf("    voice %d ctrl %d: %.3f\n", v + 1, c - kCtrl1 + 1, d); }
        }
        check(ok, "CTRL 1 and CTRL 2 both work on all nine voices");
    }
    std::printf("Keyz DSP tests: %s (%d failures)\n", fails ? "FAIL" : "PASS", fails);
    return fails ? 1 : 0;
}

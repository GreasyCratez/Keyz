// Keyz.cpp - Keyz: nine electric pianos, mallets and organs played by whatever goes in. An effect for standalone MPCs.
//
// SPDX-License-Identifier: MIT
//
// DRY and KEYS set the blend; VOICE picks one of nine keyboards; CTRL 1 and CTRL 2 do one thing each per voice (bass, tine,
// tremolo, phaser, chorus, rotor). Ours: Tone, Strike, Drive, Attack, Chorus, Space, Spread and a BENT page.
// The sound is in keyz_engine.h, everything after the voice in nine_tail.h.

#include "mpc_plugin.h"
#include "gc_preset_report.h"
#include "keyz_engine.h"
#include "keyz_params.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

using namespace keyp;

class Keyz : public mpc::Plugin
{
public:
    Keyz() : mpc::Plugin(makeInfo())
    {
        using namespace mpc;
        auto knob = [&](const char* id, const char* name, float def) { addParam(floatParam(id, name, 0.0f, 100.0f, def, "", 0)); };
        addParam(floatParam("level", "Level", -24.0f, 12.0f, 0.0f, "", 1));
        knob("dry", "Dry", 25);
        knob("keys", "Keys", 85);
        knob("ctrl1", "Ctrl 1", 50);
        knob("ctrl2", "Ctrl 2", 50);
        addParam(choiceParam("voice", "Voice", { "Bright Tine", "Reed", "Phase Case", "Marimba", "Stage 88", "Tri Chorus", "Vibes", "Perc Organ", "Steel Drum" }, 0));
        addParam(boolParam("engage", "Engage", true));
        knob("tone", "Tone", 50);
        knob("strike", "Strike", 50);
        knob("drive", "Drive", 0);
        knob("attack", "Attack", 0);
        knob("chorus", "Chorus", 0);
        knob("space", "Space", 12);
        knob("spread", "Spread", 60);
        // BENT: nothing below does anything until Bend is on
        knob("b_slip", "Slip", 0);
        knob("b_bleed", "Bleed", 0);
        knob("b_crack", "Crack", 0);
        knob("b_clock", "Clock", 0);
        knob("b_hum", "Hum", 0);
        knob("b_cross", "Cross", 0);
        addParam(choiceParam("b_tines", "Tines", { "Stock", "Worn", "Hot" }, 0));
        addParam(boolParam("b_bend", "Bend", false));
        if (numParams() != kNumParams) mpc::log("Keyz: parameter count mismatch");
        engine_.reset(new key::Engine());
        addPrograms();
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        pendingFs_.store(sampleRate > 1000.0 ? sampleRate : 44100.0, std::memory_order_release);
        resetPending_.store(true, std::memory_order_release);
    }

    void reset() override { resetPending_.store(true, std::memory_order_release); }

    void process(mpc::ProcessContext& ctx) override
    {
        nine::Settings s;
        for (int i = 0; i < kNumParams; ++i) s.v[i] = get(i);
        engine_->set(s);
        const double newFs = pendingFs_.exchange(0.0, std::memory_order_acq_rel);
        if (newFs > 0.0) { engine_->prepare(newFs); resetPending_.store(false, std::memory_order_release); }
        else if (resetPending_.exchange(false, std::memory_order_acq_rel)) engine_->reset();

        const float* inL = ctx.inputs[0];
        const float* inR = ctx.numInputs > 1 ? ctx.inputs[1] : ctx.inputs[0];
        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : ctx.outputs[0];
        engine_->process(inL, inR, outL, outR, ctx.numFrames);
    }

    bool formatValue(int index, float v, std::string& out) override
    {
        char buf[40];
        auto pct = [&](float x) { std::snprintf(buf, sizeof buf, "%d %%", (int)std::lround(x)); return std::string(buf); };
        auto say = [&](const char* f, double x) { std::snprintf(buf, sizeof buf, f, x); return std::string(buf); };
        const float u = v * 0.01f;
        switch (index)
        {
            case kLevel: out = say("%+.1f dB", v); return true;
            case kVoice: case kEngage: case kBTines: return false;
            case kTone:
                if (std::fabs(v - 50.0f) < 1.5f) { out = "Flat"; return true; }
                std::snprintf(buf, sizeof buf, "%s %d", v < 50.0f ? "Dark" : "Bright", (int)std::lround(std::fabs(v - 50.0f) * 2.0f));
                out = buf; return true;
            case kAttack: out = say("%.0f ms", (0.003 + 0.45 * u * u) * 1000.0); return true;
            case kStrike: out = pct(v); return true;
            case kCtrl2:                                          // the text follows the voice: a speed everywhere but on BRIGHT TINE
            {
                const int voice = (int)std::lround(get(kVoice));
                if (voice == key::kTine) { out = pct(v); return true; }
                if (voice == key::kVibes && u <= 0.01f) { out = "Off"; return true; }
                out = say("%.2f Hz", key::speedHz(voice, u)); return true;
            }
            case kBend: return false;
            default: out = v < 0.5f ? "Off" : pct(v); return true;
        }
    }

private:
    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo i;
        i.name = "Keyz";
        i.vendor = "GreasyCratez";
        i.uniqueId = MPC_FOURCC('K', 'e', 'y', 'z');
        i.version = 1000;
        i.isInstrument = false;
        i.numInputs = 2;
        i.numOutputs = 2;
        i.sendsMidi = false;
        i.wantsMidi = false;
        i.tailSamples = 0;
        return i;
    }

    void addPrograms()
    {
        std::vector<float> def((size_t)numParams());
        for (int i = 0; i < numParams(); ++i) def[(size_t)i] = param(i).def;
        struct KV { int p; float v; };
        auto prog = [&](const char* name, std::initializer_list<KV> kv) {
            std::vector<float> v = def;
            for (const KV& x : kv) v[(size_t)x.p] = x.v;
            addProgram(name, v);
        };
        prog("Init", {});
        prog("Studio Tine", { { kVoice, 0 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 30 }, { kCtrl2, 70 }, { kChorus, 30 }, { kSpace, 15 } });
        prog("Left Hand Bass", { { kVoice, 0 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 85 }, { kCtrl2, 40 } });
        prog("Glass Tine", { { kVoice, 0 }, { kDry, 10 }, { kKeys, 95 }, { kCtrl1, 10 }, { kCtrl2, 95 }, { kSpace, 35 } });
        prog("Ballad Tine", { { kVoice, 0 }, { kDry, 0 }, { kKeys, 95 }, { kCtrl1, 35 }, { kCtrl2, 62 }, { kChorus, 55 }, { kSpace, 45 } });
        prog("Reed Sway", { { kVoice, 1 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 55 }, { kCtrl2, 45 } });
        prog("Dry Reed", { { kVoice, 1 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 0 }, { kCtrl2, 40 }, { kDrive, 15 } });
        prog("Growling Reed", { { kVoice, 1 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 25 }, { kCtrl2, 35 }, { kDrive, 55 } });
        prog("Fast Reed", { { kVoice, 1 }, { kDry, 5 }, { kKeys, 95 }, { kCtrl1, 70 }, { kCtrl2, 75 }, { kTone, 58 } });
        prog("Slow Phase", { { kVoice, 2 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 45 }, { kCtrl2, 22 } });
        prog("Fast Phase", { { kVoice, 2 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 55 }, { kCtrl2, 62 } });
        prog("Deep Phase", { { kVoice, 2 }, { kDry, 0 }, { kKeys, 95 }, { kCtrl1, 80 }, { kCtrl2, 10 }, { kSpace, 35 } });
        prog("Wood Bars", { { kVoice, 3 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 0 }, { kCtrl2, 30 }, { kSpace, 15 } });
        prog("Chorus Marimba", { { kVoice, 3 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 60 }, { kCtrl2, 35 }, { kSpace, 30 } });
        prog("Hard Mallets", { { kVoice, 3 }, { kDry, 10 }, { kKeys, 95 }, { kCtrl1, 15 }, { kCtrl2, 30 }, { kStrike, 90 } });
        prog("Soft Mallets", { { kVoice, 3 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 25 }, { kCtrl2, 25 }, { kStrike, 15 }, { kTone, 40 }, { kSpace, 40 } });
        prog("Stage Pan", { { kVoice, 4 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 60 }, { kCtrl2, 35 }, { kSpread, 100 } });
        prog("Stage Soul", { { kVoice, 4 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 35 }, { kCtrl2, 45 }, { kDrive, 20 }, { kSpace, 12 } });
        prog("Club Stage", { { kVoice, 4 }, { kDry, 10 }, { kKeys, 95 }, { kCtrl1, 75 }, { kCtrl2, 62 }, { kSpread, 90 } });
        prog("Wide Three", { { kVoice, 5 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 70 }, { kCtrl2, 30 }, { kSpread, 90 } });
        prog("Lush Three", { { kVoice, 5 }, { kDry, 0 }, { kKeys, 95 }, { kCtrl1, 90 }, { kCtrl2, 18 }, { kSpace, 45 } });
        prog("Small Three", { { kVoice, 5 }, { kDry, 10 }, { kKeys, 95 }, { kCtrl1, 35 }, { kCtrl2, 45 } });
        prog("Motor Vibes", { { kVoice, 6 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 45 }, { kCtrl2, 40 }, { kSpace, 30 } });
        prog("Still Vibes", { { kVoice, 6 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 55 }, { kCtrl2, 0 }, { kSpace, 40 } });
        prog("Bright Vibes", { { kVoice, 6 }, { kDry, 5 }, { kKeys, 95 }, { kCtrl1, 90 }, { kCtrl2, 55 } });
        prog("Lounge Organ", { { kVoice, 7 }, { kDry, 0 }, { kKeys, 95 }, { kCtrl1, 35 }, { kCtrl2, 10 } });
        prog("Gospel Organ", { { kVoice, 7 }, { kDry, 0 }, { kKeys, 95 }, { kCtrl1, 75 }, { kCtrl2, 88 }, { kDrive, 30 }, { kSpace, 20 } });
        prog("Click Organ", { { kVoice, 7 }, { kDry, 0 }, { kKeys, 95 }, { kCtrl1, 50 }, { kCtrl2, 45 }, { kStrike, 95 } });
        prog("Steel Pan", { { kVoice, 8 }, { kDry, 0 }, { kKeys, 100 }, { kCtrl1, 25 }, { kCtrl2, 30 }, { kSpace, 25 } });
        prog("Beach Pan", { { kVoice, 8 }, { kDry, 5 }, { kKeys, 95 }, { kCtrl1, 65 }, { kCtrl2, 45 }, { kSpace, 40 }, { kChorus, 20 } });
        prog("Guitar And Keys", { { kVoice, 0 }, { kDry, 65 }, { kKeys, 70 }, { kCtrl1, 40 }, { kCtrl2, 60 }, { kSpace, 20 } });
        prog("Swelling Keys", { { kVoice, 5 }, { kDry, 0 }, { kKeys, 95 }, { kCtrl1, 65 }, { kCtrl2, 25 }, { kAttack, 55 }, { kSpace, 60 } });
        prog("Bent: Loose Tines", { { kVoice, 0 }, { kDry, 0 }, { kKeys, 95 }, { kCtrl1, 30 }, { kCtrl2, 70 }, { kBend, 1 }, { kBSlip, 58 }, { kBBleed, 40 }, { kBTines, 1 } });
        prog("Bent: Dirty Contacts", { { kVoice, 1 }, { kDry, 0 }, { kKeys, 95 }, { kCtrl1, 35 }, { kCtrl2, 40 }, { kBend, 1 }, { kBCrack, 75 }, { kBHum, 22 } });
        prog("Bent: Toy Sampler", { { kVoice, 6 }, { kDry, 0 }, { kKeys, 95 }, { kCtrl1, 60 }, { kCtrl2, 45 }, { kBend, 1 }, { kBClock, 60 } });
        prog("Bent: Crossed Bars", { { kVoice, 3 }, { kDry, 0 }, { kKeys, 95 }, { kCtrl1, 30 }, { kCtrl2, 30 }, { kBend, 1 }, { kBCross, 75 }, { kBTines, 2 } });
    }

    std::unique_ptr<key::Engine> engine_;
    std::atomic<double> pendingFs_{ 0.0 };
    std::atomic<bool> resetPending_{ true };
};

GC_PLUGIN_ENTRY(Keyz)

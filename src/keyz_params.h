// keyz_params.h - Keyz parameter indices (permanent once released). SPDX-License-Identifier: MIT
// The order is the one nine_tail.h works with (TailParam).
#pragma once

#include "nine_tail.h"

namespace keyp {

enum ParamIndex {
    kLevel = 0,   // output trim, -24 .. +12 dB (harmless first parameter)
    kDry,         // DRY VOL
    kKeys,        // the effect's level
    kCtrl1,       // CTRL 1: one thing per voice
    kCtrl2,       // CTRL 2: one thing per voice
    kVoice,       // the nine voices
    kEngage,      // footswitch, off = bit-exact bypass
    kTone,        // ours: dark to bright, 50 = flat
    kStrike,        // ours
    kDrive,       // ours: grit
    kAttack,      // ours: fade-in of every note
    kChorus,      // ours: three-voice chorus
    kSpace,       // ours: room
    kSpread,      // ours: notes across the stereo field
    kBSlip, kBBleed, kBCrack, kBClock, kBHum, kBCross, kBTines, kBend,
    kNumParams
};
static_assert((int)kNumParams == (int)nine::kTailParams, "the order must match nine_tail.h");

}  // namespace keyp

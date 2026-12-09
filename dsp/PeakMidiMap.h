/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PIPAPO) */
#pragma once
/* PEAK LINK's map (src/PeakLink.h): which MIDI message carries each of PIPAPO's parameters to a Novation Peak (or a
 * Summit part), and how PIPAPO's value becomes the Peak's. From the Peak's user guide (MIDI parameters list); the
 * values are the ones its patch dumps hold, so each turns back the way dsp/PeakSysex.h reads it in. No JUCE here, so
 * the tests can check every one against the reading. */
#include "Params.h"
#include <cmath>
#include <cstdint>
#include <vector>

namespace pk
{
struct PeakMidiMap
{
    enum Kind { CC, PAIR, NRPN };
    enum Xf { U, S, U2, S2, RANGE, COARSE, FINE, ENV2, MORE, X2, SX2, LFOSYNC, DLYSYNC, ARPSYNC, M1 };
    struct Entry { Kind kind; int a, b, prm; Xf xf; };


    std::vector<Entry> entries;
    PeakMidiMap() { build(); }

    static int encode(Xf xf, int v)
    {
        const int u = encodeRaw(xf, v), hi = xf == U2 || xf == S2 || xf == COARSE || xf == FINE ? 255 : 127;
        return u < 0 ? 0 : u > hi ? hi : u;     /* (the top of a centred range: the Peak's last step) */
    }
    static int encodeRaw(Xf xf, int v)
    {
        switch (xf) {
        case S: return v + 64;
        case S2: return v + 128;
        case RANGE: return v + 63;
        case COARSE: return (int)std::lround(v * 128.0 / 12.0) + 128;
        case FINE: return (int)std::lround(v * 128.0 / 100.0) + 128;
        case ENV2: return (int)std::lround(v / 2.0) + 64;
        case MORE: return v + 4;
        case X2: return (int)std::lround(v / 2.0);
        case SX2: return (int)std::lround(v / 2.0) + 64;
        case LFOSYNC: return NLFOSYNC - 1 - v;
        case DLYSYNC: return NDLYSYNC - 1 - v;
        case ARPSYNC: return NARPSYNC - 1 - v;
        case M1: return v - 1;
        default: return v;
        }
    }
    /* the MIDI bytes for one entry at a Peak value (CC: 3 bytes, a pair: 6, NRPN: 9) */
    static std::vector<uint8_t> message(const Entry &e, int v, int channel)
    {
        const uint8_t st = (uint8_t)(0xB0 | ((channel - 1) & 15));
        const int hi = e.kind == PAIR ? 255 : 127;
        v = v < 0 ? 0 : v > hi ? hi : v;
        if (e.kind == CC)
            return {st, (uint8_t)e.a, (uint8_t)v};
        if (e.kind == PAIR)
            return {st, (uint8_t)e.a, (uint8_t)(v >> 1), st, (uint8_t)e.b, (uint8_t)((v & 1) << 6)};
        return {st, 99, (uint8_t)e.a, st, 98, (uint8_t)e.b, st, 6, (uint8_t)v};
    }

    void add(Kind k, int a, int b, int prm, Xf xf) { entries.push_back({k, a, b, prm, xf}); }
    void build()
    {
        /* VOICE, GLIDE */
        add(NRPN, 0, 2, P_MODE, U);
        add(NRPN, 0, 3, P_UNISON, U);
        add(NRPN, 0, 4, P_UNIDET, U);
        add(NRPN, 0, 5, P_UNISPREAD, U);
        add(CC, 5, 0, P_GLIDE, U);
        add(NRPN, 0, 7, P_PREGLIDE, S);
        add(CC, 35, 0, P_GLIDE_ON, U);
        /* the oscillators' common page */
        add(NRPN, 0, 9, P_DIVERGE, U);
        add(NRPN, 0, 10, P_DRIFT, U);
        add(NRPN, 0, 11, P_NOISE_LPF, U);
        add(NRPN, 0, 12, P_NOISE_HPF, U);
        /* OSCILLATOR 1..3 */
        const int range[3] = {3, 37, 65}, coarse[3] = {14, 17, 20}, fine[3] = {15, 18, 21}, env2[3] = {9, 38, 43},
                  lfo2[3] = {16, 19, 22}, nr[3] = {14, 23, 32}, man[3] = {12, 39, 71}, shenv[3] = {119, 40, 72},
                  shlfo[3] = {33, 41, 73}, vsync[3] = {34, 42, 44};
        for (int o = 0; o < 3; o++) {
            const int q = P_OSC1 + o * OSC_N;
            add(CC, range[o], 0, q + OSC_RANGE, RANGE);
            add(PAIR, coarse[o], coarse[o] + 32, q + OSC_COARSE, COARSE);
            add(PAIR, fine[o], fine[o] + 32, q + OSC_FINE, FINE);
            add(CC, env2[o], 0, q + OSC_ENV2, ENV2);
            add(PAIR, lfo2[o], lfo2[o] + 32, q + OSC_LFO2, S2);
            add(NRPN, 0, nr[o], q + OSC_WAVE, U);
            add(NRPN, 0, nr[o] + 1, q + OSC_MORE, MORE);
            add(NRPN, 0, nr[o] + 2, q + OSC_SHSRC, U);
            add(CC, man[o], 0, q + OSC_SHMAN, S);
            add(CC, shenv[o], 0, q + OSC_SHENV, S);
            add(CC, shlfo[o], 0, q + OSC_SHLFO, S);
            add(CC, vsync[o], 0, q + OSC_VSYNC, U);
            add(NRPN, 0, nr[o] + 3, q + OSC_DENSE, U);
            add(NRPN, 0, nr[o] + 4, q + OSC_DDET, U);
            add(NRPN, 0, nr[o] + 5, q + OSC_FIXNOTE, U);
            add(NRPN, 0, nr[o] + 6, q + OSC_BEND, S);
        }
        /* MIXER */
        add(PAIR, 23, 55, P_LVL1, U2);
        add(PAIR, 24, 56, P_LVL2, U2);
        add(PAIR, 25, 57, P_LVL3, U2);
        add(PAIR, 26, 58, P_LVL_RING, U2);
        add(PAIR, 27, 59, P_LVL_NOISE, U2);
        add(NRPN, 0, 41, P_PATCHLVL, U);
        add(NRPN, 0, 42, P_VCA_GAIN, U);
        add(NRPN, 0, 43, P_FX_DRY, U);
        add(NRPN, 0, 44, P_FX_WET, U);
        /* FILTER */
        add(CC, 80, 0, P_DRIVE, X2);
        add(CC, 36, 0, P_POSTDRV, U);
        add(NRPN, 0, 45, P_SLOPE, U);
        add(NRPN, 0, 46, P_FSHAPE, U);
        add(CC, 75, 0, P_KEYTRK, U);
        add(CC, 79, 0, P_RESO, X2);
        add(PAIR, 29, 61, P_FREQ, U2);
        add(PAIR, 28, 60, P_FLFO1, S2);
        add(CC, 76, 0, P_FOSC3, X2);
        add(NRPN, 0, 47, P_FENV_SRC, U);
        add(CC, 77, 0, P_FENVA, SX2);
        add(CC, 78, 0, P_FENV1, SX2);
        add(NRPN, 0, 48, P_FDIVERGE, U);
        /* AMP ENVELOPE, MOD ENVELOPE 1, 2 */
        const int adsr[3][4] = {{86, 87, 88, 89}, {90, 91, 92, 93}, {94, 95, 117, 103}}, vt[3] = {55, 60, 64};
        for (int e = 0; e < 3; e++) {
            const int q = P_AENV + e * ENV_N;
            add(CC, adsr[e][0], 0, q + ENV_ATT, U);
            add(CC, adsr[e][1], 0, q + ENV_DEC, U);
            add(CC, adsr[e][2], 0, q + ENV_SUS, U);
            add(CC, adsr[e][3], 0, q + ENV_REL, U);
            add(NRPN, 0, vt[e], q + ENV_VEL, S);
            add(NRPN, 0, vt[e] + 1, q + ENV_TRIG, U);
        }
        add(NRPN, 0, 59, P_MENV_SEL, U);
        /* LFO 1, 2 */
        add(NRPN, 0, 68, P_LFO1 + LFO_RANGE, U);
        add(CC, 83, 0, P_LFO2 + LFO_RANGE, U);
        const int rate[2] = {30, 31}, sync[2] = {81, 84}, fade[2] = {82, 85}, base[2] = {69, 78};
        for (int l = 0; l < 2; l++) {
            const int q = P_LFO1 + l * LFO_N;
            add(PAIR, rate[l], rate[l] + 32, q + LFO_RATE, U2);
            add(CC, sync[l], 0, q + LFO_SYNC, LFOSYNC);
            add(NRPN, 0, base[l], q + LFO_TYPE, U);
            add(NRPN, 0, base[l] + 1, q + LFO_PHASE, U);
            add(NRPN, 0, base[l] + 2, q + LFO_SLEW, U);
            add(CC, fade[l], 0, q + LFO_FADE, U);
            add(NRPN, 0, base[l] + 3, q + LFO_FMODE, U);
            add(NRPN, 0, base[l] + 7, q + LFO_COMMON, U);
        }
        /* EFFECTS */
        add(CC, 104, 0, P_DIST, U);
        add(NRPN, 0, 88, P_FX_BYPASS, U);
        add(NRPN, 0, 89, P_FX_ROUTE, U);
        add(CC, 108, 0, P_DL_LEVEL, U);
        add(CC, 109, 0, P_DL_TIME, U);
        add(NRPN, 0, 92, P_DL_WIDTH, U);
        add(NRPN, 0, 93, P_DL_SYNC, U);
        add(NRPN, 0, 94, P_DL_SYNCRATE, DLYSYNC);
        add(CC, 110, 0, P_DL_FB, U);
        add(NRPN, 0, 95, P_DL_LPD, U);
        add(NRPN, 0, 96, P_DL_HPD, U);
        add(NRPN, 0, 97, P_DL_SLEW, U);
        add(CC, 112, 0, P_RV_LEVEL, U);
        add(CC, 113, 0, P_RV_TIME, U);
        add(NRPN, 0, 102, P_RV_LPD, U);
        add(NRPN, 0, 103, P_RV_HPD, U);
        add(NRPN, 0, 104, P_RV_SIZE, U);
        add(NRPN, 0, 105, P_RV_MDEPTH, U);
        add(NRPN, 0, 106, P_RV_MRATE, U);
        add(NRPN, 0, 107, P_RV_LP, U);
        add(NRPN, 0, 108, P_RV_HP, U);
        add(NRPN, 0, 109, P_RV_PRE, U);
        add(CC, 105, 0, P_CH_LEVEL, U);
        add(NRPN, 0, 111, P_CH_TYPE, U);
        add(CC, 118, 0, P_CH_RATE, U);
        add(NRPN, 0, 112, P_CH_DEPTH, U);
        add(CC, 107, 0, P_CH_FB, S);
        add(NRPN, 0, 113, P_CH_LP, U);
        add(NRPN, 0, 114, P_CH_HP, U);
        /* ARP, CLOCK */
        add(NRPN, 0, 116, P_ARP_RATE, ARPSYNC);
        add(NRPN, 0, 117, P_ARP_TYPE, U);
        add(NRPN, 0, 118, P_ARP_RHYTHM, M1);
        add(NRPN, 0, 119, P_ARP_OCT, M1);
        add(CC, 116, 0, P_ARP_GATE, U);
        add(NRPN, 0, 120, P_ARP_SWING, U);
        add(NRPN, 0, 121, P_ARP_ON, U);
        add(NRPN, 0, 122, P_ARP_LATCH, U);
        add(NRPN, 0, 123, P_ARP_KEYSYNC, U);
        /* the modulation matrix: slot n is NRPN n:0..3 (source 1, source 2, depth, destination) */
        for (int m = 0; m < 16; m++) {
            const int q = P_MOD1 + m * MOD_N;
            add(NRPN, m + 1, 0, q + MOD_SA, U);
            add(NRPN, m + 1, 1, q + MOD_SB, U);
            add(NRPN, m + 1, 2, q + MOD_DEPTH, S);
            add(NRPN, m + 1, 3, q + MOD_DST, U);
        }
    }

};
} // namespace pk

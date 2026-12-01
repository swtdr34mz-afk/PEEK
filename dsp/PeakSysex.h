/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PEEK) */
/* A Novation Peak's patches as SysEx (.syx: one patch, or a whole bank of 128) into PEEK's patches.
 *
 * A patch dump is one SysEx message of 527 bytes: F0 00 20 29 01 11 ... (or 01 10 ...), 16 bytes of header, then the patch, F7. The patch's
 * bytes are counted from the end of the header: the name (16 characters) first, then the parameters, one byte each
 * (0..127), or two for the fine ones (FREQUENCY, the levels, COARSE, ...: the first byte times two, plus the second's
 * top bit, 0..255). A "centred" value has its middle at 64 (or 64/0, i.e. 128, for two bytes). The offsets are the
 * ones the Peak's Init Patch has its values at (Novation's Components dumps; the Summit's patches are laid out alike).
 * A bank is 128 of these one after the other; anything between them (other SysEx, a file's own header) is skipped.
 *
 * Header-only and without JUCE, so the engine's tests can use it. */
#pragma once
#include "Params.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace pk
{
namespace peaksx
{
constexpr int HEADER = 16;           /* F0 00 20 29 01 11 01 33 01 00 00 00 01 nn 00 00, or F0 00 20 29 01 10 00 7E 00 .. */
constexpr int BODY_MIN = 0x186;      /* the last parameter read (LFO 4 Fade), +1 */

struct Reader
{
    const uint8_t *b;                /* the patch's first byte (after the header) */
    int n;                           /* its length */
    int u(int at) const { return at >= 0 && at < n ? (b[at] & 0x7f) : 0; }
    int u2(int at) const { return u(at) * 2 + (u(at + 1) >> 6); }   /* the two-byte values, 0..255 */
    int s(int at) const { return u(at) - 64; }                       /* centred, -64..+63 */
    int s2(int at) const { return u2(at) - 128; }                    /* centred, two bytes, -128..+127 */
};

inline void set(Patch &p, int i, int v) { p.v[i] = (int16_t)std::clamp(v, PARAM[i].lo, PARAM[i].hi); }
inline int roundDiv(int a, int b) { return a >= 0 ? (a + b / 2) / b : -((-a + b / 2) / b); }

/* the Peak's sync rates run from the fastest (32nd T) to the slowest, PEEK's tables the other way round */
inline int lfoSync(int v) { return NLFOSYNC - 1 - std::clamp(v, 0, NLFOSYNC - 1); }

/* one patch (b: right after the header, n bytes) into p; false if it is too short to be one */
inline bool decode(const uint8_t *b, int n, Patch &p)
{
    if (n < BODY_MIN)
        return false;
    const Reader r{b, n};
    patchInit(p);

    /* the name: 16 characters, the Peak pads it with spaces */
    char name[17] = {};
    for (int i = 0; i < 16; i++) {
        const int c = r.u(i);
        name[i] = c >= 32 && c < 127 ? (char)c : ' ';
    }
    int len = 16;
    while (len > 0 && name[len - 1] == ' ')
        len--;
    name[len] = 0;
    std::snprintf(p.name, NAME_LEN, "%s", len > 0 ? name : "Imported Patch");

    /* VOICE, GLIDE */
    set(p, P_MODE, r.u(0x20));
    set(p, P_UNISON, r.u(0x21));
    set(p, P_UNIDET, r.u(0x22));
    set(p, P_UNISPREAD, r.u(0x23));
    set(p, P_GLIDE, r.u(0x25));
    set(p, P_PREGLIDE, r.s(0x26));
    set(p, P_GLIDE_ON, r.u(0x27));
    set(p, P_PAN, r.s(0x8C));
    set(p, P_SPREADMODE, r.u(0x8D));

    /* the oscillators' common page */
    set(p, P_DIVERGE, r.u(0x29));
    set(p, P_DRIFT, r.u(0x2A));
    set(p, P_NOISE_LPF, r.u(0x2B));
    set(p, P_NOISE_HPF, r.u(0x2C));
    set(p, P_KEYSYNC, r.u(0x2D));

    /* OSCILLATOR 1..3: 21 bytes each */
    for (int o = 0; o < 3; o++) {
        const int a = 0x2E + o * 0x15, q = P_OSC1 + o * OSC_N;
        set(p, q + OSC_RANGE, r.u(a) - 63);                          /* 63 16', 64 8', 65 4', 66 2' */
        set(p, q + OSC_COARSE, roundDiv(r.s2(a + 1) * 12, 128));    /* -12..+12 semitones */
        set(p, q + OSC_FINE, roundDiv(r.s2(a + 3) * 100, 128));     /* -100..+100 cents */
        set(p, q + OSC_ENV2, (r.u(a + 5) - 64) * 2);
        set(p, q + OSC_LFO2, r.s2(a + 6));
        set(p, q + OSC_WAVE, r.u(a + 8));                            /* Sine, Tri, Saw, Square, More */
        set(p, q + OSC_MORE, r.u(a + 9) - 4);                        /* the wavetables start at 4 */
        set(p, q + OSC_SHSRC, r.u(a + 10));
        set(p, q + OSC_SHMAN, r.s(a + 11));
        set(p, q + OSC_SHENV, r.s(a + 12));
        set(p, q + OSC_SHLFO, r.s(a + 13));
        set(p, q + OSC_VSYNC, r.u(a + 14));
        set(p, q + OSC_DENSE, r.u(a + 15));
        set(p, q + OSC_DDET, r.u(a + 16));
        set(p, q + OSC_FIXNOTE, r.u(a + 17));
        set(p, q + OSC_BEND, r.s(a + 18));
    }

    /* MIXER */
    set(p, P_LVL1, r.u2(0x6D));
    set(p, P_LVL2, r.u2(0x6F));
    set(p, P_LVL3, r.u2(0x71));
    set(p, P_LVL_RING, r.u2(0x73));
    set(p, P_LVL_NOISE, r.u2(0x75));
    set(p, P_PATCHLVL, r.u(0x77));
    set(p, P_VCA_GAIN, r.u(0x78));
    set(p, P_FX_DRY, r.u(0x79));
    set(p, P_FX_WET, r.u(0x7A));

    /* FILTER */
    set(p, P_DRIVE, r.u(0x7B) * 2);
    set(p, P_POSTDRV, r.u(0x7C));
    set(p, P_SLOPE, r.u(0x7D));
    set(p, P_FSHAPE, r.u(0x7E));
    set(p, P_KEYTRK, r.u(0x7F));
    set(p, P_RESO, r.u(0x80) * 2);
    set(p, P_FREQ, r.u2(0x81));
    set(p, P_FLFO1, r.s2(0x83));
    set(p, P_FOSC3, r.u(0x85) * 2);
    set(p, P_FENV_SRC, r.u(0x86));
    set(p, P_FENVA, r.s(0x87) * 2);
    set(p, P_FENV1, r.s(0x88) * 2);
    set(p, P_FDIVERGE, r.u(0x89));

    /* AMP ENVELOPE, MOD ENVELOPE 1, 2 (the delays and the loops came with the 2.0 firmware) */
    const int envAt[3] = {0x90, 0x99, 0xA1}, dlyAt[3] = {0x178, 0x179, 0x17A}, loopAt[3] = {0x175, 0x176, 0x177};
    for (int e = 0; e < 3; e++) {
        const int a = envAt[e], q = P_AENV + e * ENV_N;
        set(p, q + ENV_ATT, r.u(a));
        set(p, q + ENV_DEC, r.u(a + 1));
        set(p, q + ENV_SUS, r.u(a + 2));
        set(p, q + ENV_REL, r.u(a + 3));
        set(p, q + ENV_VEL, r.s(a + 4));
        set(p, q + ENV_TRIG, r.u(a + 5));
        set(p, q + ENV_HOLD, r.u(a + 6));
        set(p, q + ENV_DLY, r.u(dlyAt[e]));
        set(p, q + ENV_REP, r.u(loopAt[e]) ? 127 : 0);               /* looping: On */
    }
    set(p, P_MENV_SEL, r.u(0x98));

    /* LFO 1, 2: 14 bytes each */
    for (int l = 0; l < 2; l++) {
        const int a = 0xA9 + l * 0x0E, q = P_LFO1 + l * LFO_N;
        set(p, q + LFO_RANGE, r.u(a));
        set(p, q + LFO_RATE, r.u2(a + 1));
        set(p, q + LFO_SYNC, lfoSync(r.u(a + 3)));
        set(p, q + LFO_TYPE, r.u(a + 4));
        set(p, q + LFO_PHASE, r.u(a + 5));
        set(p, q + LFO_SLEW, r.u(a + 6));
        set(p, q + LFO_FADE, r.u(a + 7));
        set(p, q + LFO_FMODE, r.u(a + 8));
        set(p, q + LFO_FSYNC, r.u(a + 9));
        set(p, q + LFO_TRIG, r.u(a + 10));
        set(p, q + LFO_REP, r.u(a + 11));
        set(p, q + LFO_COMMON, r.u(a + 12));
    }
    /* LFO 3, 4 */
    for (int l = 0; l < 2; l++) {
        const int q = P_LFO3 + l * L34_N;
        set(p, q + L34_WAVE, r.u(0x15A + l * 3));
        set(p, q + L34_RATE, r.u(0x15B + l * 3));
        set(p, q + L34_SYNC, r.u(0x173 + l) ? 1 + lfoSync(r.u(0x15C + l * 3)) : 0);   /* 0: Off */
        set(p, q + L34_PHASE, r.u(0x180 + l * 3));
        set(p, q + L34_SLEW, r.u(0x181 + l * 3));
        set(p, q + L34_FADE, r.u(0x182 + l * 3));
    }

    /* ANIMATE's envelopes */
    set(p, P_AN1_ATT, r.u(0x17C));
    set(p, P_AN1_REL, r.u(0x17D));
    set(p, P_AN2_ATT, r.u(0x17E));
    set(p, P_AN2_REL, r.u(0x17F));

    /* ARP, CLOCK */
    set(p, P_BPM, r.u2(0xEB));                                       /* 60/0: 120 BPM */
    set(p, P_ARP_RATE, NARPSYNC - 1 - r.u(0xED));
    set(p, P_ARP_TYPE, r.u(0xEE));
    set(p, P_ARP_RHYTHM, r.u(0xEF) + 1);
    set(p, P_ARP_OCT, r.u(0xF0) + 1);
    set(p, P_ARP_GATE, r.u(0xF1));
    set(p, P_ARP_SWING, r.u(0xF2));
    set(p, P_ARP_ON, r.u(0xF3));
    set(p, P_ARP_LATCH, r.u(0xF4));
    set(p, P_ARP_KEYSYNC, r.u(0xF5));
    set(p, P_ARP_CHANCE, r.u(0x17B) == 0 ? 127 : r.u(0x17B));       /* (0 before the 2.0 firmware: every note) */

    /* FX */
    set(p, P_DIST, r.u(0xC5));
    set(p, P_FX_BYPASS, r.u(0xC7));
    set(p, P_FX_ROUTE, r.u(0xC8));
    set(p, P_DL_LEVEL, r.u(0xCA));
    set(p, P_DL_TIME, r.u(0xCB));
    set(p, P_DL_RATIO, r.u(0xCC));
    set(p, P_DL_WIDTH, r.u(0xCD));
    set(p, P_DL_SYNC, r.u(0xCE));
    set(p, P_DL_SYNCRATE, NDLYSYNC - 1 - r.u(0xCF));
    set(p, P_DL_FB, r.u(0xD0));
    set(p, P_DL_LPD, r.u(0xD1));
    set(p, P_DL_HPD, r.u(0xD2));
    set(p, P_DL_SLEW, r.u(0xD3));
    set(p, P_DL_TMODE, r.u(0xD4));
    set(p, P_RV_LEVEL, r.u(0xD7));
    set(p, P_RV_TIME, r.u(0xD9));
    set(p, P_RV_LPD, r.u(0xDA));
    set(p, P_RV_HPD, r.u(0xDB));
    set(p, P_RV_SIZE, r.u(0xDC));
    set(p, P_RV_MDEPTH, r.u(0xDD));
    set(p, P_RV_MRATE, r.u(0xDE));
    set(p, P_RV_LP, r.u(0xDF));
    set(p, P_RV_HP, r.u(0xE0));
    set(p, P_RV_PRE, r.u(0xE1));
    set(p, P_CH_LEVEL, r.u(0xE3));
    set(p, P_CH_TYPE, r.u(0xE4));
    set(p, P_CH_RATE, r.u(0xE5));
    set(p, P_CH_DEPTH, r.u(0xE6));
    set(p, P_CH_FB, r.s(0xE7));
    set(p, P_CH_LP, r.u(0xE8));
    set(p, P_CH_HP, r.u(0xE9));
    set(p, P_CH_MODE, r.u(0xEA));

    /* the modulation matrix: 16 slots of source 1, source 2, depth, destination */
    for (int m = 0; m < 16; m++) {
        const int a = 0xFA + m * 4, q = P_MOD1 + m * MOD_N;
        set(p, q + MOD_SA, r.u(a));
        set(p, q + MOD_SB, r.u(a + 1));
        set(p, q + MOD_DEPTH, r.s(a + 2));
        set(p, q + MOD_DST, r.u(a + 3));
    }
    /* the FX matrix: 4 slots */
    for (int m = 0; m < 4; m++) {
        const int a = 0x13A + m * 4, q = P_FXMOD1 + m * MOD_N;
        set(p, q + MOD_SA, r.u(a));
        set(p, q + MOD_SB, r.u(a + 1));
        set(p, q + MOD_DEPTH, r.s(a + 2));
        set(p, q + MOD_DST, r.u(a + 3));
    }

    /* the 2.0 firmware's FM page (3>1, 1>2, 2>3: on, amount, Mod Env 2, LFO 2): PEEK does FM in the matrix, so each
     * amount goes into a free slot (Direct, Mod Env 2, LFO 2 +/- onto the FM destination) */
    const int fmDst[3] = {D_FM31, D_FM12, D_FM23};
    auto freeSlot = [&p]() {
        for (int m = 0; m < 16; m++) {
            const int q = P_MOD1 + m * MOD_N;
            if (p.v[q + MOD_DEPTH] == 0)
                return q;
        }
        return -1;
    };
    for (int f = 0; f < 3; f++) {
        const int a = 0x166 + f * 4;
        if (!r.u(a))
            continue;
        const int src[3] = {S_DIRECT, S_MENV2, S_LFO2B};
        for (int k = 0; k < 3; k++) {
            const int amt = r.u(a + 1 + k);
            const int q = amt > 0 ? freeSlot() : -1;
            if (q < 0)
                continue;
            set(p, q + MOD_SA, src[k]);
            set(p, q + MOD_SB, S_DIRECT);
            set(p, q + MOD_DST, fmDst[f]);
            set(p, q + MOD_DEPTH, (amt + 1) / 2);
        }
    }
    return true;
}

/* a Peak patch dump? (b: a whole SysEx message, F0 .. F7). Novation's id (00 20 29), then 01 and 11 or 10: Components
 * and the Peak's own dumps differ in the bytes after it (01 33 ..., 00 7E ...), so those are not checked - the
 * length is: a patch dump is 527 bytes (a few more or less are let through) */
inline bool isPatch(const uint8_t *b, size_t n)
{
    static const uint8_t id[] = {0xF0, 0x00, 0x20, 0x29, 0x01};
    return n + 1 >= 500 && n + 1 <= 560 && std::equal(id, id + sizeof id, b) && (b[5] == 0x11 || b[5] == 0x10);
}

/* every Peak patch in a .syx file's bytes (one, a bank, or any number); the count found */
inline int parse(const uint8_t *data, size_t n, std::vector<Patch> &out)
{
    int found = 0;
    for (size_t i = 0; i < n; i++) {
        if (data[i] != 0xF0)
            continue;
        size_t end = i + 1;
        while (end < n && data[end] != 0xF7 && data[end] != 0xF0)
            end++;
        if (end < n && data[end] == 0xF7 && isPatch(data + i, end - i)) {
            Patch p;
            if (decode(data + i + HEADER, (int)(end - i - HEADER), p)) {
                out.push_back(p);
                found++;
            }
        }
        i = end - 1 + (end < n && data[end] == 0xF7 ? 1 : 0);
    }
    return found;
}
} // namespace peaksx
} // namespace pk

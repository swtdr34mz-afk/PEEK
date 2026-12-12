/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (PEEK) */
/* PEEK's engine tests, without JUCE: every factory patch at 44.1, 48 and 96 kHz (no NaN, no runaway, sound where
 * there should be, silence after), the oscillators' aliasing, the filter's self-oscillation, every voice mode and
 * unison, the arp, every FX routing, the matrix's every destination at full depth, any buffer size the same, 8 and 16
 * voices, the CPU. A failure exits non-zero. */
#include "Engine.h"
#include "PeakSysex.h"
#include "PeakMidiMap.h"
#include "Presets.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace pk;
static int fails = 0;
#define CHECK(c, ...)                                                                                                   \
    do {                                                                                                                \
        if (!(c)) {                                                                                                     \
            std::printf("FAIL: " __VA_ARGS__);                                                                          \
            std::printf("\n");                                                                                          \
            fails++;                                                                                                    \
        }                                                                                                               \
    } while (0)

struct Stats {
    float peak = 0, rms = 0;
    bool nan = false;
};
static Stats run(Engine &e, int frames, int block = 256, std::vector<float> *keep = nullptr)
{
    std::vector<float> L(block), R(block);
    Stats s;
    double sum = 0;
    int done = 0;
    while (done < frames) {
        int n = std::min(block, frames - done);
        e.render(L.data(), R.data(), n);
        for (int i = 0; i < n; i++) {
            if (!std::isfinite(L[i]) || !std::isfinite(R[i]))
                s.nan = true;
            s.peak = std::max(s.peak, std::max(std::fabs(L[i]), std::fabs(R[i])));
            sum += L[i] * L[i] + R[i] * R[i];
            if (keep)
                keep->push_back(L[i]);
        }
        done += n;
    }
    s.rms = (float)std::sqrt(sum / (2.0 * frames));
    return s;
}
static void chord(Engine &e, bool on)
{
    const int notes[4] = {48, 55, 60, 64};
    for (int n : notes)
        on ? e.noteOn(n, 0.8f) : e.noteOff(n);
}
/* the energy away from a note's harmonics (dB under the harmonics'), a DFT over the harmonics' bins */
static double nonHarmonicDb(const std::vector<float> &x, double sr, double f0)
{
    const int N = 8192;
    std::vector<double> w(N);
    for (int i = 0; i < N; i++)
        w[i] = x[x.size() - N + i] * (0.42 - 0.5 * std::cos(2 * M_PI * i / N) + 0.08 * std::cos(4 * M_PI * i / N));
    double harm = 0, non = 0;
    for (int k = 1; k < N / 2 && k * sr / N < 20000.0; k++) {
        double re = 0, im = 0;
        for (int i = 0; i < N; i++) {
            re += w[i] * std::cos(2 * M_PI * k * i / N);
            im += w[i] * std::sin(2 * M_PI * k * i / N);
        }
        double f = k * sr / N, p = re * re + im * im, h = std::fmod(f, f0);
        if (f < 30.0)
            continue;
        if (std::min(h, f0 - h) < 3.5 * sr / N)
            harm += p;
        else
            non += p;
    }
    return 10.0 * std::log10(non / harm + 1e-30);
}

/* BALANCE: left against right (dB, + = left louder) over single notes and triads, the effects off */
static double balance(Patch p)
{
    p.v[P_CH_LEVEL] = 0; p.v[P_DL_LEVEL] = 0; p.v[P_RV_LEVEL] = 0;
    Engine e;
    e.prepare(48000.0);
    e.setPatch(p);
    std::vector<float> L(256), R(256);
    double l = 0, r = 0;
    auto run = [&](int f) {
        for (int d = 0; d < f; d += 256) {
            e.render(L.data(), R.data(), 256);
            for (int i = 0; i < 256; i++) { l += (double)L[(size_t)i] * L[(size_t)i]; r += (double)R[(size_t)i] * R[(size_t)i]; }
        }
    };
    const int notes[8] = {60, 62, 64, 65, 67, 69, 71, 72};
    for (int n : notes) { e.noteOn(n, 0.8f); run(12000); e.noteOff(n); run(4800); }
    for (int k = 0; k < 6; k++) {
        int b = 48 + 2 * k;
        e.noteOn(b, 0.8f); e.noteOn(b + 4, 0.8f); e.noteOn(b + 7, 0.8f);
        run(24000);
        e.noteOff(b); e.noteOff(b + 4); e.noteOff(b + 7);
        run(4800);
    }
    return 10.0 * std::log10((l + 1e-12) / (r + 1e-12));
}

int main()
{
    CHECK(NFACTORY == 4 && std::strcmp(FACTORY[0].name, "Init Patch") == 0, "factory: INIT + 3 SIGNATURE");
    static Engine e;
    /* every factory patch, three rates */
    const double rates[3] = {44100.0, 48000.0, 96000.0};
    for (double sr : rates) {
        e.prepare(sr);
        for (int k = 0; k < NLEGACY; k++) {
            e.panic();
            e.setPatch(LEGACY[k]);
            chord(e, true);
            Stats on = run(e, (int)(sr * 1.5));
            chord(e, false);
            e.setParam(P_ARP_ON, 0);
            run(e, (int)(sr * 20.0));
            Stats tail = run(e, (int)(sr * 0.5));
            CHECK(!on.nan && !tail.nan, "%s at %.0f: NaN", LEGACY[k].name, sr);
            CHECK(on.peak < 2.0f, "%s at %.0f: peak %.2f", LEGACY[k].name, sr, on.peak);
            CHECK(on.rms > 0.003f, "%s at %.0f: silent (rms %.4f)", LEGACY[k].name, sr, on.rms);
            CHECK(tail.peak < 0.02f, "%s at %.0f: still sounding after 20 s (%.4f)", LEGACY[k].name, sr, tail.peak);
        }
    }
    std::printf("factory patches: done\n");

    /* the oscillators: saw, pulse, synced saw, at C6 (1 kHz), HIGH: their aliasing far down */
    e.prepare(44100.0);
    {
        struct T {
            const char *name;
            int wave, vsync;
            double limit;
        } tests[] = {{"saw", W_SAW, 0, -55.0}, {"pulse", W_SQUARE, 0, -55.0}, {"vsync saw", W_SAW, 40, -50.0}};
        for (auto &t : tests) {
            Patch p;
            patchInit(p);
            p.v[P_OSC1 + OSC_WAVE] = (int16_t)t.wave;
            p.v[P_OSC1 + OSC_VSYNC] = (int16_t)t.vsync;
            p.v[P_KEYTRK] = 0;
            e.panic();
            e.setPatch(p);
            e.setQuality(1);
            e.noteOn(84, 0.8f);
            std::vector<float> x;
            run(e, 22050, 256, &x);
            double db = nonHarmonicDb(x, 44100.0, 440.0 * std::pow(2.0, (84 - 69) / 12.0));
            std::printf("  %-10s aliasing %.1f dB\n", t.name, db);
            CHECK(db < t.limit, "%s: aliasing %.1f dB", t.name, db);
            e.noteOff(84);
        }
    }
    /* the filter sings by itself at full resonance, in tune */
    {
        Patch p;
        patchInit(p);
        p.v[P_LVL1] = 0;
        p.v[P_RESO] = 255;
        p.v[P_FREQ] = 150;
        e.panic();
        e.setPatch(p);
        e.noteOn(60, 0.8f);
        std::vector<float> x;
        Stats s = run(e, 44100, 256, &x);
        CHECK(s.rms > 0.02f && s.peak < 1.0f, "self-oscillation: rms %.3f peak %.3f", s.rms, s.peak);
        int zc = 0;
        for (size_t i = 22050; i + 1 < x.size(); i++)
            zc += (x[i] < 0.0f) != (x[i + 1] < 0.0f);
        double hz = zc / 2.0 / 0.5, want = 20.0 * std::pow(2.0, 150.0 * 10.2 / 255.0);
        std::printf("  self-oscillation at %.0f Hz (wanted %.0f)\n", hz, want);
        CHECK(std::fabs(std::log2(hz / want)) < 0.08, "self-oscillation at %.0f Hz, not %.0f", hz, want);
        e.noteOff(60);
    }
    /* the cutoff knob turned slowly, one of its 256 steps every 40 ms: the singing filter glides, no steps heard */
    {
        Patch p;
        patchInit(p);
        p.v[P_LVL1] = 0;
        p.v[P_RESO] = 255;
        p.v[P_FREQ] = 120;
        e.panic();
        e.setPatch(p);
        e.noteOn(60, 0.8f);
        const int n = 44100 * 3;
        std::vector<float> L((size_t)n), R((size_t)n);
        int f = 120;
        for (int at = 0; at < n; at += 64) {
            if (at > 44100 && at % 1792 == 0 && f < 150)
                e.setParam(P_FREQ, ++f);
            e.render(&L[(size_t)at], &R[(size_t)at], std::min(64, n - at));
        }
        std::vector<double> zc;
        for (int i = 44100; i < n; i++)
            if (L[(size_t)i - 1] < 0.0f && L[(size_t)i] >= 0.0f)
                zc.push_back(i - 1 + L[(size_t)i - 1] / (L[(size_t)i - 1] - L[(size_t)i]));
        double worst = 0.0;
        for (size_t k = 2; k < zc.size(); k++)
            worst = std::fmax(worst, std::fabs(1200.0 * std::log2((zc[k - 1] - zc[k - 2]) / (zc[k] - zc[k - 1]))));
        std::printf("  cutoff turned step by step: the largest jump between periods %.1f cents\n", worst);
        CHECK(worst < 12.0, "the cutoff steps: a jump of %.1f cents", worst);
        e.noteOff(60);
    }
    /* every voice mode, unison sizes, 8 and 16 voices */
    for (int voices : {8, 16})
        for (int mode = 0; mode < NVMODE; mode++)
            for (int uni = 0; uni < NUNISON; uni++) {
                Patch p = LEGACY[0];
                p.v[P_MODE] = (int16_t)mode;
                p.v[P_UNISON] = (int16_t)uni;
                p.v[P_GLIDE_ON] = 1;
                e.panic();
                e.setVoices(voices);
                e.setPatch(p);
                for (int n = 40; n < 80; n += 3) {
                    e.noteOn(n, 0.7f);
                    run(e, 900);
                    if (n % 2)
                        e.noteOff(n - 3);
                }
                Stats s = run(e, 22050);
                e.allOff();
                CHECK(!s.nan && s.peak < 2.5f && s.rms > 0.001f, "mode %d unison %d, %d voices: peak %.2f rms %.4f", mode, uni, voices, s.peak, s.rms);
                CHECK(e.voicesSounding() <= voices, "mode %d: %d voices sounding", mode, e.voicesSounding());
            }
    e.setVoices(8);
    std::printf("voice modes: done\n");
    /* the arp, every type */
    for (int t = 0; t < NARPTYPE; t++) {
        Patch p = LEGACY[0];
        p.v[P_ARP_ON] = 1;
        p.v[P_ARP_TYPE] = (int16_t)t;
        p.v[P_ARP_OCT] = 3;
        p.v[P_ARP_RHYTHM] = (int16_t)(1 + t * 4);
        e.panic();
        e.setPatch(p);
        e.host(false, 0.0, 120.0, false);
        chord(e, true);
        Stats s = run(e, 88200);
        chord(e, false);
        CHECK(!s.nan && s.rms > 0.002f, "arp type %d: rms %.4f", t, s.rms);
    }
    /* every FX routing, every chorus and delay mode, at full levels */
    for (int r = 0; r < NFXROUTE; r++) {
        Patch p = LEGACY[0];
        p.v[P_FX_ROUTE] = (int16_t)r;
        p.v[P_CH_LEVEL] = p.v[P_DL_LEVEL] = p.v[P_RV_LEVEL] = p.v[P_DIST] = 127;
        p.v[P_DL_FB] = 127;
        p.v[P_RV_TIME] = 127;
        p.v[P_CH_MODE] = (int16_t)(r % NCHMODE);
        p.v[P_CH_TYPE] = (int16_t)(r % 3);
        p.v[P_DL_TMODE] = (int16_t)(r % NDTMODE);
        e.panic();
        e.setPatch(p);
        chord(e, true);
        Stats s = run(e, 88200);
        chord(e, false);
        Stats t = run(e, 88200);
        CHECK(!s.nan && !t.nan && s.peak < 4.0f && t.peak < 4.0f, "routing %d: peak %.2f / %.2f", r, s.peak, t.peak);
    }
    std::printf("effects: done\n");
    /* the matrix: every destination at full depth, both ways, from an LFO */
    for (int d = 0; d < NMODDST; d++)
        for (int depth : {63, -64}) {
            Patch p = LEGACY[0];
            p.v[P_MOD1 + MOD_SA] = S_LFO1B;
            p.v[P_MOD1 + MOD_DST] = (int16_t)d;
            p.v[P_MOD1 + MOD_DEPTH] = (int16_t)depth;
            p.v[P_MOD1 + MOD_N + MOD_DST] = (int16_t)d;
            p.v[P_MOD1 + MOD_N + MOD_DEPTH] = (int16_t)depth;
            p.v[P_LFO1 + LFO_RATE] = 200;
            e.panic();
            e.setPatch(p);
            chord(e, true);
            Stats s = run(e, 44100);
            chord(e, false);
            run(e, 44100);
            CHECK(!s.nan && s.peak < 4.0f, "destination %s depth %d: peak %.2f", MODDST_NAME[d], depth, s.peak);
        }
    std::printf("matrix: done\n");
    /* the Peak's SysEx: its Init Patch (as Components dumps it) is PEEK's Init Patch; a bank of them, other SysEx
     * between, a cut-off one at the end */
    {
        static const uint8_t initBody[] = {
            73, 110, 105, 116, 32, 80, 97, 116, 99, 104, 32, 32, 32, 32, 32, 32, 0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 25, 0, 64, 60, 64, 0, 0, 0, 0, 127, 0, 0, 64, 64,
            0, 64, 0, 64, 64, 0, 2, 4, 0, 64, 64, 64, 0, 0, 64, 0, 76, 0, 0, 64, 64, 0, 64, 0,
            64, 64, 0, 2, 4, 0, 64, 64, 64, 0, 0, 64, 0, 76, 0, 0, 64, 64, 0, 64, 0, 64, 64, 0,
            2, 4, 0, 64, 64, 64, 0, 0, 64, 0, 76, 0, 0, 127, 64, 0, 0, 0, 0, 0, 0, 0, 0, 64,
            127, 127, 127, 0, 0, 1, 0, 127, 0, 127, 64, 64, 0, 0, 1, 64, 64, 0, 0, 0, 64, 0, 0, 0,
            2, 90, 127, 40, 64, 0, 0, 3, 0, 2, 75, 35, 45, 64, 1, 0, 3, 2, 75, 35, 45, 64, 1, 0,
            3, 0, 64, 0, 16, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 64, 0, 16, 0, 0, 0, 0, 0,
            1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 64, 0, 127, 0, 7, 64, 85, 0, 32, 0, 0, 0, 0,
            1, 90, 50, 1, 64, 64, 4, 74, 0, 40, 0, 0, 1, 20, 64, 64, 90, 2, 0, 60, 0, 3, 0, 0,
            0, 64, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 64, 0, 0, 0, 64, 0, 0, 0, 64, 0, 0, 0,
            64, 0, 0, 0, 64, 0, 0, 0, 64, 0, 0, 0, 64, 0, 0, 0, 64, 0, 0, 0, 64, 0, 0, 0,
            64, 0, 0, 0, 64, 0, 0, 0, 64, 0, 0, 0, 64, 0, 0, 0, 64, 0, 0, 0, 64, 0, 0, 0,
            64, 0, 0, 0, 64, 0, 0, 0, 64, 0, 0, 0, 64, 0, 0, 0, 64, 0, 0, 0, 64, 0, 0, 0,
            64, 0, 0, 0, 64, 0, 0, 0, 64, 0, 0, 64, 16, 0, 64, 16, 0, 0, 0, 0, 64, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 73, 110, 105, 116, 32, 80, 97, 116, 99, 104, 32, 32, 32,
            32, 32, 32, 64, 127, 0, 60, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        };
        auto message = [](int no) {
            std::vector<uint8_t> m = {0xF0, 0x00, 0x20, 0x29, 0x01, 0x11, 0x01, 0x33, 0x01, 0x00, 0x00, 0x00, 0x01, (uint8_t)no, 0x00, 0x00};
            m.insert(m.end(), initBody, initBody + sizeof initBody);
            m.resize(526, 0);
            m.push_back(0xF7);
            return m;
        };
        std::vector<Patch> got;
        auto one = message(0);
        CHECK(peaksx::parse(one.data(), one.size(), got) == 1 && got.size() == 1, "one Peak patch: %d found", (int)got.size());
        if (got.size() == 1) {
            Patch init;
            patchInit(init);
            CHECK(std::string(got[0].name) == "Init Patch", "the Peak patch's name: '%s'", got[0].name);
            for (int k = 0; k < NPARAM; k++) {
                const bool sync = k == P_LFO1 + LFO_RATE || k == P_LFO1 + LFO_SYNC || k == P_LFO2 + LFO_SYNC
                                  || k == P_LFO3 + L34_SYNC || k == P_LFO4 + L34_SYNC;
                CHECK(sync || got[0].v[k] == init.v[k], "the Peak's Init: %s is %d, not %d", PARAM[k].id, got[0].v[k], init.v[k]);
            }
        }
        /* a bank: 3 patches, one renamed with its filter half shut, a foreign message between, a broken one last */
        std::vector<uint8_t> bank;
        for (int no = 0; no < 3; no++) {
            auto m = message(no);
            if (no == 1) {
                const char *nm = "Fat Bass        ";
                for (int c = 0; c < 16; c++)
                    m[16 + c] = (uint8_t)nm[c];
                m[16 + 0x81] = 64;                     /* FREQUENCY 128 */
                m[16 + 0x82] = 0;
                m[16 + 0x36] = 4;                      /* osc 1: More, the 10th wavetable */
                m[16 + 0x37] = 13;
            }
            bank.insert(bank.end(), m.begin(), m.end());
            const uint8_t other[] = {0xF0, 0x7E, 0x00, 0x06, 0x01, 0xF7};
            bank.insert(bank.end(), other, other + sizeof other);
        }
        auto cut = message(3);
        bank.insert(bank.end(), cut.begin(), cut.begin() + 200);
        got.clear();
        CHECK(peaksx::parse(bank.data(), bank.size(), got) == 3, "a Peak bank: %d found, not 3", (int)got.size());
        if (got.size() == 3) {
            CHECK(std::string(got[1].name) == "Fat Bass", "the bank's 2nd name: '%s'", got[1].name);
            CHECK(got[1].v[P_FREQ] == 128 && got[0].v[P_FREQ] == 255, "the bank's FREQUENCY: %d %d", got[1].v[P_FREQ], got[0].v[P_FREQ]);
            CHECK(got[1].v[P_OSC1 + OSC_WAVE] == W_MORE && got[1].v[P_OSC1 + OSC_MORE] == 9, "the bank's wavetable: %d", got[1].v[P_OSC1 + OSC_MORE]);
        }
        std::printf("Peak SysEx: done\n");
    }
    /* a real Peak patch (Tom's "BrassPatch 3", the Peak's own dump: F0 00 20 29 01 10 00 7E ...): read, and it plays */
    {
        static const uint8_t brass[] = {
            0xF0, 0x00, 0x20, 0x29, 0x01, 0x10, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x42, 0x72, 0x61, 0x73,
            0x73, 0x50, 0x61, 0x74, 0x63, 0x68, 0x20, 0x33, 0x20, 0x20, 0x20, 0x20, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x19, 0x24, 0x40, 0x3C, 0x40, 0x00, 0x00, 0x00, 0x00, 0x7F,
            0x00, 0x00, 0x3F, 0x40, 0x00, 0x40, 0x00, 0x40, 0x40, 0x00, 0x02, 0x04, 0x02, 0x40, 0x40, 0x40, 0x00, 0x00, 0x40, 0x00,
            0x4C, 0x00, 0x00, 0x3F, 0x40, 0x00, 0x3C, 0x40, 0x40, 0x40, 0x00, 0x02, 0x04, 0x00, 0x40, 0x40, 0x40, 0x00, 0x00, 0x40,
            0x00, 0x4C, 0x00, 0x00, 0x3F, 0x40, 0x00, 0x49, 0x00, 0x40, 0x40, 0x00, 0x02, 0x04, 0x00, 0x40, 0x40, 0x40, 0x00, 0x00,
            0x40, 0x00, 0x4C, 0x00, 0x00, 0x6E, 0x00, 0x54, 0x00, 0x44, 0x40, 0x00, 0x00, 0x00, 0x00, 0x40, 0x7F, 0x7F, 0x7F, 0x00,
            0x00, 0x01, 0x00, 0x4A, 0x00, 0x2D, 0x00, 0x47, 0x40, 0x00, 0x01, 0x67, 0x50, 0x00, 0x00, 0x00, 0x40, 0x01, 0x00, 0x00,
            0x2F, 0x58, 0x4E, 0x49, 0x45, 0x00, 0x00, 0x00, 0x00, 0x2C, 0x45, 0x29, 0x62, 0x40, 0x01, 0x00, 0x00, 0x02, 0x4B, 0x23,
            0x2D, 0x40, 0x01, 0x00, 0x00, 0x00, 0x40, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x53, 0x40, 0x10, 0x00, 0x01, 0x05, 0x00, 0x00, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x5D,
            0x00, 0x7F, 0x00, 0x07, 0x02, 0x7F, 0x00, 0x20, 0x00, 0x00, 0x00, 0x22, 0x01, 0x49, 0x32, 0x01, 0x40, 0x00, 0x00, 0x4A,
            0x00, 0x28, 0x00, 0x00, 0x01, 0x26, 0x40, 0x40, 0x5A, 0x02, 0x00, 0x3C, 0x00, 0x03, 0x00, 0x00, 0x00, 0x61, 0x32, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x09, 0x00, 0x3F, 0x17, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00,
            0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00,
            0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00,
            0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00,
            0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00,
            0x40, 0x00, 0x00, 0x40, 0x11, 0x00, 0x40, 0x11, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF7,
        };
        std::vector<Patch> got;
        CHECK(peaksx::parse(brass, sizeof brass, got) == 1, "BrassPatch 3: %d found", (int)got.size());
        if (got.size() == 1) {
            const Patch &b = got[0];
            CHECK(std::string(b.name) == "BrassPatch 3", "BrassPatch 3's name: '%s'", b.name);
            CHECK(b.v[P_OSC1 + OSC_RANGE] == 0 && b.v[P_FREQ] == 90 && b.v[P_LVL2] == 168 && b.v[P_AENV + ENV_ATT] == 47,
                  "BrassPatch 3: range %d freq %d lvl2 %d attack %d", b.v[P_OSC1 + OSC_RANGE], b.v[P_FREQ], b.v[P_LVL2], b.v[P_AENV + ENV_ATT]);
            static Engine eb;
            eb.prepare(48000.0);
            eb.setPatch(b);
            eb.noteOn(60, 0.8f);
            eb.noteOn(64, 0.8f);
            auto s = run(eb, 48000);
            CHECK(!s.nan && s.rms > 0.003f && s.peak < 2.0f, "BrassPatch 3 plays: rms %.4f peak %.2f", s.rms, s.peak);
        }
    }
    /* any buffer size: the same sound */
    {
        std::vector<float> a, b;
        static Engine e2[2];
        for (int pass = 0; pass < 2; pass++) {
            Engine &f = e2[pass];
            f.prepare(44100.0);
            f.setPatch(LEGACY[4]);
            f.noteOn(60, 0.8f);
            f.noteOn(67, 0.8f);
            run(f, 30000, pass ? 37 : 512, pass ? &b : &a);
        }
        double diff = 0;
        for (size_t i = 0; i < a.size(); i++)
            diff = std::max(diff, (double)std::fabs(a[i] - b[i]));
        CHECK(diff < 1e-5, "buffer sizes differ by %g", diff);
    }
    /* the CPU: 16 voices, HIGH, the heaviest patch */
    {
        e.prepare(48000.0);
        e.setVoices(16);
        e.setQuality(1);
        Patch p = LEGACY[0];
        e.panic();
        e.setPatch(p);
        for (int n = 40; n < 88; n += 3)
            e.noteOn(n, 0.8f);
        auto t0 = std::chrono::steady_clock::now();
        run(e, 48000 * 4);
        double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("CPU, 16 voices HIGH: %.1f %% of a core\n", t / 4.0 * 100.0);
    }
    /* BALANCE: nothing leans to one side - every factory patch as it is and with SPREAD full up (the mono patches
     * used to sit left, a chord in DIVERGE leaned left), and the Init Patch in each SPREAD MODE */
    for (int k = 0; k < NLEGACY; k++) {
        Patch p = LEGACY[k];
        double b = balance(p);
        CHECK(std::fabs(b) < 0.75, "balance: %s leans %+.2f dB (+ left)", p.name, b);
        p.v[P_UNISPREAD] = 127;
        b = balance(p);
        CHECK(std::fabs(b) < 0.75, "balance: %s, SPREAD 127: %+.2f dB", p.name, b);
    }
    for (int m = 0; m < NSPREAD; m++) {
        Patch p = LEGACY[NLEGACY - 1];
        p.v[P_UNISPREAD] = 127;
        p.v[P_SPREADMODE] = (int16_t)m;
        double b = balance(p);
        CHECK(std::fabs(b) < 0.5, "balance: Init Patch, spread mode %d: %+.2f dB", m, b);
    }
    /* the amp envelope's RELEASE all the way up: the note still sounds a second after the key (a release cut short
       was a bug in SUPER GEMEIN - this keeps it from coming back) */
    {
        Engine e;
        e.prepare(44100.0);
        Patch p;
        patchInit(p);
        p.v[P_AENV + ENV_SUS] = 127;
        p.v[P_AENV + ENV_REL] = 127;
        e.setPatch(p);
        run(e, 4410);
        e.noteOn(60, 0.8f);
        run(e, 22050);
        e.noteOff(60);
        run(e, 44100);                                   /* one second after the key */
        Stats a = run(e, 4410);
        std::printf("  release max: rms %.4f a second after the key\n", a.rms);
        CHECK(a.rms > 0.001, "amp RELEASE at max: silent a second after the key (%.5f)", a.rms);
    }
    /* a patch change while keys are held: letting go ends every note (a bug SCH1T had - Phillix, Discord) */
    {
        Engine e;
        e.prepare(48000.0);
        std::vector<float> bl(256), br(256);
        auto go = [&](int n) { for (int d = 0; d < n; d += 256) e.render(bl.data(), br.data(), std::min(256, n - d)); };
        const int N = NLEGACY;
        for (int k = 0; k < N; k++) {
            e.setPatch(LEGACY[k]);
            e.noteOn(60, 0.8f); e.noteOn(64, 0.8f);
            go(4800);
            e.setPatch(LEGACY[(k + 1) % N]);
            go(2400);
            e.noteOff(60); e.noteOff(64);
            go(48000 * 12);
            CHECK(e.voicesSounding() == 0, "patch %d -> %d while keys are held: %d voices still sound", k, (k + 1) % N, e.voicesSounding());
        }
    }
    /* a patch change while keys are held: letting go ends every note (a bug SCH1T had - Phillix, Discord). Compared
       with the same keys on the new patch alone, so a patch that rings on by design does not count */
    {
        Engine e;
        e.prepare(48000.0);
        std::vector<float> bl(256), br(256);
        auto go = [&](int n) { for (int d = 0; d < n; d += 256) e.render(bl.data(), br.data(), std::min(256, n - d)); };
        const int N = NLEGACY;
        for (int k = 0; k < N; k++) {
            e.panic(); go(256);
            e.setPatch(LEGACY[k]);
            e.noteOn(60, 0.8f); e.noteOn(64, 0.8f);
            go(4800);
            e.setPatch(LEGACY[(k + 1) % N]);
            go(2400);
            e.noteOff(60); e.noteOff(64);
            go(48000 * 12);
            int a = e.voicesSounding();
            e.panic(); go(256);
            e.setPatch(LEGACY[(k + 1) % N]);
            e.noteOn(60, 0.8f); e.noteOn(64, 0.8f);
            go(7200);
            e.noteOff(60); e.noteOff(64);
            go(48000 * 12);
            int b = e.voicesSounding();
            CHECK(a <= b, "patch %d -> %d while keys are held: %d voices still sound (%d without the change)", k, (k + 1) % N, a, b);
        }
    }
#define PSET(p_, k_, v_) (p_).v[k_] = (int16_t)(v_)
#define ESET(e_, k_, v_) (e_).setParam(k_, v_)
#define NON(n_) e.noteOn(n_, 0.9f)
#define FACTI(i) LEGACY[i]

    /* crackle and NaN check (as pluginval does): every parameter at random, programs and automation; a NaN fails */
    {
        uint32_t seed = 0x1234567u;
        auto rnd = [&seed](int lo, int hi) { seed = seed * 1664525u + 1013904223u; return lo + (int)((seed >> 8) % (uint32_t)(hi - lo + 1)); };
        int nanAt = -1;
        std::vector<float> L(64), R(64);
        for (int it = 0; it < 120; it++) {
            Engine e;
            e.prepare(48000.0);
            Patch p = FACTI(it % NLEGACY);
            if (it >= 30)
                for (int k = 0; k < NPARAM; k++) PSET(p, k, rnd(PARAM[k].lo, PARAM[k].hi));
            e.setPatch(p);
            NON(48); NON(55); NON(60); NON(64);
            for (int b = 0; b < 48000 / 64; b++) {
                if (b > 100 && (b % 4) == 0) { int k = rnd(0, NPARAM - 1); ESET(e, k, rnd(PARAM[k].lo, PARAM[k].hi)); }
                e.render(L.data(), R.data(), 64);
                for (int i = 0; i < 64; i++)
                    if ((!std::isfinite(L[i]) || !std::isfinite(R[i])) && nanAt < 0) nanAt = it;
            }
        }
        CHECK(nanAt < 0, "fuzz: NaN or infinity (run %d)", nanAt);
    }
    /* clicks: a switch while a chord sounds (a wave, the effect on/off, its type, a cutoff jump). Measured as the
       hiss of the change (the 2nd difference's energy in 1.3 ms windows) in its first 15 ms against the sound's
       usual (the brighter of before and after: a glide from one to the other is no click) - a click is a burst */
    {
        struct Ev { const char *what; int p, from, to; };
        const Ev evs[] = {
            {"DRIVE", P_DRIVE, 0, PARAM[P_DRIVE].hi}, {"POST DRIVE", P_POSTDRV, 0, PARAM[P_POSTDRV].hi}, {"DIST up", P_DIST, 0, PARAM[P_DIST].hi},
            {"WAVE", P_OSC1 + OSC_WAVE, 0, 2}, {"FX ON", P_CH_LEVEL, 0, 110}, {"FX OFF", P_CH_LEVEL, 110, 0},
                          {"FX TYPE", P_CH_TYPE, 0, 2}, {"CUTOFF jump", P_FREQ, 255, 120},
                          {"DELAY ON", P_DL_LEVEL, 0, 110}, {"DELAY OFF", P_DL_LEVEL, 110, 0}, {"REVERB ON", P_RV_LEVEL, 0, 110},
                          {"REVERB OFF", P_RV_LEVEL, 110, 0}, {"DIST", P_DIST, 0, 110}};
        float worst = 0.0f;
        const char *worstWhat = "";
        for (const auto &ev : evs) {
            Engine e;
            e.prepare(48000.0);
            Patch p = FACTI(0);
            if (ev.p == P_CH_TYPE) PSET(p, P_CH_LEVEL, 1);
            if (ev.p == P_CH_LEVEL || ev.p == P_CH_TYPE) { PSET(p, P_CH_LEVEL, 110); PSET(p, P_CH_TYPE, 1); }
            if (ev.p == P_CH_TYPE) PSET(p, P_CH_TYPE, ev.from);
            PSET(p, ev.p, ev.from);
            e.setPatch(p);
            NON(48); NON(55); NON(60);
            std::vector<float> L(48000), R(48000);
            const int W = 64;
            auto hf = [&](int w) { double s = 0; for (int i = w * W + 2; i < (w + 1) * W; i++) { float a = L[i] - 2 * L[i - 1] + L[i - 2], b = R[i] - 2 * R[i - 1] + R[i - 2]; s += a * a + b * b; } return s; };
            e.render(L.data(), R.data(), 24000);
            e.render(L.data(), R.data(), 1777);    /* (off the half second: not where an echo of the first notes lands) */
            std::vector<double> before;
            for (int w = 0; w < 1777 / W; w++) before.push_back(hf(w));
            std::nth_element(before.begin(), before.begin() + before.size() / 2, before.end());
            ESET(e, ev.p, ev.to);
            e.render(L.data(), R.data(), 4800);
            double burst = 0;
            for (int w = 0; w < 720 / W + 1; w++) burst = std::max(burst, hf(w));
            std::vector<double> later;
            for (int w = 1440 / W; w < 3840 / W; w++) later.push_back(hf(w));
            std::nth_element(later.begin(), later.begin() + later.size() / 2, later.end());
            double usual = std::max(later[later.size() / 2], before[before.size() / 2]) + 1e-9;
            float ratio = (float)(burst / usual);
            std::printf("  click %-12s %.1f x\n", ev.what, ratio);
            if (ratio > worst) { worst = ratio; worstWhat = ev.what; }
        }
        std::printf("  clicks: worst %s %.1f x the sound's usual hiss\n", worstWhat, worst);
        CHECK(worst < 20.0f, "a click: %s, %.1f x the sound's usual hiss", worstWhat, worst);
    }
#undef PSET
#undef ESET
#undef NON
#undef FACTI
    /* MPE: a note's own bend and slide (on its channel) move that note only; another channel leaves it alone; with
       MPE off a bend on any channel moves every note, as before */
    {
        auto render = [&](bool mpe, int bendCh, int slideCh) {
            Engine e;
            e.prepare(48000.0); e.setPatch(LEGACY[0]); e.host(false, 0.0, 120.0, false);
            e.setMpe(mpe);
            e.noteChannel(3);
            e.noteOn(60, 0.8f);
            e.noteChannel(0);
            if (bendCh) e.mpeBend(bendCh, 0.5f);
            if (slideCh) e.mpeSlide(slideCh, 1.0f);
            std::vector<float> L(24000), R(24000);
            for (int i = 0; i < 24000; i += 256) e.render(L.data() + i, R.data() + i, std::min(256, 24000 - i));
            return L;
        };
        auto diff = [](const std::vector<float> &a, const std::vector<float> &b) {
            double d = 0;
            for (size_t i = 0; i < a.size(); i++) d += std::fabs((double)a[i] - b[i]);
            return d;
        };
        auto plain = render(true, 0, 0);
        double other = diff(plain, render(true, 2, 0)) + diff(plain, render(true, 0, 2));
        double own = diff(plain, render(true, 3, 0)), slide = diff(plain, render(true, 0, 3));
        double off = diff(render(false, 0, 0), render(false, 2, 0));
        std::printf("  MPE: own bend %.2f, own slide %.2f, other channel %.6f, MPE off %.2f\n", own, slide, other, off);
        CHECK(other < 1e-6, "MPE: bend/slide on another channel moved the note (%.6f)", other);
        CHECK(own > 1.0, "MPE: the note's own bend did nothing (%.3f)", own);
        CHECK(slide > 0.1, "MPE: the note's own slide did nothing (%.3f)", slide);
        CHECK(off > 1.0, "MPE off: a bend should move every note (%.3f)", off);
    }
    /* PEAK LINK: every parameter it sends, over its whole range, read back the way a Peak patch is read in
     * (dsp/PeakSysex.h) is the same value (the Peak's coarser knobs: within a step) */
    {
        PeakMidiMap map;
        auto back = [](PeakMidiMap::Xf xf, int u) {
            using X = PeakMidiMap;
            switch (xf) {
            case X::S: return u - 64;
            case X::S2: return u - 128;
            case X::RANGE: return u - 63;
            case X::COARSE: return peaksx::roundDiv((u - 128) * 12, 128);
            case X::FINE: return peaksx::roundDiv((u - 128) * 100, 128);
            case X::ENV2: return (u - 64) * 2;
            case X::MORE: return u - 4;
            case X::X2: return u * 2;
            case X::SX2: return (u - 64) * 2;
            case X::LFOSYNC: return peaksx::lfoSync(u);
            case X::DLYSYNC: return NDLYSYNC - 1 - u;
            case X::ARPSYNC: return NARPSYNC - 1 - u;
            case X::M1: return u + 1;
            default: return u;
            }
        };
        int bad = 0, n = 0;
        for (auto &e : map.entries) {
            const bool coarse = e.xf == PeakMidiMap::X2 || e.xf == PeakMidiMap::SX2 || e.xf == PeakMidiMap::ENV2 ||
                                e.xf == PeakMidiMap::COARSE || e.xf == PeakMidiMap::FINE;
            for (int v = PARAM[e.prm].lo; v <= PARAM[e.prm].hi; v++, n++) {
                int u = PeakMidiMap::encode(e.xf, v);
                int hi = e.kind == PeakMidiMap::PAIR ? 255 : 127;
                if (u < 0 || u > hi || std::abs(back(e.xf, u) - v) > (coarse ? 1 : 0)) {
                    if (bad++ < 6)
                        std::printf("  peak link: %s = %d -> %d -> %d\n", PARAM[e.prm].name, v, u, back(e.xf, u));
                }
            }
        }
        std::printf("  peak link: %d parameters, %d values checked\n", (int)map.entries.size(), n);
        CHECK(bad == 0, "peak link: %d values do not come back", bad);
        /* a pair's bytes: the top seven bits, then the lowest as 64 (as the Peak's two-byte values) */
        auto pr = PeakMidiMap::message({PeakMidiMap::PAIR, 29, 61, P_FREQ, PeakMidiMap::U2}, 201, 1);
        CHECK(pr.size() == 6 && pr[1] == 29 && pr[2] == 100 && pr[4] == 61 && pr[5] == 64, "peak link: CC pair bytes");
        auto nr = PeakMidiMap::message({PeakMidiMap::NRPN, 3, 2, P_MODE, PeakMidiMap::U}, 99, 2);
        CHECK(nr.size() == 9 && nr[0] == 0xB1 && nr[2] == 3 && nr[5] == 2 && nr[7] == 6 && nr[8] == 99, "peak link: NRPN bytes");
    }

    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}

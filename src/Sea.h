/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (PEQUOD) */
/* The dark sea under the flute: a film of 16 seconds that closes (tools/design/sea), decoded beside the window's own thread.
 * A picture of the film is 1408 x 816, brightness only: the sea, and below it what the glow of all open keys adds from row
 * 336 on. Both are stored as roots, so the dark keeps its fine steps; a table gives colour and film grain in one step. Nothing is computed unless a picture is asked for: a window that is
 * not seen costs nothing. Up to 1400 points wide the flute is laid over the sea here too, so the window draws one picture. */
#pragma once
#include "Pictures.h"
#include "Stage.h"
#include "film/pl_mpeg.h"
#include "film/tint.h"

class Sea : private juce::Thread
{
public:
    static constexpr int W = 1400, H = 576, FROM = 336; static constexpr double FRAME = 0.04;
    Sea() : juce::Thread("PEQUOD sea")
    {
        /* the film: inside the plugin, on the Mac beside it in the bundle (there the plugin exists twice, once for each processor) */
        for (int i = 0; ; i++) { int n = 0; const auto part = "sea_" + juce::String(i).paddedLeft('0', 2); const char *d = BinaryData::getNamedResource((part + "_bin").toRawUTF8(), n); if (d != nullptr) { film.append(d, (size_t)n); continue; }
            juce::MemoryBlock b; if (!juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory().getSiblingFile("Resources/film/" + part + ".bin").loadFileAsData(b)) break; film.append(b.getData(), b.getSize()); }
        if (const auto to = juce::SystemStats::getEnvironmentVariable("PEQUOD_FILM", {}); to.isNotEmpty()) juce::File(to).appendText(juce::String(film.getSize()) + "\n");      /* (the build asks whether it was found) */
        { const uint8_t end[20] { 0, 0, 1, 0xb7 }; film.append(end, 20); }      /* (the decoder reads a little ahead) */
        video = plm_video_create_with_buffer(plm_buffer_create_with_memory((uint8_t *)film.getData(), film.getSize(), 0), 1);
        juce::Random r(7); for (auto &g : grain) g = (uint16_t)(juce::jlimit(0, 15, (int)((r.nextFloat() + r.nextFloat()) * 8)) << 8);
        for (int g = 0; g < 16; g++) for (int i = 0; i < 256; i++) { const auto *t = SEA_TINT[0][i]; const float n = ((float)g - 7.5f) / 8 * (1.8f + 0.03f * t[1]); tint[g << 8 | i] = 0xff000000u | byte(t[0] + n) << 16 | byte(t[1] + n) << 8 | byte(t[2] + n); }
        for (int i = 0; i < 256; i++) { const auto *t = SEA_TINT[1][i]; ember[i] = (uint32_t)t[0] << 16 | (uint32_t)t[1] << 8 | t[2]; }
        for (int k = 0; k < stage::KEYS; k++) for (int x = 0; x < W; x++) { auto rise = [x](float at) { return 0.5f + 0.5f * std::tanh(((float)x - at) / 38.0f); }; share[k][x] = rise(stage::EDGE[k]) - rise(stage::EDGE[k + 1]); }
        startThread(juce::Thread::Priority::low);
    }
    ~Sea() override { signalThreadShouldExit(); notify(); stopThread(4000); plm_video_destroy(video); }
    /* how far every key stands open, and the breath: the glow of the pictures to come */
    void light(const float lift[stage::KEYS], float breath) { for (int k = 0; k < stage::KEYS; k++) keys[k] = lift[k] * breath; }
    /* the window's size in real pixels, and the flute with holes where the water is (null: the window draws it itself). Whoever changes the flute's pixels holds the lock */
    void fit(int w, int h, const juce::Image &flute) { const juce::ScopedLock l(lock); over = flute; wide_ = juce::jmin(w, W); high = w > W ? H : h; }
    juce::CriticalSection lock;
    void ask() { ready = false; asked = true; notify(); }
    /* the picture asked for, if it is ready; wait: the tests have no clock */
    bool next(juce::Image &out, bool wait)
    {
        if (wait) for (int i = 0; i < 2000 && !ready; i++) juce::Thread::sleep(1);
        if (!ready) return false; ready = false; out = pics::finished(both[turn]); turn ^= 1; return true;      /* (where the system's pictures are software, this one stays on the screen while the other is painted) */
    }
private:
    void run() override
    {
        while (!threadShouldExit()) {
            if (frame == nullptr) { frame = plm_video_decode(video); if (frame == nullptr) { plm_video_rewind(video); frame = plm_video_decode(video); } }      /* (one ahead) */
            if (frame == nullptr) { empty.resize((size_t)(1408 * (2 * H - FROM))); none.y = { 1408, (unsigned)(2 * H - FROM), empty.data() }; frame = &none; }      /* no film: the flute over black */
            if (asked.exchange(false)) { compute(*frame); frame = nullptr; ready = true; } else wait(-1); }
    }
    void compute(const plm_frame_t &f)
    {
        const juce::ScopedLock l(lock); const int w = wide_, h = high; auto &im = both[turn]; if (im.getWidth() != w || im.getHeight() != h) { im = juce::Image(juce::Image::ARGB, w, h, true, juce::SoftwareImageType()); } if (w != placed) for (int x = 0; x < w; x++) at[x] = place(x, w, W); placed = w;
        float open[W] {}; bool any = false; for (int k = 0; k < stage::KEYS; k++) if (const float v = keys[k]; v > 0.002f) { any = true; for (int x = 0; x < W; x++) open[x] += v * share[k][x]; }
        if (any) for (int x = 0; x < w; x++) weight[x] = (uint16_t)(256 * std::sqrt(juce::jlimit(0.0f, 1.0f, open[w == W ? x : at[x] >> 8])));
        const uint8_t *film0 = f.y.data; const int stride = (int)f.y.width; juce::Image::BitmapData d(im, juce::Image::BitmapData::writeOnly);
        std::unique_ptr<juce::Image::BitmapData> top; if (over.isValid()) top = std::make_unique<juce::Image::BitmapData>(over, juce::Image::BitmapData::readOnly);
        for (int y = 0; y < h; y++) {
            const int Y = h == H ? y << 8 : place(y, h, H); const uint8_t *s = line(film0 + (Y >> 8) * stride, stride, Y & 255, w, a);
            const uint16_t *g = grain + noise.nextInt(65536 - W); auto *o = (uint32_t *)d.getLinePointer(y); for (int x = 0; x < w; x++) o[x] = tint[g[x] | s[x]];
            if (any && (Y >> 8) >= FROM) {
                s = line(film0 + ((Y >> 8) + H - FROM) * stride, stride, Y & 255, w, a);
                for (int x = 0; x < w; x++) if (const uint32_t e = ember[(s[x] * weight[x]) >> 8]) {      /* added, full is full */
                    const uint32_t p = (o[x] & 0xff00ffu) + (e & 0xff00ffu), q = (o[x] & 0xff00u) + (e & 0xff00u), P = p & 0x1000100u, Q = q & 0x10000u;
                    o[x] = 0xff000000u | ((p | (P - (P >> 8))) & 0xff00ffu) | ((q | (Q - (Q >> 8))) & 0xff00u); } }
            if (top != nullptr) { const auto *t = (const uint32_t *)top->getLinePointer(y);
                for (int x = 0; x < w; x++) { const uint32_t c = t[x], m = 255 - (c >> 24); o[x] = 0xff000000u | (c + (((((o[x] & 0xff00ffu) * m) >> 8) & 0xff00ffu)) + (((((o[x] >> 8) & 0xffu) * m) & 0xff00u))); } } }
    }
    static int place(int x, int n, int full) { return juce::jlimit(0, (full - 1) * 256 - 1, (int)((((float)x + 0.5f) * (float)full / (float)n - 0.5f) * 256)); }
    static uint32_t byte(float v) { return (uint32_t)juce::jlimit(0, 255, juce::roundToInt(v)); }
    /* a row of the film, or what lies between two rows and between their points */
    const uint8_t *line(const uint8_t *s, int stride, int p, int w, uint8_t *o)
    {
        if (w == W) return s;
        for (int x = 0; x < W; x++) wide[x] = (uint8_t)((s[x] * (256 - p) + s[x + stride] * p) >> 8);
        for (int x = 0; x < w; x++) { const int q = at[x], e = q & 255; o[x] = (uint8_t)((wide[q >> 8] * (256 - e) + wide[(q >> 8) + 1] * e) >> 8); }
        return o;
    }
    juce::MemoryBlock film; plm_video_t *video = nullptr; juce::Image both[2], over; int turn = 0, placed = 0; plm_frame_t *frame = nullptr, none {}; std::vector<uint8_t> empty; int wide_ = W, high = H; std::atomic<bool> asked { false }; std::atomic<bool> ready { false }; std::atomic<float> keys[stage::KEYS] {};
    juce::Random noise; uint16_t grain[65536], weight[W]; uint32_t tint[4096], ember[256]; float share[stage::KEYS][W]; int at[W]; uint8_t a[W], wide[W];
};

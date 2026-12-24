/* SPDX-License-Identifier: MPL-2.0
 * KAVIAR - one breath, two bodies. No samples.
 * The body is SAUNA's lip-driven pipe with its own fundamental; an organ pipe from HEILANDZACK stands an octave below it;
 * a blown tube gives the air. They are bound to one line and glide together. The lows stay dry and in the middle,
 * only what lies above them gets a room. */
#pragma once
#include "hz/sounds.h"
#include "sn/sauna.h"
#include <memory>
namespace kv
{
constexpr int BL = 32, KEYLO = 22, KEYHI = 60;
#include "level.inc"
struct HP2 { float a[2] {}, b[2] {}; float run(int c, float x, float g) { a[c] += g * (x - a[c]); x -= a[c]; b[c] += g * (x - b[c]); return x - b[c]; } };
/* takes one tone out and nothing else; it follows the note */
struct Notch { float c = 0, k = 0, d = 1, x1[2] {}, x2[2] {}, y1[2] {}, y2[2] {}; void set(float w, float q) { c = -2 * std::cos(w); const float al = std::sin(w) / (2 * q); d = 1 / (1 + al); k = 1 - al; }
    float run(int h, float x) { const float y = (x + c * x1[h] + x2[h] - c * y1[h] - k * y2[h]) * d; x2[h] = x1[h]; x1[h] = x; y2[h] = y1[h]; y1[h] = y; return y; } };
struct Knobs { float pipe = .70f, sub = .55f, air = .50f, bite = .38f, glide = .30f, keys = .34f, room = .42f; };
struct Engine
{
    Knobs k; float breath = 0, bend = 0, vibrato = 0, sag = 0; bool even = true;      /* breath 0..1: how hard it is blown; bend in semitones; sag 0..1: the breath has to build up first; even: the table that makes the keys equally loud */
    int key = -1; float env = 0;      /* for the picture */
    void prepare(float rate)
    {
        sr = rate; at48 = 48000.f / rate; room = std::make_unique<hz::Church>(); room->prepare(sr); room->still = true; room->set(2.6f);
        for (auto &p : pipe) p = hz::Pipe(); tube = std::make_unique<pk::Engine>(); tube->prepare(sr);
        auto &s = tube->s; s.mono = true; s.inst = pk::CONTRABASS; s.air = .85f; s.life = .35f; s.vib = 0; s.warm = .5f; s.room = 0; s.spread = 0; s.volume = .55f;
        using namespace sna; body = std::make_unique<sna::Engine>(); body->prepare(sr, BL); float v[NPARAMS]; presetValues(1, v);
        v[R_BYPASS] = 1; v[R_MIX] = 0; v[S_GAIN] = .46f; v[M_BREATH_GEN] = .36f; v[M_BREATH_LPF] = .08f; v[V_SPREAD] = 0; v[V_GLIDE] = .15f; v[V_BEND] = 24; v[V_MPE] = 0; v[M_PRESS_GEN] = v[M_PRESS_LPF] = 0;
        for (int i = 0; i < NPARAMS; ++i) body->setParam(i, v[i]); biteNow = glideNow = -1;
        h1 = h2 = HP2(); no1 = no2 = Notch(); own = 0; lp[0][0] = lp[0][1] = lp[1][0] = lp[1][1] = 0; so = st = sg = 0; gm = rm = 0; cur = nullptr; key = -1; br = .3f; ev = 1; quiet = 1 << 20; phr = rest = 0; inh = 0; knock = Knock(); n1 = n2 = i1 = i2 = 0; env = 0; vph = 0; hf = target = 60; rest = 1; rise = 0; gate = 1; dip = 0; lazy = 1;
    }
    /* a new note: bound if another one sounds */
    void note(int n, float vel)
    {
        while (n < 21) n += 12; const bool bound = key >= 0; const int old = key; target = 440 * std::exp2((float)(n - 69) / 12); if (n == old) return;
        body->noteOn(0, n, vel); if (bound) body->noteOff(0, old); tube->noteOn(n, .75f); if (bound) tube->noteOff(old);
        if (!bound) { hf = target; cur = nullptr; for (auto &q : pipe) if (!q.live) { cur = &q; break; }
            if (cur) { oct = n < 27 ? 1.f : .5f; cur->start({ hz::SUBBASS, oct < 1 ? -12.f : 0.f, 1, 0, 2, -.30f }, 0, n, sr, vel, dice, (uint32_t)n, none, 0, 1, .7f); cur->gl = cur->gr = .7f; } 
            /* SAG: every phrase takes its own time to stand. What still rings from the last one is not cut off */
            rise = curve = 0; if (sag > 0) { rise = sag * (.24f + .42f * dice.uni()) * (1.25f - .5f * vel); curve = .7f + .8f * dice.uni(); floor = 1 - std::min(1.f, .25f + sag) * std::min(1.f, rest / .35f); if (rest >= .35f) gate = floor; } phr = 0; inh = 0; lazy = 1; }
        else { dip = sag * (.10f + .22f * dice.uni()); lazy = 1 + sag * (.55f * dice.uni() - .15f); }      /* bound: he gives way a little, and no two slides are alike */
        key = n; tap(bound ? .55f + .02f * (float)std::min(12, std::abs(n - old)) : .8f); quiet = 0;
    }
    void off() { if (key < 0) return; body->noteOff(0, key); tube->noteOff(key); if (cur) cur->stopIt(); cur = nullptr; tap(.45f); key = -1; rest = 0; }
    bool asleep() const { return quiet > (int)(.6f * sr); }
    void block(float *L, float *R)      /* BL samples */
    {
        if (asleep()) { std::fill(L, L + BL, 0.f); std::fill(R, R + BL, 0.f); env = 0; return; }
        const float dt = BL / sr; auto ease = [&](float per32) { return 1 - std::pow(1 - per32, at48); };
        if (std::abs(k.bite - biteNow) > 1e-4f) { biteNow = k.bite; body->setParam(sna::P_EMB, .30f + .21f * k.bite); body->setParam(sna::P_BRASS, .40f + .66f * k.bite); }
        const float glideT = lazy * .0065f * std::pow(15.f, k.glide * k.glide * .9f + .35f * k.glide); if (std::abs(glideT - glideNow) > 1e-6f) { glideNow = glideT; body->setParam(sna::V_GLIDE, std::clamp(std::log(glideT * 1.45f / .005f) / std::log(800.f), 0.f, 1.f)); }
        auto smo = [](float u) { u = std::clamp(u, 0.f, 1.f); return u * u * (3 - 2 * u); };
        dip *= std::exp(-dt / .09f); float air = std::clamp(breath, 0.f, 1.f) * (1 - dip), gateTo = 1;
        if (rise > 0) { air *= 1 - .42f * sag * (1 - smo(phr / (1.7f * rise))); if (phr < rise) gateTo = floor + (1 - floor) * std::pow(std::max(1e-4f, smo(phr / rise)), curve); if (phr > 2 * rise) rise = 0; }
        const float gc = 1 - std::exp(-1 / (.006f * sr)); br += (air - br) * ease(.02f); body->controller(0, 2, br); tube->expr = .45f + .55f * br;
        vph += dt * 4.6f; if (vph > 1) vph -= 1; const float vb = vibrato * std::sin(hz::TAU * vph), bent = bend + .32f * vb; body->pitchBend(0, std::clamp(bent / 24.f, -1.f, 1.f)); tube->bendAll = bent;
        hf += (target - hf) * (1 - std::exp(-dt / glideT)); const float now = hf * std::exp2(bent / 12);
        if (cur) { if (oct < 1 && now < 38) oct = 1; else if (oct >= 1 && now > 42) oct = .5f; cur->f = now * oct; }
        float l[BL], r[BL], x[BL] {}, y[BL] {}, p[BL], q[BL]; body->render(l, r, BL); for (auto &u : pipe) if (u.live) u.run(x, y, sr, 0, 0, 0); tube->render(p, q, BL);
        /* the knobs, 1.0 = as approved */
        auto law = [](float v, float def, float pow) { return std::pow(v / def, pow); };
        const float evTo = even ? std::pow(10.f, evenDb(69 + 12 * std::log2(now / 440)) / 20) : 1.f, gs = law(k.pipe, .70f, 1.5f), go = .3f * law(k.sub, .55f, 1.4f) * (oct < 1 ? std::clamp((now - 42) / 4, 0.f, 1.f) : std::clamp((40 - now) / 3, 0.f, 1.f) * 1.3f) * (.70f + .30f * br), gt = 1.25f * law(k.air, .50f, 1.3f) * (.55f + .45f * br), gr2 = .6f * law(k.room, .42f, 1.3f);
        /* in unison the two bodies would cancel each other by chance: at the very bottom the organ pipe alone holds the fundamental */
        const float ownTo = std::clamp((40 - now) / 3, 0.f, 1.f); no1.set(hz::TAU * now / sr, .9f); no2.set(hz::TAU * now / sr, .9f);
        const float ht = 1 - std::exp(-hz::TAU * now * 1.7f / sr), top = 1 - std::exp(-hz::TAU * (2600 + 4200 * br) / sr), hr = 1 - std::exp(-hz::TAU * 130 / sr), c = ease(.0008f * 1) , vg = 1 - std::pow(1 - br, 2.f); (void)vg;
        /* breathing in, a moment after a phrase has ended */
        if (key >= 0) { phr += dt; rest = 0; inh *= .8f; } else { rest += dt; const float a = (rest - .16f) / .34f; inh = phr > 1.2f && a > 0 && a < 1 ? std::sin(3.14159f * std::pow(a, 1.6f)) : 0.f; }
        const float inhale = inh * k.air * .040f, ih = 1 - std::exp(-hz::TAU * 1300 / sr), il = 1 - std::exp(-hz::TAU * 330 / sr);
        float A[BL], B[BL], e = 0;
        for (int i = 0; i < BL; ++i)
        {
            so += c * (go - so); st += c * (gt - st); sg += c * (gs - sg); gate += gc * (gateTo - gate); const float gx = ev * gate; ev += c * (evTo - ev);
            float w[2] = { sg * l[i], sg * r[i] }; own += c * (ownTo - own); for (int h = 0; h < 2; ++h) w[h] += own * (no1.run(h, w[h]) - w[h]); const float tb[2] = { p[i], q[i] };
            for (int h = 0; h < 2; ++h) { { float t = h1.run(h, tb[h], ht); t += own * (no2.run(h, t) - t); w[h] += st * t; } lp[h][0] += top * (w[h] - lp[h][0]); lp[h][1] += top * (lp[h][0] - lp[h][1]); w[h] = lp[h][1]; }
            const float kn = knock.run(*this), nz = dice.bi(); i1 += ih * (nz - i1); i2 += il * (i1 - i2); const float in = inhale * (i1 - i2) * 2;
            w[0] = gx * w[0] + kn + in; w[1] = gx * w[1] + kn * .9f + in;
            A[i] = h2.run(0, w[0], hr); B[i] = h2.run(1, w[1], hr); L[i] = w[0] + gx * so * x[i]; R[i] = w[1] + gx * so * y[i];
        }
        rm += .12f * at48 * (gr2 - rm); room->run(A, B, BL, 0, rm);
        for (int i = 0; i < BL; ++i) { L[i] += A[i]; R[i] += B[i]; e = std::max(e, std::max(std::abs(L[i]), std::abs(R[i]))); }
        if (!std::isfinite(e) || e > 60) { const auto keep = k; prepare(sr); k = keep; std::fill(L, L + BL, 0.f); std::fill(R, R + BL, 0.f); return; }
        if (e > 2e-6f || key >= 0 || rest < 1) quiet = 0; else quiet += BL;
        env += ((key >= 0 ? .25f + .75f * br : 0.f) - env) * (1 - std::exp(-dt / (key >= 0 ? .06f : .22f)));
    }
    /* at high rates the engine runs at half of it (so it sounds the same everywhere) */
    int latency() const { return body ? body->latency() : 0; }
private:
    /* a big padded key closes: the pad, the wood of the tube, a little click of the lever */
    struct Knock { float a = 0, p1 = 0, p2 = 0, f1 = 110, f2 = 330, z = 0, z2 = 0, n = 0; float run(Engine &o) { if (a < 1e-5f) return 0; const float t = 1 / o.sr; a *= 1 - 26 * t; n *= 1 - 260 * t; p1 += hz::TAU * f1 * t; p2 += hz::TAU * f2 * t; if (p1 > hz::TAU) p1 -= hz::TAU; if (p2 > hz::TAU) p2 -= hz::TAU;
        const float w = o.dice.bi() * n; z += .16f * o.at48 * (w - z); z2 += .16f * o.at48 * (z - z2); return a * (.55f * std::sin(p1) + .22f * std::sin(p2) * a) * .10f + z2 * .55f; } } knock;
    void tap(float how) { const float g = k.keys * k.keys * how * (.8f + .4f * dice.uni()) * 1.9f; if (g < 1e-4f) return; knock.a = std::min(1.f, knock.a * .5f + g); knock.n = std::min(1.f, g); knock.f1 = 92 + 46 * dice.uni(); knock.f2 = 270 + 150 * dice.uni(); if (knock.a <= g * 1.01f) knock.p1 = knock.p2 = 0; }
    static float evenDb(float n) { n = std::clamp(n, (float)KEYLO, (float)KEYHI - .001f) - KEYLO; const int i = (int)n; return EVEN[i] + (EVEN[i + 1] - EVEN[i]) * (n - (float)i); }
    float sr = 48000, at48 = 1, br = .3f, hf = 60, target = 60, so = 0, st = 0, sg = 0, ev = 1, own = 0, oct = .5f, gm = 0, rm = 0, biteNow = -1, glideNow = -1, phr = 0, rest = 1, rise = 0, curve = 1, floor = 0, gate = 1, dip = 0, lazy = 1, inh = 0, n1 = 0, n2 = 0, i1 = 0, i2 = 0, vph = 0, lp[2][2] {}; int quiet = 1 << 20;
    std::unique_ptr<hz::Church> room; std::unique_ptr<pk::Engine> tube; std::unique_ptr<sna::Engine> body; hz::Pipe pipe[8], *cur = nullptr; std::vector<hz::Pipe> none; hz::Rng dice; HP2 h1, h2; Notch no1, no2;
};
/* any block size, any rate */
struct Player
{
    Engine e; int half = 0; float l[BL * 4 + 8] {}, r[BL * 4 + 8] {}; int at = 0, have = 0;
    void prepare(float rate) { half = 0; while (rate > 64000 && half < 2) { rate *= .5f; ++half; } e.prepare(rate); for (auto &u : up) u = Up(); at = have = 0; }
    int latency() const { int n = e.latency(); for (int i = 0; i < half; ++i) n = n * 2 + Up::N - 1; return n; }
    void next(float &a, float &b) { if (at >= have) fill(); a = l[at]; b = r[at++]; }
    bool boundary() const { return at >= have; }
    int left() const { return have - at; }
private:
    struct Up { static constexpr int N = 32; float z[2][N * 2] {}; int w = 0; const float *h() const { static const struct T { float c[N * 2]; T() { double s = 0; for (int i = 0; i < N * 2; ++i) { const double t = i - (N - .5), q = 3.14159265358979 * t * .46; c[i] = (float)((t == 0 ? 1 : std::sin(q) / q) * (.42 + .5 * std::cos(3.14159265358979 * t / N) + .08 * std::cos(2 * 3.14159265358979 * t / N))); s += c[i]; } for (float &x : c) x *= (float)(2 / s); } } t; return t.c; }
        void run(const float *a, const float *b, float *x, float *y, int n) { const float *c = h(); for (int i = 0; i < n; ++i) { w = (w + N - 1) % N; z[0][w] = z[0][w + N] = a[i]; z[1][w] = z[1][w + N] = b[i]; for (int p = 0; p < 2; ++p) { float u = 0, v = 0; for (int j = 0; j < N; ++j) { u += c[j * 2 + p] * z[0][w + j]; v += c[j * 2 + p] * z[1][w + j]; } x[i * 2 + p] = u; y[i * 2 + p] = v; } } } } up[2];
    void fill() { e.block(l, r); have = BL; at = 0; for (int i = 0; i < half; ++i) { float a[BL * 2], b[BL * 2]; std::copy(l, l + have, a); std::copy(r, r + have, b); up[i].run(a, b, l, r, have); have *= 2; } }
};
}

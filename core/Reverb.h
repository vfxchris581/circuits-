// Memories of two parts whose behaviour is a dense field of echoes rather than a circuit equation:
// a reverb DSP chip, and the springs inside a reverb tank. Both run near 48 kHz whatever the solver's rate.
#pragma once
#include "Models.h"
#include <algorithm>
#include <cmath>
namespace gcl {
struct TwoPole { double a = 1, x = 0, y = 0; void set(double hz, double fs) { a = 1 - std::exp(-2 * 3.14159265358979 * hz / fs); } double operator()(double v) { x += a * (v - x); y += a * (x - y); return y; } };

// Eight delay lines in a loss-less mixing matrix, preceded by four diffusers: what a reverb chip runs as software.
class ReverbNet {
public:
    void prepare(double fs, const ReverbModel& m) {
        model = &m; dec = std::max(1, (int) (fs / 44000)); rate = fs / dec; static const double ms[8] = { 31.71, 37.11, 40.23, 44.14, 51.07, 57.31, 64.93, 73.29 }, dms[4] = { 4.771, 3.595, 12.73, 9.307 };
        int at = 0; auto line = [&](Line& l, double t) { l.at = at; l.len = std::max(8, (int) std::lround(t * rate * 1e-3)); l.pos = 0; at += l.len + 1; };
        line(pre, m.predelay * 1e3 + .2); for (int i = 0; i < 4; ++i) line(diff[i], dms[i] * std::sqrt(m.size)); for (int i = 0; i < 8; ++i) line(d[i], ms[i] * m.size);
        mem.assign((size_t) at, 0.f); in.set(11000, fs); out.set(11000, fs); decay = -1; }
    double tick(double x, double decayCv, double toneCv) {      // control inputs 0..1
        acc += in(x); if (++phase >= dec) { phase = 0; last = now; now = step(acc / dec, decayCv, toneCv); acc = 0; }
        return out(last + (now - last) * (phase + 1) / dec); }
    void copyFrom(const ReverbNet& o) { std::copy(o.mem.begin(), o.mem.end(), mem.begin()); pre = o.pre; std::copy(o.diff, o.diff + 4, diff); std::copy(o.d, o.d + 8, d); std::copy(o.lp, o.lp + 8, lp); std::copy(o.hp, o.hp + 8, hp); std::copy(o.g, o.g + 8, g); dcNow = o.dcNow; tcNow = o.tcNow; decay = o.decay; tone = o.tone; t60 = o.t60; damp = o.damp; level = o.level; lfo = o.lfo; phase = o.phase; acc = o.acc; last = o.last; now = o.now; in = o.in; out = o.out; }
    bool ready() const { return ! mem.empty(); }
private:
    struct Line { int at = 0, len = 1, pos = 0; };
    float& cell(Line& l, int k) { return mem[(size_t) (l.at + k)]; }
    double step(double x, double dc, double tc) {
        dc = std::clamp(dc, 0.0, 1.0); tc = std::clamp(tc, 0.0, 1.0);
        if (dcNow < 0) { dcNow = dc; tcNow = tc; } else { dcNow += .001 * (dc - dcNow); tcNow += .001 * (tc - tcNow); }      // controls glide over about 20 ms
        if (std::abs(dcNow - decay) > 1e-4 || std::abs(tcNow - tone) > 1e-4) { dc = decay = dcNow; tc = tone = tcNow; t60 = model->tmin * std::pow(model->tmax / model->tmin, dc); double e = 0; for (int i = 0; i < 8; ++i) { g[i] = std::pow(10, -3.0 * d[i].len / rate / t60); e += g[i] * g[i] / 8; } level = std::sqrt(1 - e) * 1.15; damp = 1 - std::exp(-2 * 3.14159265 * 1200 * std::pow(9.0, tc) / rate); }
        auto delay = [&](Line& l, double v) { const double y = cell(l, l.pos); cell(l, l.pos) = (float) v; if (++l.pos >= l.len) l.pos = 0; return y; };
        x = delay(pre, x); for (int i = 0; i < 4; ++i) { const double k = i < 2 ? .75 : .625, z = cell(diff[i], diff[i].pos), v = x - k * z; x = z + k * v; delay(diff[i], v); }
        if ((lfo += .7 / rate) >= 1) lfo -= 1;
        double y[8], s = 0, o = 0; const double tri = std::abs(2 * lfo - 1);      // slow drift on half the lines keeps the tail from ringing at fixed pitches
        for (int i = 0; i < 8; ++i) { auto& l = d[i]; double v = cell(l, l.pos); if (i & 1) { const double sh = (i & 2 ? tri : 1 - tri) * .00035 * rate; const int k = (int) sh; const double f = sh - k; int a = l.pos + k, b = a + 1; if (a >= l.len) a -= l.len; if (b >= l.len) b -= l.len; v = cell(l, a) * (1 - f) + cell(l, b) * f; }
            lp[i] += damp * (v - lp[i]); hp[i] += .0035 * (lp[i] - hp[i]); y[i] = (lp[i] - hp[i] * .5) * g[i]; s += y[i]; o += (i & 1 ? -v : v) * (i & 4 ? .8 : 1); }
        s *= .25; for (int i = 0; i < 8; ++i) delay(d[i], y[i] - s + (i & 2 ? -x : x) * .5);
        return o * 1.15 * level; }
    const ReverbModel* model = nullptr; std::vector<float> mem; Line pre, diff[4], d[8]; double lp[8] {}, hp[8] {}, g[8] {}; double rate = 48000, lfo = 0, dcNow = -1, tcNow = -1, decay = -1, tone = -1, t60 = 1, damp = .5, level = 1, acc = 0, last = 0, now = 0; int dec = 1, phase = 0; TwoPole in, out;
};

// Springs carry sound as a dispersive wave: treble travels later than bass, and each trip smears it further.
// Each spring is a long chain of all-pass sections inside a delay loop.
class SpringNet {
public:
    static constexpr int kStages = 84, kSprings = 3;
    void prepare(double fs, const TankModel& m) {
        dec = std::max(1, (int) (fs / 44000)); rate = fs / dec; k = std::max(1, (int) std::lround(rate / (2 * 4400.0))); static const double tr[kSprings] = { 1, 1.27, .81 }; int n = 0; for (int s = 0; s < kSprings; ++s) { len[s] = (int) (m.trip * tr[s] * rate); at[s] = n; n += len[s]; pos[s] = 0; fb[s] = -std::pow(10, -3 * (m.trip * tr[s] + .004) / m.t60); }
        mem.assign((size_t) n, 0.f); ap.assign((size_t) (kSprings * kStages * k), 0.f); apos = 0; in.set(5200, fs); out.set(5200, fs); for (auto& f : loop) f.set(6800, rate); }
    double tick(double x) { acc += in(x); if (++phase >= dec) { phase = 0; last = now; now = step(acc / dec); acc = 0; } return out(last + (now - last) * (phase + 1) / dec); }
    void copyFrom(const SpringNet& o) { std::copy(o.mem.begin(), o.mem.end(), mem.begin()); std::copy(o.ap.begin(), o.ap.end(), ap.begin()); std::copy(o.pos, o.pos + kSprings, pos); std::copy(o.loop, o.loop + kSprings, loop); std::copy(o.dc, o.dc + kSprings, dc); apos = o.apos; phase = o.phase; acc = o.acc; last = o.last; now = o.now; in = o.in; out = o.out; }
    bool ready() const { return ! mem.empty(); }
private:
    double step(double x) {
        double y = 0; for (int s = 0; s < kSprings; ++s) {
            float* line = &mem[(size_t) at[s]]; const double back = line[pos[s]]; int half = pos[s] - len[s] / 2; if (half < 0) half += len[s];
            auto tap = [&](double f) { int p = pos[s] - (int) (len[s] * f); if (p < 0) p += len[s]; return (double) line[p]; };      // small reflections from the joins in each spring
            y += (line[half] + .38 * tap(.71 + .03 * s) - .27 * tap(.87 - .04 * s) + .2 * tap(.62 + .05 * s)) * (s == 1 ? -1 : 1);      // the pickup sits at the far end, half a round trip away
            dc[s] += .004 * (back - dc[s]); double v = x + loop[s](back - dc[s]) * fb[s]; float* a = &ap[(size_t) (s * kStages * k + apos * kStages)];
            for (int i = 0; i < kStages; ++i) { const double w = a[i], u = v - .7 * w; v = .7 * u + w; a[i] = (float) u; }
            line[pos[s]] = (float) v; if (++pos[s] >= len[s]) pos[s] = 0; }
        if (++apos >= k) apos = 0; return y * .5; }
    std::vector<float> mem, ap; int len[kSprings] {}, at[kSprings] {}, pos[kSprings] {}, k = 1, apos = 0, dec = 1, phase = 0; double fb[kSprings] {}, dc[kSprings] {}, rate = 48000, acc = 0, last = 0, now = 0; TwoPole in, out, loop[kSprings];
};
}

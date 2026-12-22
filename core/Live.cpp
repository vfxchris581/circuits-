#include "Live.h"
#include <algorithm>
#include <cmath>
namespace gcl {
LiveCircuit::~LiveCircuit() { collect(); delete pending.exchange(nullptr); delete cur; delete old; }
void LiveCircuit::submit(std::unique_ptr<Engine> e, bool knob) {
    collect(); auto* s = new Slot; s->e = std::move(e); s->knob = knob;
    // A replacement that was never picked up may have been a full rebuild; keep that meaning.
    if (auto* prev = pending.exchange(nullptr)) { s->knob = s->knob && prev->knob; delete prev; }
    delete pending.exchange(s);
}
void LiveCircuit::retire(Slot* s) { if (! s) return; s->next = retired.load(std::memory_order_relaxed); while (! retired.compare_exchange_weak(s->next, s, std::memory_order_release, std::memory_order_relaxed)) {} }
void LiveCircuit::collect() { auto* s = retired.exchange(nullptr, std::memory_order_acquire); while (s) { auto* n = s->next; delete s; s = n; } }
LiveCircuit::Slot* LiveCircuit::takeFor(double rate) {
    auto* s = pending.exchange(nullptr, std::memory_order_acquire); if (! s) return nullptr;
    if (std::abs(s->e->sampleRate() - rate) < 1 || ! cur) return s;
    Slot* none = nullptr; if (! pending.compare_exchange_strong(none, s, std::memory_order_release)) retire(s);   // not its turn yet: put it back, unless a newer one arrived
    return nullptr;
}
void LiveCircuit::process(double* x, int n, double rate) {
    // Only the audio thread and submit() take from pending, and submit() frees only what it took itself.
    if (fade == 0 && pending.load(std::memory_order_acquire) != nullptr) if (auto* s = takeFor(rate)) {
        const bool cont = s->knob && cur && s->e->carryState(*cur->e);
        retire(old); old = cur; cur = s; ++swaps;
        fadeLen = fade = old ? std::max(1, (int) (s->e->sampleRate() * (cont ? 0.003 : 0.025))) : 0;
    }
    if (! cur) { std::fill(x, x + n, 0.0); return; }
    for (int i = 0; i < n; ++i) {
        const double in = x[i]; double y = cur->e->tick(in);
        if (fade > 0) {
            const double t = (double) fade / fadeLen, g = t * t * (3 - 2 * t); y = y * (1 - g) + old->e->tick(in) * g;
            if (--fade == 0) { retire(old); old = nullptr; }
        }
        x[i] = y;
    }
    failures.store(cur->e->failures(), std::memory_order_relaxed);
}
void LiveCircuit::probe(std::atomic<float>* nets, int max) const {
    if (! cur) return;
    double v[1024]; const int n = cur->e->numNets();
    if (n > 1024) return;
    cur->e->probe(v);
    for (int i = 0; i < std::min(n, max); ++i) nets[i].store((float) v[i], std::memory_order_relaxed);
}

void Oversampler::Half::init(int taps) {
    const int m = (taps - 1) / 2; const double beta = 9.0; h.assign((size_t) taps, 0);
    auto i0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 40; ++k) { t *= x / (2 * k) * (x / (2 * k)); s += t; } return s; };
    double sum = 0;
    for (int i = 0; i < taps; ++i) { const int d = i - m; const double r = (double) d / (m + 1); h[(size_t) i] = (d == 0 ? 0.5 : d % 2 == 0 ? 0 : std::sin(1.5707963267948966 * d) / (3.14159265358979323846 * d)) * i0(beta * std::sqrt(1 - r * r)) / i0(beta); sum += h[(size_t) i]; }
    for (auto& v : h) v /= sum;
    uz.assign((size_t) taps, 0); dz.assign((size_t) taps, 0); up = dp = 0;
}
void Oversampler::prepare(int f, int maxBlock) {
    stages = std::clamp(f, 0, 3); halves.assign((size_t) stages, {}); static const int taps[] = { 127, 47, 31 };
    for (int i = 0; i < stages; ++i) halves[(size_t) i].init(taps[i]);
    buf.assign((size_t) (maxBlock << stages), 0); tmp = buf;
}
double Oversampler::latency() const { double l = 0; for (int i = 0; i < stages; ++i) l += (double) (halves[(size_t) i].h.size() - 1) / (2 << i); return l; }
int Oversampler::up(const double* in, int n) {
    std::copy(in, in + n, buf.begin());
    for (auto& f : halves) {
        const int t = (int) f.h.size(); std::copy(buf.begin(), buf.begin() + n, tmp.begin());
        for (int i = 0; i < n; ++i) for (int k = 0; k < 2; ++k) {
            f.uz[(size_t) f.up] = k == 0 ? 2 * tmp[(size_t) i] : 0; double y = 0; int p = f.up;
            for (int j = 0; j < t; ++j) { y += f.h[(size_t) j] * f.uz[(size_t) p]; if (--p < 0) p = t - 1; }
            if (++f.up == t) f.up = 0;
            buf[(size_t) (2 * i + k)] = y;
        }
        n *= 2;
    }
    return n;
}
void Oversampler::down(double* out, int n) {
    for (int s = stages - 1; s >= 0; --s) {
        auto& f = halves[(size_t) s]; const int t = (int) f.h.size(), m = n << s;
        for (int i = 0; i < m; ++i) { for (int k = 0; k < 2; ++k) { f.dz[(size_t) f.dp] = buf[(size_t) (2 * i + k)]; if (k == 0) { double y = 0; int p = f.dp; for (int j = 0; j < t; ++j) { y += f.h[(size_t) j] * f.dz[(size_t) p]; if (--p < 0) p = t - 1; } tmp[(size_t) i] = y; } if (++f.dp == t) f.dp = 0; } }
        std::copy(tmp.begin(), tmp.begin() + m, buf.begin());
    }
    std::copy(buf.begin(), buf.begin() + n, out);
}
} // namespace gcl

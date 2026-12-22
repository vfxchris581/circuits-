// Runs a fixed-rate process inside a host running at another rate. Latency is constant.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace gcl {
class SincResampler {                 // windowed sinc, 48 taps, interpolated phase table
public:
    static constexpr int kTaps = 48, kPhases = 512;
    void prepare(double inRate, double outRate, int maxIn) {
        step = inRate / outRate; const double cut = std::min(1.0, outRate / inRate) * .94; table.assign((size_t) ((kPhases + 1) * kTaps), 0);
        for (int p = 0; p <= kPhases; ++p) { double s = 0; for (int t = 0; t < kTaps; ++t) { const double x = t - (kTaps / 2 - 1) - (double) p / kPhases, w = x / (kTaps / 2), a = 3.14159265358979323846; const double win = std::abs(w) >= 1 ? 0 : .42 + .5 * std::cos(a * w) + .08 * std::cos(2 * a * w); const double v = (std::abs(x) < 1e-9 ? cut : std::sin(a * cut * x) / (a * x)) * win; table[(size_t) (p * kTaps + t)] = v; s += v; } for (int t = 0; t < kTaps; ++t) table[(size_t) (p * kTaps + t)] /= s; }
        hist.assign((size_t) (kTaps + maxIn + 8), 0); have = kTaps / 2 - 1; pos = 0; }
    int process(const double* in, int n, double* out) {
        std::copy(in, in + n, hist.begin() + have); have += n; int k = 0;
        while ((int) pos + kTaps <= have) { const int i = (int) pos; const double f = (pos - i) * kPhases; const int p = (int) f; const double r = f - p; const double *a = &table[(size_t) (p * kTaps)], *b = a + kTaps, *h = &hist[(size_t) i]; double y = 0; for (int t = 0; t < kTaps; ++t) y += h[t] * (a[t] + r * (b[t] - a[t])); out[k++] = y; pos += step; }
        const int drop = std::min((int) pos, have); std::copy(hist.begin() + drop, hist.begin() + have, hist.begin()); have -= drop; pos -= drop; return k; }
private:
    std::vector<double> table, hist; double step = 1, pos = 0; int have = 0;
};
class RateBridge {
public:
    void prepare(double host, double inner, int maxBlock) { a.prepare(host, inner, maxBlock); const int m = (int) std::ceil(maxBlock * inner / host) + 4; b.prepare(inner, host, m); x.assign((size_t) m + 4, 0); y = x; z.assign((size_t) (maxBlock + 8 + (int) std::ceil(4 * host / inner)), 0); lat = SincResampler::kTaps / 2 + (int) std::ceil((SincResampler::kTaps / 2 + 1) * host / inner) + 4; fifo.assign((size_t) (lat + maxBlock * 2 + 64), 0); count = lat; }
    template <class F> void process(const double* in, double* out, int n, F&& f) {   // f(in, out, count) at the inner rate
        const int m = a.process(in, n, x.data()); if (m > 0) f(x.data(), y.data(), m); const int k = b.process(y.data(), m, z.data()); std::copy(z.begin(), z.begin() + k, fifo.begin() + count); count += k;
        const int take = std::min(n, count); std::copy(fifo.begin(), fifo.begin() + take, out); std::fill(out + take, out + n, 0.0); std::copy(fifo.begin() + take, fifo.begin() + count, fifo.begin()); count -= take; if (take < n) ++underruns; }
    int latency() const { return lat; } int underruns = 0;
private:
    SincResampler a, b; std::vector<double> x, y, z, fifo; int count = 0, lat = 0;
};
}

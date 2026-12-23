// Pitch measurement for the tuner. No JUCE, so it can be tested on its own.
#pragma once
#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>
namespace gcl {
struct Pitch { double hz = 0, clarity = 0, level = 0; };
// Normalised square-difference method: finds the period on a decimated copy, then re-measures it over as many
// periods as the window holds. That averages out noise and reads a steady note to a small fraction of a cent.
class PitchDetector {
public:
    static constexpr double kWindow = .19;                       // seconds of signal wanted
    Pitch analyse(const float* x, int n, double sr) {
        const int D = std::max(1, (int) (sr / 11000)); const double fs = sr / D; const int T = 8 * D;
        if (D != dec) { dec = D; h.assign((size_t) (2 * T + 1), 0); double s = 0; for (int i = -T; i <= T; ++i) { const double a = 3.14159265358979 * i * .40 / D, w = .5 + .5 * std::cos(3.14159265358979 * i / (T + 1)); h[(size_t) (i + T)] = (i ? std::sin(a) / a : 1) * w; s += h[(size_t) (i + T)]; } for (auto& v : h) v /= s; }
        y.clear(); double mean = 0, e = 0; for (int i = T; i + T < n; i += D) { double s = 0; for (int k = -T; k <= T; ++k) s += h[(size_t) (k + T)] * x[i + k]; y.push_back(s); mean += s; }
        const int M = (int) y.size(); if (M < 200) return {}; mean /= M; for (auto& v : y) { v -= mean; e += v * v; } Pitch p; p.level = std::sqrt(e / M); if (p.level < 3e-4) return p;
        const int top = std::min(M / 2, (int) (fs / 25)); d.assign((size_t) top + 2, 0); for (int t = 0; t <= top + 1; ++t) d[(size_t) t] = nsdf(t, M - top - 2);
        int t = 1; while (t < top && d[(size_t) t] > 0) ++t; double best = 0; std::vector<int> peaks; for (; t < top; ++t) if (d[(size_t) t] > 0 && d[(size_t) t] >= d[(size_t) t - 1] && d[(size_t) t] > d[(size_t) t + 1]) { const double a = d[(size_t) t - 1], c = d[(size_t) t], b = d[(size_t) t + 1], q = a - 2 * c + b, k = q < 0 ? .5 * (a - b) / q : 0; d[(size_t) t] = c - .25 * (a - b) * k; peaks.push_back(t); best = std::max(best, d[(size_t) t]); }
        if (peaks.empty() || best < .5) return p; int first = peaks[0]; for (int q : peaks) if (d[(size_t) q] >= .93 * best) { first = q; break; } auto [per, c] = around(first, M); p.clarity = c;
        for (int k = 2; per * k < M * .62; k = k < 4 ? k + 1 : k * 5 / 4 + 1) { const auto [q, cq] = around((int) std::lround(per * k), M); if (cq < .8 * c || std::abs(q / k - per) > per * .5 / k) break; per = q / k; }
        p.hz = fs / per; fundamental(p.hz, fs, M); return p;
    }
private:
    // The overtones of a stiff string run sharp and pull the period with them. The true note is the lowest partial, so
    // its frequency is read from how far its phase turns between two overlapping windows.
    void fundamental(double& hz, double fs, int M) const { const int w = M * 2 / 3, off = M - w; auto at = [&](double f, int from) { std::complex<double> s = 0, r = 1, st = std::polar(1., -6.283185307179586 * f / fs); for (int i = 0; i < w; ++i) { s += y[(size_t) (from + i)] * (.5 - .5 * std::cos(6.283185307179586 * (i + .5) / w)) * r; r *= st; } return s; };
        double sum = 0, wt = 0; for (int k = 1; k <= 2; ++k) { const auto a = at(hz * k, 0), b = at(hz * k, off); const double m = std::abs(b) * (k == 1 ? 6 : 1), turn = std::arg(b * std::conj(a) * std::polar(1., -6.283185307179586 * hz * k / fs * off)); const double f = (hz * k + turn / 6.283185307179586 * fs / off) / k; if (std::abs(centsBetween(f, hz)) < 30) { sum += f * m; wt += m; } if (k == 1 && std::abs(b) > .02 * p2(w)) break; } if (wt > 0) hz = sum / wt; }
    double p2(int w) const { double e = 0; for (auto v : y) e += v * v; return std::sqrt(e / (double) y.size()) * w; }
    static double centsBetween(double a, double b) { return 1200 * std::log2(a / b); }
    double nsdf(int t, int w) const { double r = 0, m = 0; for (int i = 0; i < w; ++i) { const double a = y[(size_t) i], b = y[(size_t) (i + t)]; r += a * b; m += a * a + b * b; } return m > 0 ? 2 * r / m : 0; }
    std::pair<double, double> around(int t, int M) const { t = std::clamp(t, 2, M - 60); double v[5]; const int w = M - t - 3; for (int i = 0; i < 5; ++i) v[i] = nsdf(t + i - 2, w); int b = 1; for (int i = 1; i < 4; ++i) if (v[i] > v[b]) b = i; const double a = v[b - 1], c = v[b], e = v[b + 1], q = a - 2 * c + e, s = q < 0 ? std::clamp(.5 * (a - e) / q, -1., 1.) : 0; return { t + b - 2 + s, c - .25 * (a - e) * s }; }
    int dec = 0; std::vector<double> h, y, d;
};
// Phase of the signal against a reference tone. It stands still when the string matches the reference exactly and
// turns once for every cycle of difference, which is what a strobe disc shows.
inline std::complex<double> strobe(const float* x, int n, long long firstSample, double sr, double ref) {
    const double cyc = ref / sr, base = std::fmod((double) (firstSample % 48000000LL) * cyc + std::fmod((double) (firstSample / 48000000LL) * 48000000. * cyc, 1.), 1.); std::complex<double> s = 0; const std::complex<double> st = std::polar(1., -6.283185307179586 * cyc); auto r = std::polar(1., -6.283185307179586 * base); double w = 0;
    for (int i = 0; i < n; ++i) { const double g = .5 - .5 * std::cos(6.283185307179586 * (i + .5) / n); s += (double) x[i] * g * r; w += g; r *= st; } return s * (2 / w);
}
inline double centsBetween(double hz, double ref) { return 1200 * std::log2(hz / ref); }
}

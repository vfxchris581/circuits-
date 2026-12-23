// A plucked-string model used for tests, preset levels and demonstration audio. Output is about 0.1 to 0.4 peak, like a humbucker.
#pragma once
#include <cmath>
#include <vector>
#include <random>
struct Guitar {
    double sr; std::vector<float> out; std::mt19937 rng { 5 }; explicit Guitar(double r, double secs) : sr(r), out((size_t) (r * secs), 0.f) {}
    // mute: 0 open string .. 1 tight palm mute. bend in semitones reached after bendTime.
    void pluck(double t, double midi, double len, double vel = 1, double mute = 0, double bend = 0, double bendTime = .25, double vib = 0) {
        const double f0 = 440 * std::pow(2, (midi - 69) / 12); std::uniform_real_distribution<double> u(-1, 1); const int parts = std::min(60, (int) (sr * .42 / f0)); const double B = 4e-5 * std::pow(2, (52 - midi) / 14), pos = .13, pick = .17, dec = mute > 0 ? .10 + .25 * (1 - mute) : 3.2 * std::pow(2, (52 - midi) / 20);
        const size_t a = (size_t) std::max(0., t * sr), n = std::min(out.size() > a ? out.size() - a : 0, (size_t) ((len + .08) * sr)); std::vector<double> ph((size_t) parts + 1), am((size_t) parts + 1), dk((size_t) parts + 1), ra((size_t) parts + 1);
        for (int k = 1; k <= parts; ++k) { const double hf = std::exp(-k * f0 / (mute > 0 ? 1500 : 5200)); am[(size_t) k] = std::sin(3.14159 * k * pos) / (k * .55 + .45) * std::abs(std::sin(3.14159 * k * pick)) * hf * (1 + .12 * u(rng)); dk[(size_t) k] = std::exp(-1 / (sr * dec / (1 + .045 * k * (mute > 0 ? 3 : 1)))); ra[(size_t) k] = k * std::sqrt(1 + B * k * k); ph[(size_t) k] = 0; }
        for (size_t i = 0; i < n; ++i) { const double s = (double) i / sr, b = bend * std::min(1., s / bendTime) + (vib > 0 && s > .25 ? vib * std::sin(6.2832 * 5.6 * (s - .25)) : 0), w = 6.283185307 * f0 * std::pow(2, b / 12) / sr; double y = 0; for (int k = 1; k <= parts; ++k) { auto& p = ph[(size_t) k]; p += w * ra[(size_t) k]; if (p > 6.283185307) p -= 6.283185307 * std::floor(p / 6.283185307); y += std::sin(p) * am[(size_t) k]; am[(size_t) k] *= dk[(size_t) k]; }
            const double env = std::min(1., s / .0012) * (s > len ? std::exp(-(s - len) * 70) : 1); const double pickn = s < .006 ? .05 * u(rng) * (1 - s / .006) : 0; out[a + i] += (float) ((y * .42 + pickn) * vel * env); }
    }
    void chord(double t, std::initializer_list<double> notes, double len, double vel = 1, double mute = 0, double strum = .012) { double k = 0; for (double m : notes) { pluck(t + k, m, len - k, vel * .72, mute); k += strum; } }
};

#include "Cabinet.h"
#include <algorithm>
#include <cmath>
#include <complex>
namespace gcl {
static constexpr double kPi = 3.14159265358979323846, kC = 343.0;
using Cx = std::complex<double>;
const std::vector<SpeakerModel>& speakers() {
    static const std::vector<SpeakerModel> s {
        { "British V30-type 12", 12, 75, .45, 5000, { { 110, 1.5, 1 }, { 450, -2, .9 }, { 2300, 5.5, 1.6 }, { 3300, 3.5, 2.5 }, { 4200, 3, 3 } }, 1.0, 60 },
        { "British Greenback-type 12", 12, 75, .7, 4600, { { 130, 1.5, 1 }, { 400, 1.5, .8 }, { 1300, 1.5, 1.2 }, { 2600, 5, 1.8 }, { 3800, 2, 3 } }, .7, 25 },
        { "British Creamback-type 12", 12, 75, .55, 4700, { { 120, 2, 1 }, { 500, 1, .8 }, { 2400, 4.5, 1.7 }, { 3600, 2.5, 3 } }, .9, 65 },
        { "British G12H-type 12", 12, 55, .5, 5200, { { 95, 2.5, 1 }, { 600, -1.5, .9 }, { 2800, 5.5, 1.8 }, { 4300, 4, 3 } }, .9, 30 },
        { "British alnico blue-type 12", 12, 75, .6, 5400, { { 140, 1, 1 }, { 1100, 1.5, 1 }, { 2500, 5, 1.5 }, { 4500, 5, 2.5 } }, .6, 15 },
        { "American C12N-type 12", 12, 98, .9, 5600, { { 160, 2, 1 }, { 700, -2.5, .9 }, { 2900, 4.5, 1.6 }, { 4800, 4.5, 2.5 } }, .7, 50 },
        { "American EVM12L-type 12", 12, 55, .3, 4900, { { 120, .5, 1 }, { 1600, 2, 1 }, { 3300, 3.5, 2 } }, 2.4, 200 },
        { "American D120F-type 12", 12, 65, .4, 6200, { { 150, .5, 1 }, { 2100, 2.5, 1.2 }, { 5000, 4, 2 } }, 1.5, 100 },
        { "American Legend-type 12", 12, 80, .7, 4900, { { 130, 2, 1 }, { 500, -1, .9 }, { 2400, 4.5, 1.6 }, { 3900, 3, 3 } }, 1.0, 75 },
        { "American 10 inch alnico", 10, 100, .8, 6000, { { 180, 2, 1 }, { 800, -1.5, 1 }, { 3100, 4.5, 1.6 }, { 5200, 4, 2.5 } }, .6, 30 },
        { "American 8 inch", 8, 125, 1.0, 6200, { { 220, 2.5, 1 }, { 1200, 1, 1 }, { 3600, 5, 1.6 } }, .5, 10 } };
    return s;
}
const std::vector<BoxModel>& boxes() {
    static const std::vector<BoxModel> b { { "1x8 open back", 1, 1, 8, 1, 14 }, { "1x10 open back", 1, 1, 10, 1, 25 }, { "1x12 open back", 1, 1, 12, 1, 45 }, { "1x12 closed back", 1, 1, 12, 0, 45 }, { "2x10 open back", 2, 1, 10, 1, 55 },
        { "2x12 open back", 2, 1, 12, 1, 90 }, { "2x12 semi-open", 2, 1, 12, .45, 95 }, { "2x12 closed back", 2, 1, 12, 0, 95 }, { "4x10 open back", 2, 2, 10, 1, 110 },
        { "4x12 closed back", 2, 2, 12, 0, 150 }, { "4x12 oversized closed back", 2, 2, 12, 0, 185 }, { "4x12 vintage light-ply", 2, 2, 12, .08, 135 } };
    return b;
}
const std::vector<MicModel>& mics() {
    static const std::vector<MicModel> m { { "Dynamic 57-type", 90, 14000, { { 200, -1, .8 }, { 5800, 5.5, 1.3 }, { 9500, 2, 2 } }, 0, 1 }, { "Dynamic 421-type", 50, 16000, { { 100, 1, .8 }, { 5000, 4, 1 } }, 0, 1 },
        { "Dynamic 609-type", 60, 14000, { { 400, -1, .8 }, { 4200, 4, 1.4 } }, 0, 1 }, { "Ribbon 121-type", 35, 11000, { { 120, 1.5, .7 }, { 3500, -1.5, .8 }, { 7000, -2, 1 } }, 1, 0 },
        { "Ribbon 160-type", 50, 13000, { { 5000, 1.5, 1 } }, .3, .7 }, { "Condenser 87-type", 25, 19000, { { 9000, 2, 1 } }, 0, 1 }, { "Condenser 414-type", 22, 20000, { { 4000, .8, 1 }, { 12000, 2.5, 1.2 } }, 0, 1 }, { "Measurement (flat, omni)", 5, 22000, {}, 0, 0 } };
    return m;
}
static double peakDb(const Peak& p, double f) { const double x = std::log2(f / p.hz) * p.q; return p.db * std::exp(-x * x * 1.4); }
static double bessel(double x) {                         // 2 J1(x)/x, piston directivity (libc++ has no cyl_bessel_j)
    x = std::abs(x); if (x < 1e-3) return 1;
    if (x < 8) { const double y = x * x; return 2 * (72362614232.0 + y * (-7895059235.0 + y * (242396853.1 + y * (-2972611.439 + y * (15704.48260 + y * -30.16036606))))) / (144725228442.0 + y * (2300535178.0 + y * (18583304.74 + y * (99447.43394 + y * (376.9991397 + y))))); }
    const double z = 8 / x, y = z * z, xx = x - 2.356194491; return 2 / x * std::sqrt(0.636619772 / x) * (std::cos(xx) * (1 + y * (.183105e-2 + y * (-.3516396496e-4 + y * .2457520174e-5))) - z * std::sin(xx) * (.04687499995 + y * (-.2002690873e-3 + y * .8449199096e-5)));
}
static void fft(std::vector<Cx>& a, bool inv) {
    const size_t n = a.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1) { const double g = 2 * kPi / (double) len * (inv ? 1 : -1); std::vector<Cx> w(len / 2); for (size_t k = 0; k < len / 2; ++k) w[k] = std::polar(1.0, g * (double) k); for (size_t i = 0; i < n; i += len) for (size_t k = 0; k < len / 2; ++k) { Cx u = a[i + k], v = a[i + k + len / 2] * w[k]; a[i + k] = u + v; a[i + k + len / 2] = u - v; } }
    if (inv) for (auto& x : a) x /= (double) n;
}
StereoIr makeCabinetIr(const CabSettings& c, double fs) {
    const auto& sp = speakers()[(size_t) std::clamp(c.speaker, 0, (int) speakers().size() - 1)]; const auto& bx = boxes()[(size_t) std::clamp(c.box, 0, (int) boxes().size() - 1)];
    const double open = c.back < 0 ? bx.back : c.back, radius = sp.inches * 0.0254 * 0.42, pitch = bx.inches * 0.0254 * 1.12;
    const size_t N = fs > 100000 ? 16384 : 8192; std::vector<Cx> L(N), R(N);
    // Box loading: a sealed box stiffens the suspension, an open back leaves a dipole that cancels bass.
    const double air = 90.0 * bx.cols * bx.rows * std::pow(sp.inches / 12, 4) * 0.6 / bx.litres, fc = sp.fs * std::sqrt(1 + air * (1 - open)), qc = sp.qts * std::sqrt(1 + air * (1 - open)) + .25;
    struct Path { double delay, gain, off, angle, dist; bool room; };
    double firstDelay[3] = { 0, 0, 0 }, minDelay = 1e9;
    std::vector<std::vector<Path>> all(3);
    for (int m = 0; m < 3; ++m) { auto& mic = c.mic[m]; if (! mic.on) continue;
        const double z = std::max(.005, mic.distanceCm * .01), nd = bx.cols * bx.rows; const int dsel = std::clamp(mic.driver, 0, (int) nd - 1);
        const double mx = (dsel % bx.cols) * pitch + mic.offCentre * radius, my = (dsel / bx.cols) * pitch + mic.heightCm * .01;
        double best = 1e9;
        for (int d = 0; d < nd; ++d) { const double dx = mx - (d % bx.cols) * pitch, dy = my - (d / bx.cols) * pitch, lat = std::hypot(dx, dy), dist = std::sqrt(lat * lat + z * z);
            const double g = 1 / std::sqrt(1 + (dist / radius) * (dist / radius)); all[(size_t) m].push_back({ dist / kC, g, std::atan2(lat, z), 0, dist, false }); best = std::min(best, dist / kC);
            if (c.room > 0) { const double sz = 1.5 + 6 * c.roomSize; const double img[5] = { 2 * .45, sz * 1.3, sz * 1.7, sz * 2.1, sz * 2.9 };    // floor, walls, ceiling
                for (int k = 0; k < 5; ++k) { const double pd = dist + img[k] * (1 + .037 * d); all[(size_t) m].push_back({ pd / kC, c.room * (k == 0 ? .8 : .6) * radius / pd * 3, .5 + .2 * k, 1.2, pd, true }); } } }
        firstDelay[m] = best; minDelay = std::min(minDelay, best); }
    for (int m = 0; m < 3; ++m) { auto& mic = c.mic[m]; if (! mic.on) continue; const auto& mm = mics()[(size_t) std::clamp(mic.model, 0, (int) mics().size() - 1)];
        // Minimum-phase response of driver, box and microphone, shared by every path...
        std::vector<Cx> H(N);
        for (size_t k = 0; k < N; ++k) { const double f = std::max(1.0, (double) (k <= N / 2 ? k : N - k) * fs / (double) N); double db = 0; for (auto& p : sp.peaks) db += peakDb(p, f); for (auto& p : mm.peaks) db += peakDb(p, f);
            const double r = f / fc; double mag = r * r / std::sqrt((1 - r * r) * (1 - r * r) + r * r / (qc * qc));
            mag /= std::sqrt(1 + std::pow(f / sp.top, 7)); mag *= 1 / std::sqrt(1 + std::pow(mm.lowHz / f, 4)) / std::sqrt(1 + std::pow(f / mm.highHz, 6));
            const double near = kC / (2 * kPi * f * std::max(.01, mic.distanceCm * .01 + .02)), grad = mm.cardioid * .5 + mm.figure8; mag *= std::sqrt(1 + grad * grad * near * near / (1 + near * near / 16));   // proximity effect
            if (open > 0) { const double dip = kC / (4 * (.30 + .5 * bx.inches * .0254)); mag *= 1 - open * (1 - std::min(1.0, f / dip)) * .55; }
            const double ang = mic.angleDeg * kPi / 180; mag *= 1 / std::sqrt(1 + std::pow(f / 6000 * std::sin(std::abs(ang)), 2)); H[k] = std::log(std::max(1e-7, mag * std::pow(10, db / 20))); }
        fft(H, true); for (size_t k = 1; k < N / 2; ++k) { H[k] *= 2; H[N - k] = 0; } fft(H, false); for (auto& h : H) h = std::exp(h);
        // ...then each driver and reflection arrives with its own delay, level and piston directivity.
        const double base = (c.align ? firstDelay[m] : minDelay) - 4 / fs;
        for (size_t k = 0; k <= N / 2; ++k) { const double f = (double) k * fs / (double) N, w = 2 * kPi * f; Cx sum = 0;
            for (auto& p : all[(size_t) m]) { const double ka = w * radius * (p.room ? 1.0 : .55) / kC; double dir = std::max(p.room ? 0.0 : .06, std::abs(bessel(ka * std::sin(std::min(p.off, 1.5))))); if (p.room) dir *= 1 / (1 + f / 4000);
                const double inc = p.off + mic.angleDeg * kPi / 180, pat = std::abs((1 - mm.cardioid * .5 - mm.figure8) + (mm.cardioid * .5 + mm.figure8) * std::cos(p.room ? p.angle : inc)); sum += p.gain * dir * pat * std::polar(1.0, -w * (p.delay - base)); }
            const Cx v = H[k] * sum * mic.level * (mic.invert ? -1.0 : 1.0); const double a = (mic.pan + 1) * kPi / 4; const Cx l = v * std::cos(a), r = v * std::sin(a); L[k] += l; R[k] += r; if (k > 0 && k < N / 2) { L[N - k] += std::conj(l); R[N - k] += std::conj(r); } } }
    L[0] = R[0] = 0; L[N / 2] = L[N / 2].real(); R[N / 2] = R[N / 2].real();
    // Level: unity average power gain between 100 Hz and 5 kHz, so switching cabinets keeps loudness.
    double e = 0; for (size_t k = 1; k < N / 2; ++k) { const double f = (double) k * fs / (double) N; if (f > 100 && f < 5000) { e += (std::norm(L[k]) + std::norm(R[k])) / f; } } double wsum = 0; for (size_t k = 1; k < N / 2; ++k) { const double f = (double) k * fs / (double) N; if (f > 100 && f < 5000) wsum += 1 / f; }
    const double g = e > 0 ? std::sqrt(2 * wsum / e) * .7071 : 0; fft(L, true); fft(R, true);
    const size_t len = (size_t) std::min((double) N * .9, fs * (c.room > 0 ? .085 : .045)); StereoIr o; o.l.resize(len); o.r.resize(len);
    for (size_t i = 0; i < len; ++i) { const double t = (double) i / (double) len, w = t < .75 ? 1 : .5 + .5 * std::cos(kPi * (t - .75) / .25); o.l[i] = (float) (L[i].real() * g * w); o.r[i] = (float) (R[i].real() * g * w); }
    return o;
}
void DriverNonlinearity::prepare(double fs, const SpeakerModel& s, double) {
    fs_ = fs; xm = s.xmax; const double w = 2 * kPi * s.fs * 1.2 / fs, q = .9, al = std::sin(w) / (2 * q), a0 = 1 + al; b0 = (1 - std::cos(w)) / a0; a1 = -2 * std::cos(w) / a0; a2 = (1 - al) / a0; x1 = x2 = heat = 0; kh = 1 - std::exp(-1 / (fs * .35)); kc = kh;
}
double DriverNonlinearity::tick(double v) {
    v *= drive; const double comp = 1 / std::sqrt(1 + .7 * heat), u = v * comp;              // hotter coil, higher resistance, less current
    const double x = b0 * u - a1 * x1 - a2 * x2; x2 = x1; x1 = x;                            // cone excursion below resonance
    const double r = x * 1.6 / xm, bl = 1 / (1 + r * r); heat += kh * (u * u - heat); return u * bl / drive;
}
}

#include "Models.h"
#include <algorithm>
#include <cmath>

namespace gcl {

// Tube constants: tools/fit_tubes.py, fitted to datasheet plate current, screen current,
// transconductance and plate resistance (checked again in tests/). Grid conduction uses the
// Dempwolf-Zoelzer form; its measured constants are for the 12AX7 and are scaled for the rest.
const std::vector<TriodeModel>& triodes() {
    static const std::vector<TriodeModel> t {
        { "12AX7", 101.8, 1.033, 1024.4, 805.2, 8733, 6.06e-4, 1.354, 13.9, 1.7e-12, 1.6e-12, 0.46e-12, 1.2 },
        { "ECC83", 101.8, 1.033, 1024.4, 805.2, 8733, 6.06e-4, 1.354, 13.9, 1.6e-12, 1.6e-12, 0.33e-12, 1.0 },
        { "12AT7", 65.42, 1.116, 409.42, 872.2, 7544, 1.0e-3, 1.354, 13.9, 1.5e-12, 2.2e-12, 0.5e-12, 2.5 },
        { "ECC81", 65.42, 1.116, 409.42, 872.2, 7544, 1.0e-3, 1.354, 13.9, 1.6e-12, 2.3e-12, 0.45e-12, 2.5 },
        { "12AU7", 21.05, 1.291, 1287.2, 75.37, 110, 1.0e-3, 1.354, 13.9, 1.5e-12, 1.6e-12, 0.5e-12, 2.75 },
        { "ECC82", 21.05, 1.291, 1287.2, 75.37, 110, 1.0e-3, 1.354, 13.9, 1.5e-12, 1.8e-12, 0.37e-12, 2.75 },
        { "5751", 73.56, 1.238, 1327.4, 457.7, 6667, 6.06e-4, 1.354, 13.9, 1.4e-12, 1.4e-12, 0.46e-12, 0.8 },
        { "12AY7", 40.06, 1.347, 2001.7, 437.9, 304.6, 7e-4, 1.354, 13.9, 1.3e-12, 1.3e-12, 0.6e-12, 1.5 },
        { "6SN7", 21.71, 1.303, 1281.5, 128.3, 602, 1.0e-3, 1.354, 13.9, 3.9e-12, 2.4e-12, 0.7e-12, 5.0 },
        { "6SL7", 70.44, 1.217, 1556.6, 394.8, 601.5, 6.5e-4, 1.354, 13.9, 2.8e-12, 3.0e-12, 3.8e-12, 1.0 } };
    return t;
}
const std::vector<PentodeModel>& pentodes() {
    static const std::vector<PentodeModel> t {
        { "EL34", 11.13, 1.36, 872.93, 3475.5, 52.31, 19.39, 0.00052, 2.5e-3, 1.4, 10, 1.1e-12, 15e-12, 8e-12, 25 },
        { "6CA7", 11.13, 1.36, 872.93, 3475.5, 52.31, 19.39, 0.00052, 2.5e-3, 1.4, 10, 1.1e-12, 15e-12, 8e-12, 25 },
        { "EL84", 21.12, 1.384, 629.71, 3358.1, 94.04, 18.86, 0.000381, 2.0e-3, 1.4, 10, 0.5e-12, 10.8e-12, 6.5e-12, 12 },
        { "6L6", 9.558, 1.341, 1586.3, 15479, 33.63, 11.75, 0.000597, 1.8e-3, 1.4, 10, 0.6e-12, 10e-12, 6.5e-12, 30 },
        { "5881", 9.532, 1.337, 1450.4, 16482, 34.2, 12.74, 0.000348, 1.8e-3, 1.4, 10, 0.4e-12, 10.8e-12, 6.5e-12, 23 },
        { "6V6", 8.853, 1.457, 3959.9, 30033, 60.06, 16.2, 0.000295, 1.3e-3, 1.4, 10, 0.7e-12, 9e-12, 7.5e-12, 14 },
        { "KT66", 8.439, 1.343, 1462.8, 12134, 42.96, 18.77, 0.000352, 1.8e-3, 1.4, 10, 1.1e-12, 14.5e-12, 10e-12, 25 },
        { "KT77", 8.788, 1.348, 884.74, 7934.4, 44.4, 16.03, 0.000147, 2.5e-3, 1.4, 10, 1e-12, 16.5e-12, 9e-12, 25 },
        { "KT88", 8.436, 1.341, 902.47, 25435, 42.78, 19.12, 0.000435, 2.5e-3, 1.4, 10, 1.2e-12, 16e-12, 12e-12, 40 },
        { "6550", 8.402, 1.347, 998.89, 7038.7, 43.68, 19.13, 0.000435, 2.5e-3, 1.4, 10, 0.8e-12, 15e-12, 10e-12, 35 } };
    return t;
}
const std::vector<DiodeModel>& diodes() {
    static const std::vector<DiodeModel> t {
        { "1N4148", 2.52e-9, 1.752, 0.568, 4e-12, 0, 0 },     { "1N914", 2.52e-9, 1.752, 0.568, 4e-12, 0, 0 },
        { "MA150", 2.3e-9, 1.72, 0.8, 3e-12, 0, 0 },
        { "1N34A germanium", 2e-7, 1.3, 7, 1e-12, 0, 0 },     { "1N270 germanium", 2.7e-7, 1.35, 5, 1e-12, 0, 0 },
        { "OA90 germanium", 2.8e-7, 1.6, 15, 1e-12, 0, 0 },
        { "1N4001", 14.11e-9, 1.984, 0.034, 15e-12, 0, 0 },   { "1N4007", 7.03e-9, 1.8, 0.034, 10e-12, 0, 0 },
        { "1N5817 Schottky", 3.17e-5, 1.373, 0.051, 110e-12, 0, 0 }, { "BAT41 Schottky", 1e-7, 1.05, 5, 2e-12, 0, 0 },
        { "Red LED", 9.32e-11, 3.73, 0.04, 20e-12, 0, 0 },   { "Green LED", 2.9e-12, 3.7, 1, 20e-12, 0, 0 }, { "Blue LED", 2.5e-15, 4.0, 2, 30e-12, 0, 0 },
        { "Zener 3.3V", 1e-9, 1.8, 10, 100e-12, 3.3, 0 },     { "Zener 5.1V", 1e-9, 1.8, 7, 80e-12, 5.1, 0 },
        { "Zener 9.1V", 1e-9, 1.8, 5, 50e-12, 9.1, 0 },       { "Zener 12V", 1e-9, 1.8, 6, 40e-12, 12, 0 },
        // Tube rectifiers: perveance from the datasheet plate drop (17 V, 44 V, 60 V at 225, 225, 125 mA)
        { "GZ34 rectifier", 0, 1, 0, 0, 0, 3.21e-3 }, { "5U4GB rectifier", 0, 1, 0, 0, 0, 7.71e-4 }, { "5Y3GT rectifier", 0, 1, 0, 0, 0, 2.69e-4 } };
    return t;
}
const std::vector<BjtModel>& bjts() {
    static const std::vector<BjtModel> t {
        { "2N5088", false, 5.9e-15, 1, 500, 2, 62, 4e-12, 4e-12 },   { "2N5089", false, 5.9e-15, 1, 700, 2, 62, 4e-12, 4e-12 },
        { "2N3904", false, 6.7e-15, 1, 220, 0.74, 74, 4.5e-12, 3.6e-12 }, { "2N2222A", false, 1.4e-14, 1, 200, 3, 74, 22e-12, 7.3e-12 },
        { "MPSA18", false, 3e-14, 1, 900, 2, 60, 4e-12, 3e-12 },     { "2SC1815", false, 1e-14, 1, 200, 3, 100, 6e-12, 2e-12 },
        { "BC108", false, 1.8e-14, 1, 330, 4, 80, 10e-12, 4e-12 },   { "BC109C", false, 1.8e-14, 1, 520, 4, 60, 10e-12, 4e-12 },
        { "2N3906 (PNP)", true, 1.4e-15, 1, 180, 4, 18.7, 8e-12, 9.7e-12 },
        { "AC128 (PNP germanium)", true, 1.2e-6, 1.05, 85, 8, 50, 150e-12, 60e-12 }, { "NKT275 (PNP germanium)", true, 7e-7, 1.05, 75, 6, 50, 120e-12, 40e-12 },
        { "OC44 (PNP germanium)", true, 4e-7, 1.03, 100, 6, 60, 40e-12, 10e-12 },    { "AC127 (NPN germanium)", false, 1e-6, 1.05, 100, 8, 50, 150e-12, 60e-12 } };
    return t;
}
const std::vector<JfetModel>& jfets() {
    static const std::vector<JfetModel> t { { "J201", 0.6e-3, -0.8, 0.004, 4e-12, 1.3e-12 }, { "2N5457", 3e-3, -1.6, 0.005, 4.5e-12, 1.5e-12 },
        { "2N5458", 6e-3, -2.5, 0.006, 4.5e-12, 1.5e-12 }, { "2N5952", 6e-3, -2.4, 0.008, 6e-12, 2e-12 }, { "MPF102", 8e-3, -3.2, 0.008, 7e-12, 3e-12 },
        { "2SK30A-GR", 4e-3, -2.2, 0.005, 8e-12, 2.6e-12 }, { "J113", 12e-3, -1.8, 0.01, 8e-12, 5e-12 } };
    return t;
}
const std::vector<MosfetModel>& mosfets() {
    static const std::vector<MosfetModel> t { { "2N7000", 2.1, 0.12, 0.01, 45e-12, 5e-12 }, { "BS170", 1.8, 0.17, 0.01, 35e-12, 5e-12 },
        { "IRF520", 3.2, 2.0, 0.01, 330e-12, 25e-12 }, { "LND150 (depletion)", -2.0, 1.0e-3, 0.002, 7.5e-12, 0.5e-12 } };
    return t;
}
const std::vector<OpAmpModel>& opamps() {
    // open-loop gain, gain-bandwidth, slew V/s, input R, output R, saturation below V+, above V-
    static const std::vector<OpAmpModel> t { { "JRC4558", 1e5, 3e6, 1.0e6, 5e6, 75, 1.0, 1.5 }, { "TL072", 2e5, 3e6, 13e6, 1e12, 120, 1.5, 1.5 },
        { "LM308 (30 pF)", 3e5, 1e6, 0.3e6, 4e7, 200, 1.0, 1.0 }, { "LM741", 2e5, 1e6, 0.5e6, 2e6, 75, 1.5, 2.0 }, { "OP07", 4e5, 0.6e6, 0.3e6, 5e7, 60, 1.5, 1.5 },
        { "NE5532", 1e5, 10e6, 9e6, 3e5, 30, 1.2, 1.2 }, { "OPA2134", 1e6, 8e6, 20e6, 1e13, 10, 1.2, 0.5 }, { "LM833", 3e5, 15e6, 7e6, 1.75e5, 37, 1.2, 1.2 },
        { "RC4559", 1e5, 4e6, 2e6, 1e6, 75, 1.0, 1.5 }, { "LM358", 1e5, 0.7e6, 0.3e6, 2e6, 300, 1.5, 0.1 } };
    return t;
}
const std::vector<CapModel>& caps() {
    static const std::vector<CapModel> t { { "Film", 0.05, 1e11 }, { "Ceramic", 0.5, 1e10 }, { "Electrolytic", 1.5, 1e8 }, { "Silver mica", 0.1, 1e12 }, { "Paper in oil", 2, 1e9 }, { "Tantalum", 2, 2e8 } };
    return t;
}
const std::vector<ResModel>& resistors() {
    static const std::vector<ResModel> t { { "Metal film", 0, 1 }, { "Carbon film", 0, 5 }, { "Carbon composition", 200, 10 }, { "Wirewound", 0, 5 } };
    return t;
}
std::vector<std::string> modelNames(Kind k) {
    std::vector<std::string> r; auto all = [&](auto& v) { for (auto& m : v) r.push_back(m.name); };
    switch (k) {
        case Kind::Triode: all(triodes()); break;   case Kind::Pentode: all(pentodes()); break;
        case Kind::Diode: all(diodes()); break;     case Kind::Bjt: all(bjts()); break;
        case Kind::Jfet: all(jfets()); break;       case Kind::Mosfet: all(mosfets()); break;
        case Kind::OpAmp: all(opamps()); break;     case Kind::Capacitor: all(caps()); break;
        case Kind::Resistor: all(resistors()); break;
        case Kind::Pot: r = { "Audio", "Linear", "Reverse audio" }; break;
        default: break;
    }
    return r;
}
void applyModelDefaults(Component& c) {
    if (c.kind == Kind::Capacitor) { auto& m = pick(caps(), c.model); c.params["esr"] = m.esr; c.params["leak"] = m.leak; }
    if (c.kind == Kind::Resistor) c.params["vcr"] = pick(resistors(), c.model).vcr;
}

double limExp(double x, double& d) {
    if (x > 60) { const double e = std::exp(60.0); d = e; return e * (1 + x - 60); }
    return d = std::exp(x);
}
static inline double softplus(double x, double& sig) {
    if (x > 35) { sig = 1; return x; }
    if (x < -35) { double e = std::exp(x); sig = e; return e; }
    double e = std::exp(x); sig = e / (1 + e); return std::log1p(e);
}
static inline void gridCurrent(double gg, double gx, double gc, double v, double& i, double& g) {
    double s, l = softplus(gc * v, s) / gc;
    if (l < 1e-9) { i = g = 0; return; }
    double p = gg * std::pow(l, gx); i = p; g = gx * p / l * s;
}
void evalTriode(const TriodeModel& m, const double* v, double* i, double* g) {
    gridCurrent(m.gg, m.gx, m.gc, v[0], i[0], g[0]); g[1] = 0;
    const double vp = v[1];
    if (vp <= 0) { i[1] = 0; g[2] = 0; g[3] = 0; return; }
    const double s2 = m.kvb + vp * vp, s = std::sqrt(s2);
    double sg; const double l = softplus(m.kp * (1 / m.mu + v[0] / s), sg);
    const double e = vp / m.kp * l;
    if (e < 1e-12) { i[1] = 0; g[2] = 0; g[3] = 0; return; }
    const double ip = 2 * std::pow(e, m.ex) / m.kg, d = m.ex * ip / e;
    i[1] = ip; g[2] = d * vp * sg / s; g[3] = d * (l / m.kp - vp * vp * sg * v[0] / (s * s2));
}
void evalPentode(const PentodeModel& m, double n, const double* v, double* i, double* g) {
    for (int k = 0; k < 9; ++k) g[k] = 0;
    gridCurrent(m.gg * n, m.gx, m.gc, v[0], i[0], g[0]);
    i[1] = i[2] = 0;
    const double vs = v[1], vp = std::max(v[2], 0.0);
    if (vs <= 0.01) return;
    double sg; const double l = softplus(m.kp * (1 / m.mu + v[0] / vs), sg), e = vs / m.kp * l;
    if (e < 1e-12) return;
    const double b = 2 * n * std::pow(e, m.ex), db = m.ex * b / e, eg = sg, es = l / m.kp - sg * v[0] / vs;
    const double at = std::atan(vp / m.kvb), h = at * (1 + m.lam * vp) / m.kg;
    const double dh = (v[2] > 0) ? ((1 + m.lam * vp) * m.kvb / (m.kvb * m.kvb + vp * vp) + at * m.lam) / m.kg : 0;
    i[2] = b * h; g[6] = db * eg * h; g[7] = db * es * h; g[8] = b * dh;
    const double x = std::exp(-vp / (0.12 * vs)), q = (1 + 3 * x) / m.kg2;
    i[1] = b * q; g[3] = db * eg * q; g[4] = db * es * q + b * 3 * x * vp / (0.12 * vs * vs) / m.kg2;
    g[5] = (v[2] > 0) ? -b * 3 * x / (0.12 * vs) / m.kg2 : 0;
}
void evalDiode(const DiodeModel& m, double v, double& i, double& g) {
    if (m.perv > 0) { if (v <= 0) { i = g = 0; } else { double r = std::sqrt(v); i = m.perv * v * r; g = 1.5 * m.perv * r; } return; }
    double d; const double nv = m.n * kVt; double e = limExp(v / nv, d);
    i = m.is * (e - 1); g = m.is * d / nv;
    if (m.bv > 0) { const double w = 0.05; double z = limExp((-v - m.bv) / w, d); i -= 5e-3 * z; g += 5e-3 * d / w; }
}
void evalBjt(const BjtModel& m, const double* vin, double* i, double* g) {
    const double sgn = m.pnp ? -1 : 1, be = sgn * vin[0], bc = sgn * vin[1], nv = m.nf * kVt;
    double de, dc; const double f = m.is * (limExp(be / nv, de) - 1), r = m.is * (limExp(bc / nv, dc) - 1);
    const double gf = m.is * de / nv, gr = m.is * dc / nv;
    const double ea = std::max(0.1, 1 - bc / m.vaf), dea = (1 - bc / m.vaf > 0.1) ? -1 / m.vaf : 0;
    const double ct = (f - r) * ea;
    i[0] = sgn * (f / m.bf + ct); g[0] = gf / m.bf + gf * ea; g[1] = -gr * ea + (f - r) * dea;
    i[1] = sgn * (r / m.br - ct); g[2] = -gf * ea;            g[3] = gr / m.br + gr * ea - (f - r) * dea;
}
void evalJfet(const JfetModel& m, const double* v, double* i, double* g) {
    double d; const double e = limExp(v[0] / kVt, d); i[0] = 1e-14 * (e - 1); g[0] = 1e-14 * d / kVt; g[1] = 0;
    const double beta = m.idss / (m.vp * m.vp);
    const bool rev = v[1] < 0; const double vds = std::abs(v[1]), ov = (rev ? v[0] - v[1] : v[0]) - m.vp;
    double id = 0, gm = 0, gd = 0;
    if (ov > 0) {
        const double cl = 1 + m.lam * vds;
        if (vds < ov) { const double q = 2 * ov * vds - vds * vds; id = beta * q * cl; gm = beta * 2 * vds * cl; gd = beta * ((2 * ov - 2 * vds) * cl + q * m.lam); }
        else { id = beta * ov * ov * cl; gm = beta * 2 * ov * cl; gd = beta * ov * ov * m.lam; }
    }
    if (! rev) { i[1] = id; g[2] = gm; g[3] = gd; } else { i[1] = -id; g[2] = -gm; g[3] = gm + gd; }
}
void evalMosfet(const MosfetModel& m, const double* v, double* i, double* g) {
    const JfetModel j { "", m.k * m.vth * m.vth, m.vth, m.lam, 0, 0 };   // same square law
    evalJfet(j, v, i, g); i[0] = 0; g[0] = 0;
    if (v[1] < 0) { double d; const double e = limExp(-v[1] / kVt, d); i[1] -= 1e-13 * (e - 1); g[3] += 1e-13 * d / kVt; }   // body diode
}
double potTaper(const std::string& t, double p) {
    p = std::clamp(p, 0.0, 1.0);
    auto audio = [](double x) { return (std::pow(81.0, x) - 1) / 80; };   // 10% of the track at mid rotation
    return t == "Audio" ? audio(p) : t == "Reverse audio" ? 1 - audio(1 - p) : p;
}
} // namespace gcl

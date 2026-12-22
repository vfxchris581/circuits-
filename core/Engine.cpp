#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <sstream>

namespace gcl {
static constexpr double kPi = 3.14159265358979323846, kGmin = 1e-12;

// ---------------------------------------------------------------- schematic -> primitives
Netlist flatten(const Circuit& c) {
    Netlist n; n.nets = findNets(c); n.nodes = n.nets.count;
    auto node = [&] { return n.nodes++; };
    auto R = [&](int a, int b, double r) { if (a != b) n.res.push_back({ a, b, 1 / std::max(r, 1e-3) }); };
    int key = 0;
    auto X = [&](int a, int b, bool cap, double val, double r) { if (a != b && val > 0) n.react.push_back({ a, b, cap, val, std::max(r, 0.0), key }); ++key; };
    using D = Netlist::Dev;
    for (auto& p : c.parts) {
        auto pin = [&](int i) { return n.nets.at(p.uid, i); };
        auto g = [&](const char* k) { return p.get(k); };
        auto pt = [](int a, int b) { return Netlist::Port { a, b, a, b }; };
        auto dev = [&](D t, const void* m, std::vector<Netlist::Port> ports, double a = 0, double b = 0, double d = 0) { n.dev.push_back({ t, p.uid, m, a, b, d, std::move(ports) }); };
        switch (p.kind) {
            case Kind::Ground: case Kind::Junction: case Kind::Count: break;
            case Kind::Input: { double r = std::max(1.0, g("rs")); R(pin(0), 0, r); n.src.push_back({ pin(0), 0, 1 / r, 0, true }); break; }
            case Kind::Output: n.outs.push_back({ pin(0), 1.0 }); break;
            case Kind::Supply: { double r = std::max(0.01, g("rs")); R(pin(0), 0, r); n.src.push_back({ pin(0), 0, g("value") / r, 0, false }); break; }
            case Kind::AcSource: { double r = std::max(0.01, g("rs")); R(pin(0), pin(1), r); n.src.push_back({ pin(0), pin(1), g("value") * std::sqrt(2.0) / r, g("freq"), false }); break; }
            case Kind::Resistor: {
                R(pin(0), pin(1), g("value"));
                if (g("vcr") > 0 && pin(0) != pin(1)) dev(D::Vcr, nullptr, { pt(pin(0), pin(1)) }, g("vcr") * 1e-6 / g("value"));
                break; }
            case Kind::Pot: { double t = potTaper(p.model, g("pos")), r = g("value"); R(pin(0), pin(1), std::max(1.0, r * t)); R(pin(1), pin(2), std::max(1.0, r * (1 - t))); break; }
            case Kind::Capacitor: X(pin(0), pin(1), true, g("value"), g("esr")); R(pin(0), pin(1), g("leak")); break;
            case Kind::Inductor: X(pin(0), pin(1), false, g("value"), std::max(1e-3, g("dcr"))); break;
            case Kind::Switch: R(pin(0), pin(1), g("pos") >= 0.5 ? 0.05 : 1e10); break;
            case Kind::SwitchDT: { bool b = g("pos") >= 0.5; R(pin(0), pin(1), b ? 1e10 : 0.05); R(pin(0), pin(2), b ? 0.05 : 1e10); break; }
            case Kind::Diode: {
                auto& m = pick(diodes(), p.model); int a = pin(0);
                if (m.rs > 0.3) { a = node(); R(pin(0), a, m.rs); }
                dev(D::Diode, &m, { pt(a, pin(1)) }); X(pin(0), pin(1), true, m.cj, 0); break; }
            case Kind::Triode: {
                auto& m = pick(triodes(), p.model); int P = pin(0), G = pin(1), k = pin(2);
                dev(D::Triode, &m, { pt(G, k), pt(P, k) });
                X(G, P, true, m.cgp, 0); X(G, k, true, m.cgk, 0); X(P, k, true, m.cpk, 0); break; }
            case Kind::Pentode: {
                auto& m = pick(pentodes(), p.model); double q = std::round(g("count")); int P = pin(0), sc = pin(1), G = pin(2), k = pin(3);
                dev(D::Pentode, &m, { pt(G, k), pt(sc, k), pt(P, k) }, q);
                X(G, P, true, m.cgp * q, 0); X(G, k, true, m.cgk * q, 0); X(P, k, true, m.cpk * q, 0); break; }
            case Kind::Bjt: {
                auto& m = pick(bjts(), p.model); int C = pin(0), B = pin(1), E = pin(2);
                dev(D::Bjt, &m, { pt(B, E), pt(B, C) }); X(B, E, true, m.cbe, 0); X(B, C, true, m.cbc, 0); break; }
            case Kind::Jfet: { auto& m = pick(jfets(), p.model); int d = pin(0), G = pin(1), S = pin(2);
                dev(D::Jfet, &m, { pt(G, S), pt(d, S) }); X(G, S, true, m.cgs, 0); X(G, d, true, m.cgd, 0); break; }
            case Kind::Mosfet: { auto& m = pick(mosfets(), p.model); int d = pin(0), G = pin(1), S = pin(2);
                dev(D::Mosfet, &m, { pt(G, S), pt(d, S) }); X(G, S, true, m.cgs, 0); X(G, d, true, m.cgd, 0); break; }
            case Kind::OpAmp: {
                // Two-stage macromodel: tanh input stage into the compensation cap gives open-loop gain,
                // gain-bandwidth and slew rate together; the swing is clamped to the actual supply pins.
                auto& m = pick(opamps(), p.model); const double cc = 30e-12, gm = 2 * kPi * m.gbw * cc, im = m.slew * cc;
                int x = node(), ip = pin(0), im_ = pin(1), o = pin(2), vp = pin(3), vn = pin(4);
                R(ip, im_, m.rin); X(x, 0, true, cc, 0); n.res.push_back({ x, 0, gm / m.a0 });
                dev(D::OpAmp, &m, { { ip, im_, 0, x }, pt(x, vp), pt(vn, x) }, gm, im);
                n.res.push_back({ o, 0, 1 / m.rout }); n.vccs.push_back({ 0, o, x, 0, 1 / m.rout }); break; }
            case Kind::OutputTransformer: case Kind::PowerTransformer: {
                const bool ot = p.kind == Kind::OutputTransformer; const double lp = g("lp");
                const double ratio = ot ? std::sqrt(g("zs") / g("zp")) : g("vs") / g("vp");
                const double vsat = ot ? std::sqrt(g("satp") * g("zp")) : 1.15 * g("vp"), fsat = ot ? g("satf") : 60;
                const int core = node();
                n.wind.reserve(n.wind.size() + 4);
                auto winding = [&](int a, int b, double turns, double r, double leak) {
                    if (a == b) return;
                    int i = node(); X(a, i, false, leak, r); n.wind.push_back({ i, b, core, turns }); };
                if (ot) { winding(pin(0), pin(1), .5, g("rp") / 2, g("leak") / 2); winding(pin(1), pin(2), .5, g("rp") / 2, g("leak") / 2); winding(pin(3), pin(4), ratio, g("rsec"), g("leak") * ratio * ratio / 2); }
                else { winding(pin(0), pin(1), 1, g("rp"), g("leak")); winding(pin(2), pin(3), ratio / 2, g("rsec") / 2, g("leak") * ratio * ratio / 4); winding(pin(3), pin(4), ratio / 2, g("rsec") / 2, g("leak") * ratio * ratio / 4); }
                R(core, 0, g("core"));
                dev(D::Core, nullptr, { pt(core, 0) }, lp, std::sqrt(2.0) * vsat / (2 * kPi * fsat)); break; }
            case Kind::Speaker: {
                // Electrical impedance of a real driver: voice coil, eddy losses and the motional resonance.
                const double z = g("z"), re = 0.8 * z, rm = std::max(1.0, g("peak") * z - re), w = 2 * kPi * g("fs"), q = g("q");
                int a = node(), b = node(); R(pin(0), a, re); X(a, b, false, g("le"), 0.01); R(a, b, z * 6);
                R(b, pin(1), rm); X(b, pin(1), true, q / (w * rm), 0); X(b, pin(1), false, rm / (w * q), 0.01); break; }
        }
    }
    // A net that touches only one pin floats; the solver ties it down but the user should know.
    std::vector<int> cnt((size_t) n.nets.count); for (auto& [k, i] : n.nets.of) ++cnt[(size_t) i];
    for (auto& p : c.parts) for (int i = 0; i < (int) info(p.kind).pins.size(); ++i) { int a = n.nets.at(p.uid, i);
        if (a > 0 && cnt[(size_t) a] == 1 && p.kind != Kind::Junction) n.warnings.push_back(p.name + " pin " + info(p.kind).pins[(size_t) i].name + " is not connected"); }
    if (n.outs.empty()) n.warnings.push_back("No output jack: the circuit is silent");
    return n;
}

// ---------------------------------------------------------------- small dense linear algebra
template <class T> static bool luFactor(T* a, int n, int* piv) {
    for (int k = 0; k < n; ++k) {
        int m = k; double best = std::abs(a[k * n + k]);
        for (int i = k + 1; i < n; ++i) if (double t = std::abs(a[i * n + k]); t > best) { best = t; m = i; }
        piv[k] = m; if (! (best > 1e-300)) return false;
        if (m != k) for (int j = 0; j < n; ++j) std::swap(a[k * n + j], a[m * n + j]);
        const T inv = T(1) / a[k * n + k];
        for (int i = k + 1; i < n; ++i) {
            T f = a[i * n + k] *= inv; if (f == T(0)) continue;
            T* ri = a + i * n; const T* rk = a + k * n; for (int j = k + 1; j < n; ++j) ri[j] -= f * rk[j];
        }
    }
    return true;
}
template <class T> static void luSolve(const T* a, int n, const int* piv, T* b) {
    for (int k = 0; k < n; ++k) if (piv[k] != k) std::swap(b[k], b[piv[k]]);
    for (int i = 1; i < n; ++i) { T t = b[i]; const T* r = a + i * n; for (int j = 0; j < i; ++j) t -= r[j] * b[j]; b[i] = t; }
    for (int i = n - 1; i >= 0; --i) { T t = b[i]; const T* r = a + i * n; for (int j = i + 1; j < n; ++j) t -= r[j] * b[j]; b[i] = t / r[i]; }
}

// ---------------------------------------------------------------- assembly and reduction
struct Companion { double g, sIn; double sv, ss; };     // current a->b = g v - sIn s ; s' = sv v + ss s
static Companion companion(const Netlist::React& e, double T, bool dc) {
    if (dc) { if (e.cap) return { 0, 0, 0, 0 }; double g = 1e6, D = 1 + g * e.r; return { g / D, 0, 0, 0 }; }
    const double g = e.cap ? 2 * e.val / T : T / (2 * e.val), D = 1 + g * e.r;
    return e.cap ? Companion { g / D, 1 / D, 2 * g / D, 2 * g * e.r / D - 1 } : Companion { g / D, -1 / D, 2 * g / D, 1 - 2 * g * e.r / D };
}
Engine::Vec Engine::assemble(double T, bool dc) const {
    Vec A((size_t) (n * n), 0.0);
    auto add = [&](int r, int c, double x) { if (r > 0 && c > 0) A[(size_t) ((r - 1) * n + c - 1)] += x; };
    auto G = [&](int a, int b, double g) { add(a, a, g); add(b, b, g); add(a, b, -g); add(b, a, -g); };
    for (int i = 1; i <= nn; ++i) add(i, i, kGmin);
    for (auto& r : net.res) G(r.a, r.b, r.g);
    for (auto& e : net.react) G(e.a, e.b, companion(e, T, dc).g);
    for (auto& e : net.vccs) { add(e.p, e.sp, e.gm); add(e.p, e.sn, -e.gm); add(e.n, e.sp, -e.gm); add(e.n, e.sn, e.gm); }
    for (size_t k = 0; k < net.wind.size(); ++k) {
        auto& w = net.wind[k]; const int b = nn + 1 + (int) k;
        add(w.a, b, 1); add(w.b, b, -1); add(w.core, b, -w.turns);
        add(b, w.a, 1); add(b, w.b, -1); add(b, w.core, -w.turns);
    }
    return A;
}
bool Engine::reduce(double T, bool dc) {
    Vec A = assemble(T, dc); std::vector<int> piv((size_t) n);
    if (! luFactor(A.data(), n, piv.data())) return false;
    const int ncol = nz + np; std::vector<Vec> cols((size_t) ncol, Vec((size_t) n, 0.0));
    auto inj = [&](Vec& c, int node, double x) { if (node > 0) c[(size_t) node - 1] += x; };
    std::vector<Companion> cp; for (auto& e : net.react) cp.push_back(companion(e, T, dc));
    for (int k = 0; k < ns; ++k) { auto& e = net.react[(size_t) k]; inj(cols[(size_t) k], e.a, cp[(size_t) k].sIn); inj(cols[(size_t) k], e.b, -cp[(size_t) k].sIn); }
    int ac = 0;
    for (auto& q : net.src) { int col = q.input ? inIdx : q.freq > 0 ? acIdx[(size_t) ac++] : constIdx; inj(cols[(size_t) col], q.a, q.amps); inj(cols[(size_t) col], q.b, -q.amps); }
    { int k = 0; for (auto& d : net.dev) for (auto& p : d.ports) { inj(cols[(size_t) (nz + k)], p.ip, -1); inj(cols[(size_t) (nz + k)], p.in, 1); ++k; } }
    for (auto& c : cols) luSolve(A.data(), n, piv.data(), c.data());
    auto at = [&](int col, int node) { return node > 0 ? cols[(size_t) col][(size_t) node - 1] : 0.0; };
    auto split = [&](Vec& z_, Vec& k_, int rows, auto f) {
        z_.assign((size_t) (rows * nz), 0); k_.assign((size_t) (rows * np), 0);
        for (int r = 0; r < rows; ++r) { for (int c = 0; c < nz; ++c) z_[(size_t) (r * nz + c)] = f(r, c); for (int c = 0; c < np; ++c) k_[(size_t) (r * np + c)] = f(r, nz + c); } };
    std::vector<Netlist::Port> ports; for (auto& d : net.dev) for (auto& p : d.ports) ports.push_back(p);
    split(P, K, np, [&](int r, int c) { return at(c, ports[(size_t) r].sp) - at(c, ports[(size_t) r].sn); });
    split(S, Sk, ns, [&](int r, int c) { auto& e = net.react[(size_t) r]; return cp[(size_t) r].sv * (at(c, e.a) - at(c, e.b)) + (c == r ? cp[(size_t) r].ss : 0.0); });
    split(Y, Yk, 1, [&](int, int c) { double t = 0; for (auto& o : net.outs) t += o.second * at(c, o.first); return t; });
    split(Xz, Xk, n, [&](int r, int c) { return cols[(size_t) c][(size_t) r]; });
    return true;
}

// ---------------------------------------------------------------- nonlinear devices
static inline double coreCurrent(double flux, double lp, double sat, double& d) {
    const double x = flux / sat, x2 = x * x, x8 = x2 * x2 * x2 * x2;   // linear inductance plus steep saturation past the knee
    d = (1 + 9 * x8) / lp; return flux / lp * (1 + x8);
}
void Engine::evalDevices(const double* vv, double* i, double* G, bool dc) const {
    int cores = 0;
    for (size_t k = 0; k < net.dev.size(); ++k) {
        auto& d = net.dev[k]; const int a = devAt[k]; const double* u = vv + a; double* c = i + a; double* g = G + a * 3;   // 3 columns per row
        switch (d.type) {
            case Netlist::Dev::Triode: { double t[4]; evalTriode(*(const TriodeModel*) d.model, u, c, t); g[0] = t[0]; g[1] = t[1]; g[3] = t[2]; g[4] = t[3]; break; }
            case Netlist::Dev::Pentode: evalPentode(*(const PentodeModel*) d.model, d.p0, u, c, g); break;
            case Netlist::Dev::Diode: evalDiode(*(const DiodeModel*) d.model, u[0], c[0], g[0]); break;
            case Netlist::Dev::Bjt: { double t[4]; evalBjt(*(const BjtModel*) d.model, u, c, t); g[0] = t[0]; g[1] = t[1]; g[3] = t[2]; g[4] = t[3]; break; }
            case Netlist::Dev::Jfet: { double t[4]; evalJfet(*(const JfetModel*) d.model, u, c, t); g[0] = t[0]; g[1] = t[1]; g[3] = t[2]; g[4] = t[3]; break; }
            case Netlist::Dev::Mosfet: { double t[4]; evalMosfet(*(const MosfetModel*) d.model, u, c, t); g[0] = t[0]; g[1] = t[1]; g[3] = t[2]; g[4] = t[3]; break; }
            case Netlist::Dev::OpAmp: {
                auto& m = *(const OpAmpModel*) d.model; const double th = std::tanh(d.p0 * u[0] / d.p1);
                c[0] = d.p1 * th; g[0] = d.p0 * (1 - th * th); g[1] = g[2] = 0;
// Output swing limits: soft-knee conductances to the actual supply pins.
                auto clampTo = [](double x, double& gg) { const double t = x / kVt; if (t > 35) { gg = 0.05; return 0.05 * x; } const double e = std::exp(t); gg = 0.05 * e / (1 + e); return 0.05 * kVt * std::log1p(e); };
                c[1] = clampTo(u[1] + m.headHi, g[4]); c[2] = clampTo(u[2] + m.headLo, g[8]); g[3] = g[5] = g[6] = g[7] = 0; break; }
            case Netlist::Dev::Core: {
                if (dc) { g[0] = 1e6; c[0] = 1e6 * u[0]; }
                else { const double h = 0.5 / fs; double q; c[0] = coreCurrent(coreFlux[(size_t) cores] + h * (u[0] + coreV[(size_t) cores]), d.p0, d.p1, q); g[0] = q * h; }
                ++cores; break; }
            case Netlist::Dev::Vcr: c[0] = d.p0 * u[0] * std::abs(u[0]); g[0] = 2 * d.p0 * std::abs(u[0]); break;
        }
    }
}

// Newton's method on f(v) = p + K i(v) - v, with junction limiting and a residual line search.
int Engine::newton(const double* p, double* vv, double* i, const double* k, bool dc, int maxIt, double tolA, double tolR) const {
    double G[kMaxPorts * 3], J[kMaxPorts * kMaxPorts], f[kMaxPorts], old[kMaxPorts], step[kMaxPorts]; int piv[kMaxPorts];
    std::fill(G, G + np * 3, 0.0);
    auto residual = [&] { double t = 0; for (int r = 0; r < np; ++r) { double q = p[r] - vv[r]; const double* kr = k + r * np; for (int c = 0; c < np; ++c) q += kr[c] * i[c]; f[r] = q; t = std::max(t, std::abs(q)); } return t; };
    evalDevices(vv, i, G, dc); double err = residual();
    for (int it = 1; it <= maxIt; ++it) {
        for (int r = 0; r < np; ++r) {
            const double* kr = k + r * np; double* jr = J + r * np;
            for (size_t q = 0; q < net.dev.size(); ++q) {
                const int a = devAt[q], m = (int) net.dev[q].ports.size(); const double* g = G + a * 3;
                if (m == 1) jr[a] = -kr[a] * g[0];
                else if (m == 2) { jr[a] = -(kr[a] * g[0] + kr[a + 1] * g[3]); jr[a + 1] = -(kr[a] * g[1] + kr[a + 1] * g[4]); }
                else for (int c = 0; c < 3; ++c) jr[a + c] = -(kr[a] * g[c] + kr[a + 1] * g[3 + c] + kr[a + 2] * g[6 + c]);
            }
            jr[r] += 1;
        }
        if (! luFactor(J, np, piv)) return -1;
        std::copy(f, f + np, step); luSolve(J, np, piv, step);
        // Limit moves up the steep part of exponential junctions.
        bool limited = false;
        for (size_t q = 0; q < net.dev.size(); ++q) {
            const auto t = net.dev[q].type; const int a = devAt[q], m = (int) net.dev[q].ports.size();
            for (int c = 0; c < m; ++c) {
                double lim = 1e9, sgn = 1, vt = kVt, crit = 0.5;
                if (t == Netlist::Dev::Bjt) { auto& b = *(const BjtModel*) net.dev[q].model; sgn = b.pnp ? -1 : 1; vt = b.nf * kVt; crit = vt * std::log(vt / (1.4 * b.is)); }
                else if (t == Netlist::Dev::Diode) { auto& b = *(const DiodeModel*) net.dev[q].model; if (b.perv > 0) { if (std::abs(step[a]) > 100) { step[a] = std::copysign(100.0, step[a]); limited = true; } continue; }
                    vt = b.n * kVt; crit = vt * std::log(vt / (1.4 * b.is)); if (b.bv > 0 && vv[a] < -0.8 * b.bv) { sgn = -1; vt = 0.05; crit = b.bv; } }
                else if (t == Netlist::Dev::Jfet && c == 0) crit = 0.6;
                else if (t == Netlist::Dev::OpAmp) {
                    if (c > 0) continue;     // tanh stage: never jump across its inflection point
                    const double w = net.dev[q].p1 / net.dev[q].p0, a0 = vv[a], a1 = a0 + step[a];
                    if (a0 * a1 < 0 && std::max(std::abs(a0), std::abs(a1)) > w) { step[a] = -a0; limited = true; }
                    continue; }
                else if (t == Netlist::Dev::Triode || t == Netlist::Dev::Pentode) { lim = c == 0 ? 10 : 200; if (std::abs(step[a + c]) > lim) { step[a + c] = std::copysign(lim, step[a + c]); limited = true; } continue; }
                else if (t == Netlist::Dev::Core && ! dc) {   // steep saturation: approach it gradually
                    size_t ci = 0; for (size_t z2 = 0; z2 < q; ++z2) ci += net.dev[z2].type == Netlist::Dev::Core;
                    const double h = 0.5 / fs / net.dev[q].p1, x0 = coreFlux[ci] / net.dev[q].p1 + h * (vv[a] + coreV[ci]), x1 = x0 + h * step[a], cap = std::max(1.0, 1.2 * std::abs(x0));
                    if (std::abs(x1) > cap) { step[a] = (std::copysign(cap, x1) - x0) / h; limited = true; } continue; }
                else continue;
                const double now = sgn * vv[a + c], next = now + sgn * step[a + c];
                if (next > crit && next - now > 2 * vt) { const double to = now > crit ? now + vt * std::log1p((next - now) / vt) : crit; step[a + c] = sgn * (std::max(to, now) - now); limited = true; }
            }
        }
        std::copy(vv, vv + np, old);
        double big = 0; for (int r = 0; r < np; ++r) big = std::max(big, std::abs(step[r]) / (tolA + tolR * std::abs(vv[r])));
        if (! limited && big < 1) {
            for (int r = 0; r < np; ++r) vv[r] += step[r];
            for (size_t q = 0; q < net.dev.size(); ++q) { const int a = devAt[q], m = (int) net.dev[q].ports.size(); for (int r = 0; r < m; ++r) for (int c = 0; c < m; ++c) i[a + r] += G[(a + r) * 3 + c] * step[a + c]; }
            return it;
        }
        double a = 1; const double before = err;
        for (int tries = 0;; ++tries) {
            for (int r = 0; r < np; ++r) vv[r] = old[r] + a * step[r];
            evalDevices(vv, i, G, dc); err = residual();
            if (std::isfinite(err) && (err <= before * 1.5 || tries >= (dc ? 8 : 3) || limited)) break;
            a *= 0.4;
        }
        if (! std::isfinite(err)) return -1;
    }
    return -1;
}

// ---------------------------------------------------------------- operating point
bool Engine::solveDc(std::string& error) {
    if (! reduce(1, true)) { error = "The circuit has no unique DC solution. Check for a missing ground."; return false; }
    Vec p((size_t) np), u((size_t) np, 0.0), i((size_t) np, 0.0), best = u;
    double a = 0, da = 0.25; int tries = 0;             // raise every supply together from zero
    if (np > 0) while (a < 1) {
        const double t = std::min(1.0, a + da); u = best;
        for (int r = 0; r < np; ++r) p[(size_t) r] = P[(size_t) (r * nz + constIdx)] * t;
        if (newton(p.data(), u.data(), i.data(), K.data(), true, 150, 1e-9, 1e-9) > 0) { best = u; a = t; da = std::min(0.5, da * 2); }
        else if ((da *= 0.3) < 1e-6 || ++tries > 200) { error = "No stable operating point was found. Check bias, supply polarity and wiring."; return false; }
    }
    v = u; cur = i; dcX.assign((size_t) nn + 1, 0.0); std::vector<double> x((size_t) n);
    for (int r = 0; r < n; ++r) { double t = Xz[(size_t) (r * nz + constIdx)]; for (int c = 0; c < np; ++c) t += Xk[(size_t) (r * np + c)] * i[(size_t) c]; x[(size_t) r] = t; if (r < nn) dcX[(size_t) r + 1] = t; if (! std::isfinite(t)) { error = "The operating point is not finite."; return false; } }
    // Reactive states from the DC solution.
    s.assign((size_t) ns, 0.0);
    for (int k = 0; k < ns; ++k) { auto& e = net.react[(size_t) k]; const double d = dcX[(size_t) e.a] - dcX[(size_t) e.b]; s[(size_t) k] = e.cap ? 2 * e.val * fs * d : d * 1e6 / (1 + 1e6 * e.r); }
    coreFlux.clear(); coreV.clear();
    for (size_t k = 0; k < net.dev.size(); ++k) if (net.dev[k].type == Netlist::Dev::Core) {
        const double want = i[(size_t) devAt[k]]; double fl = 0, q;      // standing flux from unbalanced plate current
        for (int it = 0; it < 100; ++it) { double e = coreCurrent(fl, net.dev[k].p0, net.dev[k].p1, q) - want; double st = e / q; fl -= st; if (std::abs(st) < 1e-14) break; }
        coreFlux.push_back(fl); coreV.push_back(0);
    }
    coreFluxDc = coreFlux;
    dcG.assign((size_t) (np * 3), 0.0); Vec tmp((size_t) np); evalDevices(v.data(), tmp.data(), dcG.data(), false);
    return true;
}
std::unique_ptr<Engine> Engine::build(const Circuit& c, double rate, std::string& error, const Engine* carry) {
    auto e = std::unique_ptr<Engine>(new Engine); auto& q = *e; q.net = flatten(c); q.fs = rate;
    for (auto& p : c.parts) if (p.kind == Kind::Output) q.ref = std::max(1e-3, p.get("ref"));
    for (auto& d : q.net.dev) { q.devAt.push_back(q.np); q.np += (int) d.ports.size(); }
    if (q.np > kMaxPorts) { error = "This circuit has too many tubes and semiconductors for one block (" + std::to_string(q.np) + " nonlinear ports, limit " + std::to_string(kMaxPorts) + "). Split it into two blocks."; return nullptr; }
    q.nn = q.net.nodes - 1; q.n = q.nn + (int) q.net.wind.size(); q.ns = (int) q.net.react.size();
    if (q.n < 1) { error = "The circuit is empty."; return nullptr; }
    if (q.n > 400) { error = "This circuit is too large for one block. Split it into two blocks."; return nullptr; }
    q.inIdx = q.ns; q.constIdx = q.ns + 1; q.nz = q.ns + 2;
    for (auto& x : q.net.src) if (x.freq > 0) { q.acIdx.push_back(q.nz++); q.phase.push_back(0); q.dphase.push_back(2 * kPi * x.freq / rate); }
    std::ostringstream sig; for (auto& r : q.net.react) sig << r.a << ',' << r.b << ',' << r.cap << ',' << r.val << ';'; for (auto& d : q.net.dev) { sig << (int) d.type << d.model << ',' << d.p0 << ',' << d.p1; for (auto& p : d.ports) sig << ':' << p.sp << ',' << p.sn; } sig << q.net.nodes << ' ' << rate;
    q.signature = sig.str();
    if (! q.solveDc(error)) return nullptr;
    if (! q.reduce(1 / rate, false)) { error = "The circuit equations are singular."; return nullptr; }
    q.z.assign((size_t) q.nz, 0.0); q.vPrev = q.v;
    if (carry) q.carryState(*carry);
    else {
        // Mains-powered supplies start cold: run them up here, never on the audio thread.
        const int pre = q.acIdx.empty() ? 64 : (int) (rate * 1.5); for (int k = 0; k < pre; ++k) q.tick(0);
        if (! q.acIdx.empty()) {       // bias and small-signal figures are averages over a tenth of a second once warm
            const int m = (int) (rate * 0.1); Vec x((size_t) q.nn + 1), y((size_t) q.np), t((size_t) q.nn + 1); std::vector<double> fl(q.coreFlux.size());
            for (int k = 0; k < m; ++k) { q.tick(0); q.probeAll(t.data(), q.nn); for (size_t j = 0; j < x.size(); ++j) x[j] += t[j] / m; for (size_t j = 0; j < y.size(); ++j) y[j] += q.v[j] / m; for (size_t j = 0; j < fl.size(); ++j) fl[j] += q.coreFlux[j] / m; }
            q.dcX = x; q.coreFluxDc = fl; Vec tmp((size_t) q.np); q.evalDevices(y.data(), tmp.data(), q.dcG.data(), true);
        }
        q.fails = q.iters = q.ticks = 0;
    }
    return e;
}
bool Engine::carryState(const Engine& o) {
    if (o.signature.size() != signature.size() || o.signature != signature) return false;
    std::copy(o.s.begin(), o.s.end(), s.begin()); std::copy(o.v.begin(), o.v.end(), v.begin()); std::copy(o.vPrev.begin(), o.vPrev.end(), vPrev.begin());
    std::copy(o.coreFlux.begin(), o.coreFlux.end(), coreFlux.begin()); std::copy(o.coreV.begin(), o.coreV.end(), coreV.begin()); std::copy(o.phase.begin(), o.phase.end(), phase.begin());
    lastOut = o.lastOut; return true;
}

// ---------------------------------------------------------------- one sample
double Engine::tick(double in) {
    ++ticks;
    double p[kMaxPorts], guess[kMaxPorts];
    std::copy(s.begin(), s.end(), z.begin()); z[(size_t) inIdx] = in; z[(size_t) constIdx] = 1;
    for (size_t k = 0; k < acIdx.size(); ++k) { z[(size_t) acIdx[k]] = std::sin(phase[k]); if ((phase[k] += dphase[k]) > 2 * kPi) phase[k] -= 2 * kPi; }
    const double* zz = z.data();
    auto dot = [](const double* a, const double* b, int m) { double t0 = 0, t1 = 0, t2 = 0, t3 = 0; int j = 0; for (; j + 3 < m; j += 4) { t0 += a[j] * b[j]; t1 += a[j + 1] * b[j + 1]; t2 += a[j + 2] * b[j + 2]; t3 += a[j + 3] * b[j + 3]; } for (; j < m; ++j) t0 += a[j] * b[j]; return t0 + t1 + t2 + t3; };
    for (int r = 0; r < np; ++r) { p[r] = dot(P.data() + r * nz, zz, nz); guess[r] = 2 * v[(size_t) r] - vPrev[(size_t) r]; }   // start from a straight-line prediction
    if (np > 0) {
        int it = newton(p, guess, cur.data(), K.data(), false, 24, tolAbs, tolRel);
        if (it < 0) {
            // Hard sample: walk there from the last solution. p0 is the drive for which v is exact.
            it = 24; double p0[kMaxPorts], pt[kMaxPorts], G[kMaxPorts * 3] {}, good[kMaxPorts]; std::copy(v.begin(), v.end(), good); evalDevices(good, cur.data(), G, false);
            for (int r = 0; r < np; ++r) { double t = good[r]; for (int c = 0; c < np; ++c) t -= K[(size_t) (r * np + c)] * cur[(size_t) c]; p0[r] = t; }
            double t = 0, dt = 0.25; int budget = 60; bool solved = false;
            while (budget-- > 0) {
                const double to = std::min(1.0, t + dt); for (int r = 0; r < np; ++r) { pt[r] = p0[r] + to * (p[r] - p0[r]); guess[r] = good[r]; }
                const int k = newton(pt, guess, cur.data(), K.data(), false, 20, 1e-6, 1e-6); it += k < 0 ? 20 : k;
                if (k > 0) { std::copy(guess, guess + np, good); t = to; if (t >= 1) { solved = true; break; } dt *= 2; } else dt *= 0.25;
            }
            if (! solved) { ++fails; return lastOut; }
        }
        iters += it;
    }
    int cores = 0;
    for (size_t k = 0; k < net.dev.size(); ++k) if (net.dev[k].type == Netlist::Dev::Core) { const double u = guess[devAt[k]]; coreFlux[(size_t) cores] += 0.5 / fs * (u + coreV[(size_t) cores]); coreV[(size_t) cores++] = u; }
    for (int r = 0; r < np; ++r) { vPrev[(size_t) r] = v[(size_t) r]; v[(size_t) r] = guess[r]; }
    for (int r = 0; r < ns; ++r) s[(size_t) r] = dot(S.data() + r * nz, zz, nz) + dot(Sk.data() + r * np, cur.data(), np);
    return lastOut = dot(Y.data(), zz, nz) + dot(Yk.data(), cur.data(), np);
}
void Engine::probe(double* out) const { probeAll(out, net.nets.count - 1); }
void Engine::probeAll(double* out, int m) const {
    out[0] = 0;
    for (int r = 0; r < m; ++r) { double t = 0; for (int c = 0; c < nz; ++c) t += Xz[(size_t) (r * nz + c)] * z[(size_t) c]; for (int c = 0; c < np; ++c) t += Xk[(size_t) (r * np + c)] * cur[(size_t) c]; out[r + 1] = t; }
}

// ---------------------------------------------------------------- small signal
using Cx = std::complex<double>;
std::vector<Cx> Engine::acSolve(double hz, const std::vector<Cx>& rhs) const {
    const Cx jw(0, 2 * kPi * hz); std::vector<Cx> A((size_t) (n * n));
    auto add = [&](int r, int c, Cx x) { if (r > 0 && c > 0) A[(size_t) ((r - 1) * n + c - 1)] += x; };
    auto G = [&](int a, int b, Cx g) { add(a, a, g); add(b, b, g); add(a, b, -g); add(b, a, -g); };
    for (int i = 1; i <= nn; ++i) add(i, i, kGmin);
    for (auto& r : net.res) G(r.a, r.b, r.g);
    for (auto& e : net.react) G(e.a, e.b, e.cap ? jw * e.val / (1.0 + jw * e.val * e.r) : 1.0 / (e.r + jw * e.val));
    for (auto& e : net.vccs) { add(e.p, e.sp, e.gm); add(e.p, e.sn, -e.gm); add(e.n, e.sp, -e.gm); add(e.n, e.sn, e.gm); }
    for (size_t k = 0; k < net.wind.size(); ++k) { auto& w = net.wind[k]; const int b = nn + 1 + (int) k; add(w.a, b, 1); add(w.b, b, -1); add(w.core, b, -w.turns); add(b, w.a, 1); add(b, w.b, -1); add(b, w.core, -w.turns); }
    size_t cores = 0;
    for (size_t k = 0; k < net.dev.size(); ++k) { auto& d = net.dev[k]; const int a = devAt[k];
        if (d.type == Netlist::Dev::Core) { double q; coreCurrent(coreFluxDc[cores++], d.p0, d.p1, q); G(d.ports[0].sp, 0, q / jw); continue; }
        for (size_t r = 0; r < d.ports.size(); ++r) for (size_t c = 0; c < d.ports.size(); ++c) { const double g = dcG[((size_t) a + r) * 3 + c]; if (g == 0) continue; auto& o = d.ports[r]; auto& q = d.ports[c]; add(o.ip, q.sp, g); add(o.ip, q.sn, -g); add(o.in, q.sp, -g); add(o.in, q.sn, g); } }
    std::vector<int> piv((size_t) n); auto x = rhs; if (luFactor(A.data(), n, piv.data())) luSolve(A.data(), n, piv.data(), x.data()); else std::fill(x.begin(), x.end(), Cx(0));
    return x;
}
Cx Engine::transfer(double hz) const {
    std::vector<Cx> b((size_t) n); for (auto& q : net.src) if (q.input && q.a > 0) b[(size_t) q.a - 1] += q.amps;
    auto x = acSolve(hz, b); Cx y = 0; for (auto& o : net.outs) if (o.first > 0) y += o.second * x[(size_t) o.first - 1]; return y;
}
Cx Engine::inputImpedance(double hz) const {
    for (auto& q : net.src) if (q.input && q.a > 0) { std::vector<Cx> b((size_t) n); b[(size_t) q.a - 1] = 1; Cx zt = acSolve(hz, b)[(size_t) q.a - 1]; return 1.0 / (1.0 / zt - q.amps); }   // remove the guitar's own resistance
    return 0;
}
Cx Engine::outputImpedance(double hz) const {
    for (auto& o : net.outs) if (o.first > 0) { std::vector<Cx> b((size_t) n); b[(size_t) o.first - 1] = 1; return acSolve(hz, b)[(size_t) o.first - 1]; }
    return 0;
}
std::vector<DeviceReading> Engine::readings(const Circuit& c) const {
    std::vector<DeviceReading> out; Vec i((size_t) np), G((size_t) np * 3);
    Vec u((size_t) np); { int k = 0; for (auto& d : net.dev) for (auto& p : d.ports) u[(size_t) k++] = dcX[(size_t) p.sp] - dcX[(size_t) p.sn]; } evalDevices(u.data(), i.data(), G.data(), true);
    for (size_t k = 0; k < net.dev.size(); ++k) { auto& d = net.dev[k]; auto* p = c.find(d.uid); if (! p || d.type == Netlist::Dev::Vcr || d.type == Netlist::Dev::Core) continue;
        const double* a = &u[(size_t) devAt[k]]; const double* b = &i[(size_t) devAt[k]]; DeviceReading r { d.uid, p->name, p->model, {}, false };
        switch (d.type) {
            case Netlist::Dev::Triode: { auto& m = *(const TriodeModel*) d.model; double w = a[1] * b[1]; r.values = { { "Vpk", a[1] }, { "Vgk", a[0] }, { "Ip mA", b[1] * 1e3 }, { "gm mA/V", G[(size_t) devAt[k] * 3 + 3] * 1e3 }, { "Pd W", w } }; r.over = w > m.pmax; break; }
            case Netlist::Dev::Pentode: { auto& m = *(const PentodeModel*) d.model; double w = a[2] * b[2] / d.p0; r.values = { { "Vpk", a[2] }, { "Vgk", a[0] }, { "Ip mA", b[2] * 1e3 / d.p0 }, { "Is mA", b[1] * 1e3 / d.p0 }, { "Pd W", w } }; r.over = w > m.pmax; break; }
            case Netlist::Dev::Diode: r.values = { { "Vak", a[0] }, { "I mA", b[0] * 1e3 } }; break;
            case Netlist::Dev::Bjt: r.values = { { "Vce", a[0] - a[1] }, { "Vbe", a[0] }, { "Ic mA", -b[1] * 1e3 } }; break;
            case Netlist::Dev::OpAmp: r.values = { { "Vout", dcX[(size_t) net.nets.at(d.uid, 2)] } }; break;
            default: r.values = { { "Vgs", a[0] }, { "Vds", a[1] }, { "Id mA", b[1] * 1e3 } }; break;
        }
        out.push_back(r); }
    return out;
}

// ---------------------------------------------------------------- harmonic analysis
std::vector<double> simulateSine(Engine& e, double hz, double pk, int settle, int cycles) {
    const double w = 2 * kPi * hz / e.sampleRate(); const long a = std::lround(settle * e.sampleRate() / hz), b = std::lround(cycles * e.sampleRate() / hz);
    std::vector<double> y; y.reserve((size_t) b); for (long k = 0; k < a + b; ++k) { double o = e.tick(pk * std::sin(w * (double) k)); if (k >= a) y.push_back(o); } return y;
}
Harmonics analyseHarmonics(Engine& e, double hz, double pk, int count) {
    hz = e.sampleRate() / std::round(e.sampleRate() / hz);        // whole samples per cycle: no leakage
    auto y = simulateSine(e, hz, pk, std::max(20, (int) (hz * 0.25)), 16); Harmonics h; const double m = (double) y.size(); for (double x : y) h.dc += x / m;
    double sum = 0; std::vector<double> mag;
    for (int k = 1; k <= count && k * hz < e.sampleRate() / 2; ++k) { double re = 0, im = 0; for (size_t t = 0; t < y.size(); ++t) { double ph = 2 * kPi * hz * k * (double) t / e.sampleRate(); re += y[t] * std::cos(ph); im += y[t] * std::sin(ph); } mag.push_back(2 * std::hypot(re, im) / m); if (k > 1) sum += mag.back() * mag.back(); }
    h.fundamental = mag.empty() ? 0 : mag[0]; h.thd = h.fundamental > 1e-12 ? std::sqrt(sum) / h.fundamental : 0; for (double x : mag) h.db.push_back(20 * std::log10(std::max(1e-12, x / std::max(1e-15, h.fundamental)))); return h;
}

// ---------------------------------------------------------------- SPICE export
std::string toSpice(const Netlist& n, const std::string& title) {
    std::ostringstream o; o.precision(12); int k = 0; auto N = [](int a) { return a == 0 ? std::string("0") : "n" + std::to_string(a); };
    auto V = [&](int a, int b) { return a == 0 ? "(-V(" + N(b) + "))" : b == 0 ? "V(" + N(a) + ")" : "V(" + N(a) + "," + N(b) + ")"; };
    o << "* " << title << "\n.func sp(x) {ln(1+exp(min(max(x,-80),80)))+max(x-80,0)}\n.func ex(x) {exp(min(x,60))}\nVin in 0 DC 0 AC 1 SIN(0 {vpk} {freq})\n";
    for (auto& r : n.res) o << "R" << ++k << ' ' << N(r.a) << ' ' << N(r.b) << ' ' << 1 / r.g << "\n";
    for (int i = 1; i < n.nodes; ++i) o << "Rg" << i << " n" << i << " 0 1e12\n";
    for (auto& e : n.vccs) o << "G" << ++k << ' ' << N(e.p) << ' ' << N(e.n) << ' ' << N(e.sp) << ' ' << N(e.sn) << ' ' << e.gm << "\n";
    for (auto& e : n.react) { ++k; if (e.r > 0) { o << "Rs" << k << ' ' << N(e.a) << " x" << k << ' ' << e.r << "\n" << (e.cap ? "C" : "L") << k << " x" << k << ' ' << N(e.b) << ' ' << e.val << "\n"; } else o << (e.cap ? "C" : "L") << k << ' ' << N(e.a) << ' ' << N(e.b) << ' ' << e.val << "\n"; }
    for (auto& w : n.wind) { ++k; o << "Ew" << k << ' ' << N(w.a) << " w" << k << ' ' << N(w.core) << " 0 " << w.turns << "\nVw" << k << " w" << k << ' ' << N(w.b) << " 0\nFw" << k << " 0 " << N(w.core) << " Vw" << k << ' ' << w.turns << "\n"; }
    for (auto& s : n.src) { ++k; if (s.input) o << "Gin" << k << ' ' << N(s.b) << ' ' << N(s.a) << " in 0 " << s.amps << "\n"; else if (s.freq > 0) o << "I" << k << ' ' << N(s.b) << ' ' << N(s.a) << " SIN(0 " << s.amps << ' ' << s.freq << ")\n"; else o << "I" << k << ' ' << N(s.b) << ' ' << N(s.a) << " DC " << s.amps << "\n"; }
    auto B = [&](int a, int b, const std::string& f) { o << "B" << ++k << ' ' << N(a) << ' ' << N(b) << " I=" << f << "\n"; }; auto S = [](double x) { std::ostringstream t; t.precision(12); t << x; return t.str(); };
    for (auto& d : n.dev) { auto& p = d.ports; auto v0 = V(p[0].sp, p[0].sn);
        switch (d.type) {
            case Netlist::Dev::Triode: { auto& m = *(const TriodeModel*) d.model; auto vp = "max(" + V(p[1].sp, p[1].sn) + ",1e-9)"; B(p[0].ip, p[0].in, S(m.gg) + "*(sp(" + S(m.gc) + "*" + v0 + ")/" + S(m.gc) + "+1e-30)**" + S(m.gx));
                B(p[1].ip, p[1].in, S(2 / m.kg) + "*(" + vp + "/" + S(m.kp) + "*sp(" + S(m.kp) + "*(" + S(1 / m.mu) + "+" + v0 + "/sqrt(" + S(m.kvb) + "+" + vp + "*" + vp + ")))+1e-30)**" + S(m.ex)); break; }
            case Netlist::Dev::Pentode: { auto& m = *(const PentodeModel*) d.model; auto vs = "max(" + V(p[1].sp, p[1].sn) + ",0.01)", vp = "max(" + V(p[2].sp, p[2].sn) + ",0)"; auto e = S(2 * d.p0) + "*(" + vs + "/" + S(m.kp) + "*sp(" + S(m.kp) + "*(" + S(1 / m.mu) + "+" + v0 + "/" + vs + "))+1e-30)**" + S(m.ex);
                B(p[0].ip, p[0].in, S(m.gg * d.p0) + "*(sp(" + S(m.gc) + "*" + v0 + ")/" + S(m.gc) + "+1e-30)**" + S(m.gx)); B(p[1].ip, p[1].in, e + "/" + S(m.kg2) + "*(1+3*exp(-" + vp + "/(0.12*" + vs + ")))"); B(p[2].ip, p[2].in, e + "/" + S(m.kg) + "*atan(" + vp + "/" + S(m.kvb) + ")*(1+" + S(m.lam) + "*" + vp + ")"); break; }
            case Netlist::Dev::Diode: { auto& m = *(const DiodeModel*) d.model; if (m.perv > 0) B(p[0].ip, p[0].in, S(m.perv) + "*max(" + v0 + ",0)**1.5"); else { auto f = S(m.is) + "*(ex(" + v0 + "/" + S(m.n * kVt) + ")-1)"; if (m.bv > 0) f += "-0.005*ex((-(" + v0 + ")-" + S(m.bv) + ")/0.05)"; B(p[0].ip, p[0].in, f); } break; }
            case Netlist::Dev::Bjt: { auto& m = *(const BjtModel*) d.model; std::string sg = m.pnp ? "-1*" : "1*"; auto be = "(" + sg + v0 + ")", bc = "(" + sg + V(p[1].sp, p[1].sn) + ")"; auto f = "(" + S(m.is) + "*(ex(" + be + "/" + S(m.nf * kVt) + ")-1))", r = "(" + S(m.is) + "*(ex(" + bc + "/" + S(m.nf * kVt) + ")-1))"; auto ct = "((" + f + "-" + r + ")*max(0.1,1-" + bc + "/" + S(m.vaf) + "))";
                B(p[0].ip, p[0].in, sg + "(" + f + "/" + S(m.bf) + "+" + ct + ")"); B(p[1].ip, p[1].in, sg + "(" + r + "/" + S(m.br) + "-" + ct + ")"); break; }
            case Netlist::Dev::OpAmp: { auto& m = *(const OpAmpModel*) d.model; B(p[0].ip, p[0].in, S(d.p1) + "*tanh(" + S(d.p0 / d.p1) + "*" + v0 + ")"); B(p[1].ip, p[1].in, S(0.05 * kVt) + "*sp((" + V(p[1].sp, p[1].sn) + "+" + S(m.headHi) + ")/" + S(kVt) + ")"); B(p[2].ip, p[2].in, S(0.05 * kVt) + "*sp((" + V(p[2].sp, p[2].sn) + "+" + S(m.headLo) + ")/" + S(kVt) + ")"); break; }
            case Netlist::Dev::Core: { ++k; o << "Gf" << k << " 0 fl" << k << ' ' << N(p[0].sp) << " 0 1\nCf" << k << " fl" << k << " 0 1\nRf" << k << " fl" << k << " 0 1e9\n"; B(p[0].ip, p[0].in, "V(fl" + std::to_string(k - 0) + ")/" + S(d.p0) + "*(1+(V(fl" + std::to_string(k) + ")/" + S(d.p1) + ")**8)"); break; }
            case Netlist::Dev::Vcr: B(p[0].ip, p[0].in, S(d.p0) + "*" + v0 + "*abs(" + v0 + ")"); break;
            case Netlist::Dev::Jfet: case Netlist::Dev::Mosfet: { bool mos = d.type == Netlist::Dev::Mosfet; double beta, vt, lam; if (mos) { auto& m = *(const MosfetModel*) d.model; beta = m.k; vt = m.vth; lam = m.lam; } else { auto& m = *(const JfetModel*) d.model; beta = m.idss / (m.vp * m.vp); vt = m.vp; lam = m.lam; B(p[0].ip, p[0].in, "1e-14*(ex(" + v0 + "/" + S(kVt) + ")-1)"); }
                auto ds = V(p[1].sp, p[1].sn), a = "abs(" + ds + ")", ov = "max(" + v0 + "-min(" + ds + ",0)-(" + S(vt) + "),0)", m = "min(" + a + "," + ov + ")"; B(p[1].ip, p[1].in, "sgn(" + ds + ")*" + S(beta) + "*(2*" + ov + "*" + m + "-" + m + "*" + m + ")*(1+" + S(lam) + "*" + a + ")" + (mos ? "-1e-13*(ex(max(-(" + ds + "),0)/" + S(kVt) + ")-1)" : "")); break; }
        } }
    for (size_t i = 0; i < n.outs.size(); ++i) o << "* output: " << N(n.outs[i].first) << "\n";
    return o.str();
}
} // namespace gcl

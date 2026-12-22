#include "Kernel.h"
#include <math.h>
#include <string.h>
#include "Devices.inl"
#include "Vec4.inl"
#if defined(_MSC_VER)
#define GCL_R __restrict
#else
#define GCL_R __restrict__
#endif
namespace {
void kEval(const KernelView& k, const double* vv, double* cur, double* G) {
    // Tubes come first in the device list and are evaluated in batches.
    const auto* tb = (const TubeBatch*) k.batches; for (int q = 0; q < k.tubes; q += 4) evalBatch(*(const TubeBatch*) ((const char*) tb + q / 4 * kBatchBytes), vv, cur, G);
    for (int q = k.tubes; q < k.devs; ++q) {
        const auto& d = k.dev[q]; const double* u = vv + d.at; double* c = cur + d.at; double* g = G + d.at * 3; double t[4];
        switch (d.type) {
            case Dev::Triode: dTriode(*(const TriodeModel*) d.model, u, c, t); g[0] = t[0]; g[1] = t[1]; g[3] = t[2]; g[4] = t[3]; break;
            case Dev::Pentode: dPentode(*(const PentodeModel*) d.model, d.p0, u, c, g); break;
            case Dev::Diode: dDiode(*(const DiodeModel*) d.model, u[0], c[0], g[0]); break;
            case Dev::Bjt: dBjt(*(const BjtModel*) d.model, u, c, t); g[0] = t[0]; g[1] = t[1]; g[3] = t[2]; g[4] = t[3]; break;
            case Dev::Jfet: dJfet(*(const JfetModel*) d.model, u, c, t); g[0] = t[0]; g[1] = t[1]; g[3] = t[2]; g[4] = t[3]; break;
            case Dev::Mosfet: dMosfet(*(const MosfetModel*) d.model, u, c, t); g[0] = t[0]; g[1] = t[1]; g[3] = t[2]; g[4] = t[3]; break;
            case Dev::OpAmp: {
                const auto& m = *(const OpAmpModel*) d.model; const double th = ftanh(d.p0 * u[0] / d.p1); c[0] = d.p1 * th; g[0] = d.p0 * (1 - th * th); g[1] = g[2] = g[3] = g[5] = g[6] = g[7] = 0;
                // Output swing limits: soft-knee conductances to the actual supply pins.
                for (int j = 1; j < 3; ++j) { const double x = (u[j] + (j == 1 ? m.headHi : m.headLo)) / kVt; if (x < -40) { c[j] = 0; g[4 * j] = 0; } else { double sg; c[j] = 0.05 * kVt * softplus(x, sg); g[4 * j] = 0.05 * sg; } } break; }
            case Dev::Core: if (k.dc) { g[0] = 1e6; c[0] = 1e6 * u[0]; } else { double s; c[0] = dCore(k.flux[d.core] + k.halfStep * (u[0] + k.fluxV[d.core]), d.p0, d.p1, s); g[0] = s * k.halfStep; } break;
            case Dev::Ota: dOta(*(const OtaModel*) d.model, u, c, t); g[0] = t[0]; g[1] = t[1]; g[3] = t[2]; g[4] = t[3]; break;
            case Dev::Opto: dOpto(*(const OptoModel*) d.model, k.dc, k.dc ? 0 : k.flux[d.core], u, c, t); g[0] = t[0]; g[1] = t[1]; g[3] = t[2]; g[4] = t[3]; break;
            case Dev::Vcr: c[0] = d.p0 * u[0] * dabs(u[0]); g[0] = 2 * d.p0 * dabs(u[0]); break;
        }
    }
}
void kBatches(const KernelDev* d, int tubes, void* out) { auto* b = (TubeBatch*) out; for (int q = 0; q < tubes; q += 4) makeBatch(*(TubeBatch*) ((char*) b + q / 4 * kBatchBytes), d + q, tubes - q < 4 ? tubes - q : 4); }
void kMul(const double* GCL_R a, int n, int cols, const double* GCL_R x, double* GCL_R y) {
    int c = 0;
    for (; c + 3 < cols; c += 4, a += 4 * n) { const double x0 = x[c], x1 = x[c + 1], x2 = x[c + 2], x3 = x[c + 3]; const double *GCL_R a1 = a + n, *GCL_R a2 = a1 + n, *GCL_R a3 = a2 + n; for (int r = 0; r < n; ++r) y[r] += a[r] * x0 + a1[r] * x1 + a2[r] * x2 + a3[r] * x3; }
    for (; c < cols; ++c, a += n) { const double x0 = x[c]; for (int r = 0; r < n; ++r) y[r] += a[r] * x0; }
}
double kResidual(const KernelView& k, const double* p, const double* v, const double* i, double* f) {
    for (int r = 0; r < k.stride; ++r) f[r] = 0;
    kMul(k.K, k.stride, k.np, i, f); double t = 0; for (int r = 0; r < k.np; ++r) { f[r] += p[r] - v[r]; t = dmax(t, dabs(f[r])); if (f[r] != f[r]) return NAN; } return t;
}
// Solves v = p + K i(v). Each Newton step is posed in the port currents: (I - G K) di = G f, dv = f + K di.
// Ports that do not conduct drop out of the system entirely, without any approximation.
int kNewton(const KernelView& k, const double* p, double* v, double* i, int maxIt, double tolA, double tolR) {
    const int np = k.np; alignas(32) double G[kMaxPorts * 3], J[kMaxPorts * kMaxPorts], f[kMaxPorts], step[kMaxPorts], old[kMaxPorts], rhs[kMaxPorts]; int act[kMaxPorts], own[kMaxPorts];
    for (int q = 0; q < k.devs; ++q) for (int c = 0; c < k.dev[q].ports; ++c) own[k.dev[q].at + c] = q;
    kEval(k, v, i, G); double err = kResidual(k, p, v, i, f);
    for (int it = 1; it <= maxIt; ++it) {
        int na = 0; for (int r = 0; r < np; ++r) { const double* g = G + r * 3; const int m = k.dev[own[r]].ports; double t = dabs(g[0]); if (m > 1) t += dabs(g[1]); if (m > 2) t += dabs(g[2]); if (t > 1e-15) act[na++] = r; }
        const int ld = padded(na);
        for (int a = 0; a < na; ++a) { const int r = act[a]; const auto& d = k.dev[own[r]]; const double* g = G + r * 3; double* GCL_R j = J + a * ld; const double* K0 = k.K + d.at; double b = g[0] * f[d.at];
            if (d.ports == 1) for (int c = 0; c < na; ++c) j[c] = -g[0] * K0[act[c] * k.stride];
            else if (d.ports == 2) { b += g[1] * f[d.at + 1]; for (int c = 0; c < na; ++c) { const double* q = K0 + act[c] * k.stride; j[c] = -(g[0] * q[0] + g[1] * q[1]); } }
            else { b += g[1] * f[d.at + 1] + g[2] * f[d.at + 2]; for (int c = 0; c < na; ++c) { const double* q = K0 + act[c] * k.stride; j[c] = -(g[0] * q[0] + g[1] * q[1] + g[2] * q[2]); } }
            j[a] += 1; rhs[a] = b; }
        // Gaussian elimination with partial pivoting, right-hand side carried along.
        for (int c = 0; c < na; ++c) { int m = c; double best = dabs(J[c * ld + c]); for (int r = c + 1; r < na; ++r) { const double t = dabs(J[r * ld + c]); if (t > best) { best = t; m = r; } } if (! (best > 1e-300)) return -1;
            if (m != c) { for (int j = c; j < na; ++j) { const double t = J[c * ld + j]; J[c * ld + j] = J[m * ld + j]; J[m * ld + j] = t; } const double t = rhs[c]; rhs[c] = rhs[m]; rhs[m] = t; }
            const double inv = 1 / J[c * ld + c]; const double* GCL_R rc = J + c * ld; for (int r = c + 1; r < na; ++r) { double* GCL_R rr = J + r * ld; const double w = rr[c] * inv; if (w == 0) continue; for (int j = c + 1; j < na; ++j) rr[j] -= w * rc[j]; rhs[r] -= w * rhs[c]; } }
        for (int r = na - 1; r >= 0; --r) { double t = rhs[r]; for (int j = r + 1; j < na; ++j) t -= J[r * ld + j] * rhs[j]; rhs[r] = t / J[r * ld + r]; }
        for (int r = 0; r < np; ++r) step[r] = f[r];
        for (int a = 0; a < na; ++a) { const double x = rhs[a]; const double* GCL_R q = k.K + act[a] * k.stride; for (int r = 0; r < np; ++r) step[r] += q[r] * x; }
        // Limit moves up the steep part of exponential junctions.
        bool limited = false;
        for (int q = 0; q < k.devs; ++q) { const auto& d = k.dev[q]; const int a = d.at;
            for (int c = 0; c < d.ports; ++c) { double sgn = 1, vt = kVt, crit = 0.6;
                switch (d.type) {
                    case Dev::Bjt: { const auto& b = *(const BjtModel*) d.model; sgn = b.pnp ? -1 : 1; if (dabs(step[a + c]) < 0.03) continue; vt = b.nf * kVt; crit = vt * log(vt / (1.4 * b.is)); break; }
                    case Dev::Diode: { const auto& b = *(const DiodeModel*) d.model; if (b.perv > 0) { if (dabs(step[a]) > 100) { step[a] = dsign(100.0, step[a]); limited = true; } continue; } if (dabs(step[a]) < 0.03) continue; vt = b.n * kVt; crit = vt * log(vt / (1.4 * b.is)); if (b.bv > 0 && v[a] < -0.8 * b.bv) { sgn = -1; vt = 0.05; crit = b.bv; } break; }
                    case Dev::Jfet: if (c) continue; break;
                    case Dev::Mosfet: if (! c) continue; sgn = -1; break;
                    case Dev::OpAmp: { if (c) { if (dabs(step[a + c]) > 20) { step[a + c] = dsign(20, step[a + c]); limited = true; } continue; }      // tanh stage: never jump across its inflection point
                        const double w = d.p1 / d.p0, a0 = v[a], a1 = a0 + step[a]; if (a0 * a1 < 0 && dmax(dabs(a0), dabs(a1)) > w) { step[a] = -a0; limited = true; } else if (dabs(a0) <= w && dabs(a1) > 4 * w) { step[a] = dsign(4 * w, a1) - a0; limited = true; } continue; }
                    case Dev::Ota: if (c) { const auto& b = *(const OtaModel*) d.model; crit = vt * log(vt / (1.4 * b.is)); break; }
                        { const double a0 = v[a], a1 = a0 + step[a]; if (a0 * a1 < 0 && dmax(dabs(a0), dabs(a1)) > 2 * kVt) { step[a] = -a0; limited = true; } } continue;
                    case Dev::Opto: { if (c) continue; const auto& b = *(const OptoModel*) d.model; vt = b.n * kVt; crit = vt * log(vt / (1.4 * b.is)); break; }
                    case Dev::Triode: case Dev::Pentode: { const double lim = c == 0 ? 10 : 200; if (dabs(step[a + c]) > lim) { step[a + c] = dsign(lim, step[a + c]); limited = true; } continue; }
                    case Dev::Core: { if (k.dc) continue;    // steep saturation: approach it gradually
                        const double h = k.halfStep / d.p1, x0 = k.flux[d.core] / d.p1 + h * (v[a] + k.fluxV[d.core]), x1 = x0 + h * step[a], cap = dmax(1.0, 1.2 * dabs(x0)); if (dabs(x1) > cap) { step[a] = (dsign(cap, x1) - x0) / h; limited = true; } continue; }
                    default: continue; }
                const double now = sgn * v[a + c], next = now + sgn * step[a + c]; if (next > crit && next - now > 2 * vt) { const double to = now > crit ? now + vt * log1p((next - now) / vt) : crit; step[a + c] = sgn * (dmax(to, now) - now); limited = true; } } }
        double big = 0; for (int r = 0; r < np; ++r) { old[r] = v[r]; const Dev t = k.dev[own[r]].type; const double soft = t == Dev::Triode || t == Dev::Pentode || t == Dev::Core ? 30 : 1;   // smooth devices: the squared remainder is far smaller
            big = dmax(big, dabs(step[r]) / (soft * tolA + tolR * dmin(dabs(v[r]), 1000))); if (step[r] != step[r]) return -1; }
        if (! limited && big < 1 && err < 1e3) {      // a large residual means rounding has swamped the step: keep iterating
            for (int a = 0; a < na; ++a) i[act[a]] += rhs[a];      // i + G dv: the last step is second order
            for (int r = 0; r < np; ++r) { v[r] += step[r]; if (! (dabs(v[r]) < 1e5)) return -1; }      // no real circuit here reaches 100 kV: a false root
            return it; }
        double a = 1; const double before = err;
        for (int tries = 0;; ++tries) {
            for (int r = 0; r < np; ++r) v[r] = old[r] + a * step[r];
            kEval(k, v, i, G); err = kResidual(k, p, v, i, f); const bool ok = err == err && err < 1e300; if (ok && (k.bold || err <= before * 1.5 || tries >= (k.dc ? 8 : 3) || limited)) break; if (tries > 12) return -1;
            a *= 0.4; }
    }
    return -1;
}
}

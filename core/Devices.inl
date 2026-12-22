// Device equations, included by Models.cpp and by each build of the kernel. Everything has internal
// linkage: code compiled for AVX2 must never be shared with the baseline build by the linker.
namespace {
using namespace gcl;
#if defined(_MSC_VER)
#define GCL_IN __forceinline
#else
#define GCL_IN inline __attribute__((always_inline))
#endif
GCL_IN double dmax(double a, double b) { return a > b ? a : b; }
GCL_IN double dmin(double a, double b) { return a < b ? a : b; }
GCL_IN double dabs(double a) { return a < 0 ? -a : a; }
GCL_IN double dsign(double m, double s) { return s < 0 ? -dabs(m) : dabs(m); }
GCL_IN double fromBits(long long b) { double d; memcpy(&d, &b, 8); return d; }
GCL_IN long long toBits(double d) { long long b; memcpy(&b, &d, 8); return b; }
// Relative error below 2e-14 for |x| < 700.
GCL_IN double fexp(double x) {
    x = dmin(dmax(x, -700.0), 700.0); const double t = x * 1.4426950408889634 + 6755399441055744.0, k = t - 6755399441055744.0, r = (x - k * 0.693147180369123816490) - k * 1.90821492927058770002e-10, r2 = r * r, r4 = r2 * r2;
    const double a = 1 + r, b = 0.5 + r * (1.0 / 6), c = 1.0 / 24 + r * (1.0 / 120), d = 1.0 / 720 + r * (1.0 / 5040), e = 1.0 / 40320 + r * (1.0 / 362880), f = 1.0 / 3628800 + r * (1.0 / 39916800);
    return ((a + r2 * b) + r4 * ((c + r2 * d) + r4 * (e + r2 * f))) * fromBits((toBits(t) + 1023) << 52);
}
GCL_IN double flog(double x) {                      // positive, normal arguments
    long long b = toBits(x); const long long k = (b - 0x3fe6a09e667f3bcdLL) >> 52; const double m = fromBits(b - (k << 52)), s = (m - 1) / (m + 1), z = s * s, z2 = z * z;
    return (double) k * 0.6931471805599453 + 2 * s * (((1 + z * (1.0 / 3)) + z2 * (0.2 + z * (1.0 / 7))) + z2 * z2 * ((1.0 / 9 + z * (1.0 / 11)) + z2 * (1.0 / 13 + z * (1.0 / 15 + z * (1.0 / 17)))));
}
GCL_IN double fpow(double x, double y) { return fexp(y * flog(x)); }
GCL_IN double lexp(double x, double& d) { if (x > 60) { const double e = 1.1420073898156842e26; d = e; return e * (1 + x - 60); } return d = fexp(x); }
GCL_IN double softplus(double x, double& sig) {
    if (x > 35) { sig = 1; return x; }
    const double e = fexp(x); sig = e / (1 + e); return e < 1e-4 ? e * (1 - e * (0.5 - e * (1.0 / 3))) : flog(1 + e);
}
GCL_IN double ftanh(double x) { if (dabs(x) < 1e-3) return x * (1 - x * x * (1.0 / 3)); if (dabs(x) > 20) return x < 0 ? -1 : 1; const double e = fexp(2 * x); return (e - 1) / (e + 1); }

GCL_IN void gridI(double gg, double gx, double gc, double v, double& i, double& g) {
    if (gc * v < -20.7) { i = g = 0; return; }
    double s; const double l = softplus(gc * v, s) / gc; i = gg * fpow(l, gx); g = gx * i / l * s;
}
GCL_IN void dTriode(const TriodeModel& m, const double* v, double* i, double* g) {
    gridI(m.gg, m.gx, m.gc, v[0], i[0], g[0]); g[1] = g[2] = g[3] = 0; i[1] = 0; const double vp = v[1]; if (vp <= 0) return;
    const double s2 = m.kvb + vp * vp, s = sqrt(s2), is = 1 / s; double sg; const double l = softplus(m.kp * (1 / m.mu + v[0] * is), sg), e = vp / m.kp * l;
    if (e < 1e-12) return;
    const double ip = 2 * fpow(e, m.ex) / m.kg, d = m.ex * ip / e; i[1] = ip; g[2] = d * vp * sg * is; g[3] = d * (l / m.kp - vp * vp * sg * v[0] * is * is * is);
}
GCL_IN void dPentode(const PentodeModel& m, double n, const double* v, double* i, double* g) {
    for (int k = 0; k < 9; ++k) g[k] = 0;
    gridI(m.gg * n, m.gx, m.gc, v[0], i[0], g[0]); i[1] = i[2] = 0; const double vs = v[1], vp = dmax(v[2], 0.0); if (vs <= 0.01) return;
    double sg; const double l = softplus(m.kp * (1 / m.mu + v[0] / vs), sg), e = vs / m.kp * l; if (e < 1e-12) return;
    const double b = 2 * n * fpow(e, m.ex), db = m.ex * b / e, eg = sg, es = l / m.kp - sg * v[0] / vs, at = atan(vp / m.kvb), h = at * (1 + m.lam * vp) / m.kg;
    const double dh = v[2] > 0 ? ((1 + m.lam * vp) * m.kvb / (m.kvb * m.kvb + vp * vp) + at * m.lam) / m.kg : 0; i[2] = b * h; g[6] = db * eg * h; g[7] = db * es * h; g[8] = b * dh;
    const double x = fexp(-vp / (0.12 * vs)), q = (1 + 3 * x) / m.kg2; i[1] = b * q; g[3] = db * eg * q; g[4] = db * es * q + b * 3 * x * vp / (0.12 * vs * vs) / m.kg2; g[5] = v[2] > 0 ? -b * 3 * x / (0.12 * vs) / m.kg2 : 0;
}
GCL_IN void dDiode(const DiodeModel& m, double v, double& i, double& g) {
    if (m.perv > 0) { if (v <= 0) { i = g = 0; } else { const double r = sqrt(v); i = m.perv * v * r; g = 1.5 * m.perv * r; } return; }
    double d; const double nv = m.n * kVt, e = lexp(v / nv, d); i = m.is * (e - 1); g = m.is * d / nv;
    if (m.bv > 0) { const double w = 0.05, z = lexp((-v - m.bv) / w, d); i -= 5e-3 * z; g += 5e-3 * d / w; }
}
GCL_IN void dBjt(const BjtModel& m, const double* vin, double* i, double* g) {
    const double sgn = m.pnp ? -1 : 1, be = sgn * vin[0], bc = sgn * vin[1], nv = m.nf * kVt; double de, dc; const double f = m.is * (lexp(be / nv, de) - 1), r = m.is * (lexp(bc / nv, dc) - 1), gf = m.is * de / nv, gr = m.is * dc / nv;
    const bool act = 1 - bc / m.vaf > 0.1; const double ea = act ? 1 - bc / m.vaf : 0.1, dea = act ? -1 / m.vaf : 0, ct = (f - r) * ea;
    i[0] = sgn * (f / m.bf + ct); g[0] = gf / m.bf + gf * ea; g[1] = -gr * ea + (f - r) * dea; i[1] = sgn * (r / m.br - ct); g[2] = -gf * ea; g[3] = gr / m.br + gr * ea - (f - r) * dea;
}
GCL_IN void dFet(double beta, double vt, double lam, const double* v, double* i, double* g) {
    const bool rev = v[1] < 0; const double vds = dabs(v[1]), ov = (rev ? v[0] - v[1] : v[0]) - vt; double id = 0, gm = 0, gd = 0;
    if (ov > 0) { const double cl = 1 + lam * vds; if (vds < ov) { const double q = 2 * ov * vds - vds * vds; id = beta * q * cl; gm = beta * 2 * vds * cl; gd = beta * ((2 * ov - 2 * vds) * cl + q * lam); } else { id = beta * ov * ov * cl; gm = beta * 2 * ov * cl; gd = beta * ov * ov * lam; } }
    g[1] = 0; if (! rev) { i[1] = id; g[2] = gm; g[3] = gd; } else { i[1] = -id; g[2] = -gm; g[3] = gm + gd; }
}
GCL_IN void dJfet(const JfetModel& m, const double* v, double* i, double* g) { double d; const double e = lexp(v[0] / kVt, d); i[0] = 1e-14 * (e - 1); g[0] = 1e-14 * d / kVt; dFet(m.idss / (m.vp * m.vp), m.vp, m.lam, v, i, g); }
GCL_IN void dMosfet(const MosfetModel& m, const double* v, double* i, double* g) { i[0] = g[0] = 0; dFet(m.k, m.vth, m.lam, v, i, g); if (v[1] < 0) { double d; const double e = lexp(-v[1] / kVt, d); i[1] -= 1e-13 * (e - 1); g[3] += 1e-13 * d / kVt; } }
// Output current = bias current * tanh(vd / 2Vt); the bias pin is one junction above V-.
GCL_IN void dOta(const OtaModel& m, const double* v, double* i, double* g) { double d; const double e = lexp(v[1] / kVt, d), ib = m.is * (e - 1), gb = m.is * d / kVt, th = ftanh(v[0] / (2 * kVt)); i[1] = ib; g[2] = 0; g[3] = gb; i[0] = m.gain * ib * th; g[0] = m.gain * dmax(ib, 0) * (1 - th * th) / (2 * kVt); g[1] = m.gain * gb * th; }
// Steady-state photocell conductance for a LED current.
GCL_IN double optoG(const OptoModel& m, double led, double& d) { if (led < 1e-9) { d = 0; return m.dark; } const double p = m.g1 * fpow(led * 1e3, m.gamma); d = m.gamma * p / led; return m.dark + p; }
GCL_IN void dOpto(const OptoModel& m, bool dc, double state, const double* v, double* i, double* g) { double d; const double nv = m.n * kVt, e = lexp(v[0] / nv, d); i[0] = m.is * (e - 1); g[0] = m.is * d / nv; g[1] = g[2] = 0; if (dc) { double q; state = optoG(m, dmin(i[0], 1), q); } i[1] = state * v[1]; g[3] = state; }
GCL_IN double dCore(double flux, double lp, double sat, double& d) { const double x = flux / sat, x2 = x * x, x4 = x2 * x2, x8 = x4 * x4; d = (1 + 9 * x8) / lp; return flux / lp * (1 + x8); }
}

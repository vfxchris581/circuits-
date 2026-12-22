// Four doubles, on AVX2, SSE2, NEON or plain C++. Internal linkage for the same reason as Devices.inl.
#if defined(__AVX2__)
#include <immintrin.h>
#elif defined(__x86_64__) || defined(_M_X64)
#include <emmintrin.h>
#elif defined(__aarch64__) || defined(_M_ARM64)
#include <arm_neon.h>
#endif
namespace {
#if defined(__AVX2__)
struct V4 { __m256d v; };
GCL_IN V4 set1(double a) { return { _mm256_set1_pd(a) }; } GCL_IN V4 load(const double* p) { return { _mm256_loadu_pd(p) }; } GCL_IN void store(double* p, V4 a) { _mm256_storeu_pd(p, a.v); }
GCL_IN V4 operator+(V4 a, V4 b) { return { _mm256_add_pd(a.v, b.v) }; } GCL_IN V4 operator-(V4 a, V4 b) { return { _mm256_sub_pd(a.v, b.v) }; } GCL_IN V4 operator*(V4 a, V4 b) { return { _mm256_mul_pd(a.v, b.v) }; } GCL_IN V4 operator/(V4 a, V4 b) { return { _mm256_div_pd(a.v, b.v) }; }
GCL_IN V4 vsqrt(V4 a) { return { _mm256_sqrt_pd(a.v) }; } GCL_IN V4 vmin(V4 a, V4 b) { return { _mm256_min_pd(a.v, b.v) }; } GCL_IN V4 vmax(V4 a, V4 b) { return { _mm256_max_pd(a.v, b.v) }; }
GCL_IN V4 gt(V4 a, V4 b) { return { _mm256_cmp_pd(a.v, b.v, _CMP_GT_OQ) }; } GCL_IN V4 pick(V4 m, V4 a, V4 b) { return { _mm256_blendv_pd(b.v, a.v, m.v) }; }
GCL_IN V4 mad(V4 a, V4 b, V4 c) { return { _mm256_fmadd_pd(a.v, b.v, c.v) }; }
GCL_IN V4 pow2(V4 t) { return { _mm256_castsi256_pd(_mm256_slli_epi64(_mm256_add_epi64(_mm256_castpd_si256(t.v), _mm256_set1_epi64x(1023)), 52)) }; }
GCL_IN V4 split(V4 x, V4& m) { const __m256i b = _mm256_castpd_si256(x.v), o = _mm256_sub_epi64(b, _mm256_set1_epi64x(0x3fe6a09e667f3bcdLL)); m.v = _mm256_castsi256_pd(_mm256_sub_epi64(b, _mm256_and_si256(o, _mm256_set1_epi64x((long long) 0xFFF0000000000000ULL)))); const __m256i u = _mm256_srli_epi64(_mm256_add_epi64(o, _mm256_set1_epi64x(1024LL << 52)), 52); return { _mm256_sub_pd(_mm256_castsi256_pd(_mm256_or_si256(u, _mm256_set1_epi64x(0x4330000000000000LL))), _mm256_set1_pd(4503599627371520.0)) }; }
#elif defined(__x86_64__) || defined(_M_X64)
struct V4 { __m128d a, b; };
#define GCL_2(op) { op(x.a, y.a), op(x.b, y.b) }
GCL_IN V4 set1(double a) { return { _mm_set1_pd(a), _mm_set1_pd(a) }; } GCL_IN V4 load(const double* p) { return { _mm_loadu_pd(p), _mm_loadu_pd(p + 2) }; } GCL_IN void store(double* p, V4 x) { _mm_storeu_pd(p, x.a); _mm_storeu_pd(p + 2, x.b); }
GCL_IN V4 operator+(V4 x, V4 y) { return GCL_2(_mm_add_pd); } GCL_IN V4 operator-(V4 x, V4 y) { return GCL_2(_mm_sub_pd); } GCL_IN V4 operator*(V4 x, V4 y) { return GCL_2(_mm_mul_pd); } GCL_IN V4 operator/(V4 x, V4 y) { return GCL_2(_mm_div_pd); }
GCL_IN V4 vsqrt(V4 x) { return { _mm_sqrt_pd(x.a), _mm_sqrt_pd(x.b) }; } GCL_IN V4 vmin(V4 x, V4 y) { return GCL_2(_mm_min_pd); } GCL_IN V4 vmax(V4 x, V4 y) { return GCL_2(_mm_max_pd); } GCL_IN V4 gt(V4 x, V4 y) { return GCL_2(_mm_cmpgt_pd); }
GCL_IN __m128d sel(__m128d m, __m128d a, __m128d b) { return _mm_or_pd(_mm_and_pd(m, a), _mm_andnot_pd(m, b)); } GCL_IN V4 pick(V4 m, V4 x, V4 y) { return { sel(m.a, x.a, y.a), sel(m.b, x.b, y.b) }; } GCL_IN V4 mad(V4 a, V4 b, V4 c) { return a * b + c; }
GCL_IN __m128d pow2h(__m128d t) { return _mm_castsi128_pd(_mm_slli_epi64(_mm_add_epi64(_mm_castpd_si128(t), _mm_set1_epi64x(1023)), 52)); } GCL_IN V4 pow2(V4 t) { return { pow2h(t.a), pow2h(t.b) }; }
GCL_IN __m128d splith(__m128d x, __m128d& m) { const __m128i b = _mm_castpd_si128(x), o = _mm_sub_epi64(b, _mm_set1_epi64x(0x3fe6a09e667f3bcdLL)); m = _mm_castsi128_pd(_mm_sub_epi64(b, _mm_and_si128(o, _mm_set1_epi64x((long long) 0xFFF0000000000000ULL)))); const __m128i u = _mm_srli_epi64(_mm_add_epi64(o, _mm_set1_epi64x(1024LL << 52)), 52); return _mm_sub_pd(_mm_castsi128_pd(_mm_or_si128(u, _mm_set1_epi64x(0x4330000000000000LL))), _mm_set1_pd(4503599627371520.0)); }
GCL_IN V4 split(V4 x, V4& m) { V4 k; k.a = splith(x.a, m.a); k.b = splith(x.b, m.b); return k; }
#elif defined(__aarch64__) || defined(_M_ARM64)
struct V4 { float64x2_t a, b; };
#define GCL_2(op) { op(x.a, y.a), op(x.b, y.b) }
GCL_IN V4 set1(double a) { return { vdupq_n_f64(a), vdupq_n_f64(a) }; } GCL_IN V4 load(const double* p) { return { vld1q_f64(p), vld1q_f64(p + 2) }; } GCL_IN void store(double* p, V4 x) { vst1q_f64(p, x.a); vst1q_f64(p + 2, x.b); }
GCL_IN V4 operator+(V4 x, V4 y) { return GCL_2(vaddq_f64); } GCL_IN V4 operator-(V4 x, V4 y) { return GCL_2(vsubq_f64); } GCL_IN V4 operator*(V4 x, V4 y) { return GCL_2(vmulq_f64); } GCL_IN V4 operator/(V4 x, V4 y) { return GCL_2(vdivq_f64); }
GCL_IN V4 vsqrt(V4 x) { return { vsqrtq_f64(x.a), vsqrtq_f64(x.b) }; } GCL_IN V4 vmin(V4 x, V4 y) { return GCL_2(vminq_f64); } GCL_IN V4 vmax(V4 x, V4 y) { return GCL_2(vmaxq_f64); }
GCL_IN V4 gt(V4 x, V4 y) { return { vreinterpretq_f64_u64(vcgtq_f64(x.a, y.a)), vreinterpretq_f64_u64(vcgtq_f64(x.b, y.b)) }; } GCL_IN V4 pick(V4 m, V4 x, V4 y) { return { vbslq_f64(vreinterpretq_u64_f64(m.a), x.a, y.a), vbslq_f64(vreinterpretq_u64_f64(m.b), x.b, y.b) }; } GCL_IN V4 mad(V4 x, V4 y, V4 c) { return { vfmaq_f64(c.a, x.a, y.a), vfmaq_f64(c.b, x.b, y.b) }; }
GCL_IN float64x2_t pow2h(float64x2_t t) { return vreinterpretq_f64_s64(vshlq_n_s64(vaddq_s64(vreinterpretq_s64_f64(t), vdupq_n_s64(1023)), 52)); } GCL_IN V4 pow2(V4 t) { return { pow2h(t.a), pow2h(t.b) }; }
GCL_IN float64x2_t splith(float64x2_t x, float64x2_t& m) { const int64x2_t b = vreinterpretq_s64_f64(x), k = vshrq_n_s64(vsubq_s64(b, vdupq_n_s64(0x3fe6a09e667f3bcdLL)), 52); m = vreinterpretq_f64_s64(vsubq_s64(b, vshlq_n_s64(k, 52))); return vcvtq_f64_s64(k); }
GCL_IN V4 split(V4 x, V4& m) { V4 k; k.a = splith(x.a, m.a); k.b = splith(x.b, m.b); return k; }
#else
struct V4 { double q[4]; };
#define GCL_4(e) V4 r; for (int j = 0; j < 4; ++j) r.q[j] = e; return r
GCL_IN V4 set1(double a) { GCL_4(a); } GCL_IN V4 load(const double* p) { GCL_4(p[j]); } GCL_IN void store(double* p, V4 x) { for (int j = 0; j < 4; ++j) p[j] = x.q[j]; }
GCL_IN V4 operator+(V4 x, V4 y) { GCL_4(x.q[j] + y.q[j]); } GCL_IN V4 operator-(V4 x, V4 y) { GCL_4(x.q[j] - y.q[j]); } GCL_IN V4 operator*(V4 x, V4 y) { GCL_4(x.q[j] * y.q[j]); } GCL_IN V4 operator/(V4 x, V4 y) { GCL_4(x.q[j] / y.q[j]); }
GCL_IN V4 vsqrt(V4 x) { GCL_4(sqrt(x.q[j])); } GCL_IN V4 vmin(V4 x, V4 y) { GCL_4(dmin(x.q[j], y.q[j])); } GCL_IN V4 vmax(V4 x, V4 y) { GCL_4(dmax(x.q[j], y.q[j])); } GCL_IN V4 gt(V4 x, V4 y) { GCL_4(x.q[j] > y.q[j] ? 1.0 : 0.0); } GCL_IN V4 pick(V4 m, V4 x, V4 y) { GCL_4(m.q[j] != 0 ? x.q[j] : y.q[j]); } GCL_IN V4 mad(V4 a, V4 b, V4 c) { return a * b + c; }
GCL_IN V4 pow2(V4 t) { GCL_4(fromBits((toBits(t.q[j]) + 1023) << 52)); } GCL_IN V4 split(V4 x, V4& m) { V4 r; for (int j = 0; j < 4; ++j) { const long long b = toBits(x.q[j]), k = (b - 0x3fe6a09e667f3bcdLL) >> 52; m.q[j] = fromBits(b - (k << 52)); r.q[j] = (double) k; } return r; }
#endif
GCL_IN V4 vexp(V4 x) {
    x = vmin(vmax(x, set1(-700)), set1(700)); const V4 t = mad(x, set1(1.4426950408889634), set1(6755399441055744.0)), k = t - set1(6755399441055744.0), r = (x - k * set1(0.693147180369123816490)) - k * set1(1.90821492927058770002e-10), r2 = r * r, r4 = r2 * r2;
    const V4 a = set1(1) + r, b = mad(r, set1(1.0 / 6), set1(0.5)), c = mad(r, set1(1.0 / 120), set1(1.0 / 24)), d = mad(r, set1(1.0 / 5040), set1(1.0 / 720)), e = mad(r, set1(1.0 / 362880), set1(1.0 / 40320)), f = mad(r, set1(1.0 / 39916800), set1(1.0 / 3628800));
    return mad(mad(mad(r2, f, e), r4, mad(r2, d, c)), r4, mad(r2, b, a)) * pow2(t);
}
GCL_IN V4 vlog(V4 x) {
    V4 m; const V4 k = split(x, m), s = (m - set1(1)) / (m + set1(1)), z = s * s, z2 = z * z;
    const V4 lo = mad(z2, mad(z, set1(1.0 / 7), set1(0.2)), mad(z, set1(1.0 / 3), set1(1))), hi = mad(z2, mad(z, mad(z, set1(1.0 / 17), set1(1.0 / 15)), set1(1.0 / 13)), mad(z, set1(1.0 / 11), set1(1.0 / 9)));
    return mad(k, set1(0.6931471805599453), set1(2) * s * mad(z2 * z2, hi, lo));
}
GCL_IN V4 vsoftplus(V4 x, V4& sig) { const V4 one = set1(1), e = vexp(vmin(x, set1(35))), h = gt(x, set1(35)); sig = pick(h, one, e / (one + e)); const V4 small = e * (one - e * (set1(0.5) - e * set1(1.0 / 3))); return pick(h, x, pick(gt(set1(1e-4), e), small, vlog(one + e))); }

// Up to four tubes at once; triodes and pentodes share everything except the control voltage and the plate function.
struct TubeBatch { int n; int at[4]; bool pent[4]; const PentodeModel* pm[4]; double count[4]; alignas(32) double imu[4], ex[4], b2[4], ikg[4], kp[4], ikp[4], kvb[4], tri[4], gg[4], gx[4], gc[4], igc[4]; };
GCL_IN void makeBatch(TubeBatch& b, const KernelDev* d, int n) {
    b.n = n; for (int j = 0; j < 4; ++j) { const KernelDev& q = d[j < n ? j : 0]; const bool p = q.type == Dev::Pentode; b.at[j] = q.at; b.pent[j] = p; const auto fill = [&](const auto& m, double c) { b.imu[j] = 1 / m.mu; b.ex[j] = m.ex; b.b2[j] = 2 * c; b.ikg[j] = 1 / m.kg; b.kp[j] = m.kp; b.ikp[j] = 1 / m.kp; b.kvb[j] = m.kvb; b.gg[j] = m.gg * c; b.gx[j] = m.gx; b.gc[j] = m.gc; b.igc[j] = 1 / m.gc; };
        b.count[j] = p ? q.p0 : 1; b.tri[j] = p ? 0 : 1; if (p) { b.pm[j] = (const PentodeModel*) q.model; fill(*b.pm[j], q.p0); } else { b.pm[j] = nullptr; fill(*(const TriodeModel*) q.model, 1); } }
}
GCL_IN void evalBatch(const TubeBatch& b, const double* vv, double* cur, double* G) {
    alignas(32) double g0[4], c0[4], o1[4], o2[4], o3[4], ig[4], gg[4]; bool grid = false;
    for (int j = 0; j < 4; ++j) { const double* u = vv + b.at[j]; g0[j] = u[0]; c0[j] = u[1]; if (b.gc[j] * u[0] > -20.7) grid = true; ig[j] = gg[j] = 0; }
    const V4 vg = load(g0), c = load(c0), zero = set1(0), ok = gt(c, set1(0)), cc = vmax(c, set1(1e-3)), tri = gt(load(b.tri), set1(0.5));      // c: plate volts for a triode, screen volts for a pentode
    if (grid) { V4 s; const V4 x = load(b.gc) * vg, on = gt(x, set1(-20.7)), l = vsoftplus(x, s) * load(b.igc), i = load(b.gg) * vexp(load(b.gx) * vlog(l)); store(ig, pick(on, i, zero)); store(gg, pick(on, load(b.gx) * i / l * s, zero)); }
    const V4 is = pick(tri, set1(1) / vsqrt(mad(cc, cc, load(b.kvb))), set1(1) / cc); V4 sg; const V4 l = vsoftplus(load(b.kp) * mad(vg, is, load(b.imu)), sg), e = cc * load(b.ikp) * l, live = gt(e, set1(1e-12)), es = vmax(e, set1(1e-30));
    const V4 p = load(b.b2) * vexp(load(b.ex) * vlog(es)), d = load(b.ex) * p / es; auto keep = [&](V4 x) { return pick(ok, pick(live, x, zero), zero); };
    const V4 w = pick(tri, cc * cc * sg * vg * is * is * is, sg * vg * is); store(o1, keep(p)); store(o2, keep(d * pick(tri, cc * sg * is, sg))); store(o3, keep(d * (l * load(b.ikp) - w)));   // space current and its slopes
    for (int j = 0; j < b.n; ++j) { double* i = cur + b.at[j]; double* g = G + b.at[j] * 3; i[0] = ig[j]; g[0] = gg[j];
        if (! b.pent[j]) { const double k = b.ikg[j]; i[1] = o1[j] * k; g[1] = 0; g[3] = o2[j] * k; g[4] = o3[j] * k; continue; }
        const auto& m = *b.pm[j]; const double v2 = vv[b.at[j] + 2], vp = dmax(v2, 0.0), vs = dmax(c0[j], 1e-3), at = atan(vp / m.kvb), h = at * (1 + m.lam * vp) * b.ikg[j], dh = v2 > 0 ? ((1 + m.lam * vp) * m.kvb / (m.kvb * m.kvb + vp * vp) + at * m.lam) * b.ikg[j] : 0, x = vp > 5 * vs ? 0 : 3 * fexp(-vp / (0.12 * vs)), ik = 1 / m.kg2, q = (1 + x) * ik;
        g[1] = g[2] = 0; i[1] = o1[j] * q; g[3] = o2[j] * q; g[4] = o3[j] * q + o1[j] * x * vp / (0.12 * vs * vs) * ik; g[5] = v2 > 0 ? -o1[j] * x / (0.12 * vs) * ik : 0; i[2] = o1[j] * h; g[6] = o2[j] * h; g[7] = o3[j] * h; g[8] = o1[j] * dh; }
}
}

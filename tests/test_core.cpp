#include "Cabinet.h"
#include "Library.h"
#include "Live.h"
#include "Resampler.h"
#include <cmath>
#include <cstdio>
#include <thread>
using namespace gcl;
static int failed = 0, checks = 0;
#define CHECK(c, ...) do { ++checks; if (! (c)) { ++failed; std::printf("FAIL line %d: %s  ", __LINE__, #c); std::printf(__VA_ARGS__); std::puts(""); } } while (0)
static double db(std::complex<double> z) { return 20 * std::log10(std::abs(z) + 1e-30); }
static Circuit named(const char* s) { for (auto& e : library()) if (e.name.find(s) != std::string::npos) return e.make(); std::abort(); }
static std::unique_ptr<Engine> mk(const Circuit& c, double fs = 96000) { std::string e; auto p = Engine::build(c, fs, e); CHECK(p != nullptr, "%s: %s", c.name.c_str(), e.c_str()); return p; }

static void tubes() {
    struct T { const char* n; double vp, vg, ip, gm, rp; };
    for (auto t : { T { "12AX7", 250, -2, 1.2, 1.6, 62.5 }, T { "12AX7", 100, -1, .5, 1.25, 80 }, T { "12AT7", 250, -2, 10, 5.5, 10.9 }, T { "12AU7", 250, -8.5, 10.5, 2.2, 7.7 }, T { "12AU7", 100, 0, 11.8, 3.1, 6.25 }, T { "5751", 250, -3, 1.0, 1.2, 58 }, T { "12AY7", 250, -4, 3, 1.75, 22.8 }, T { "6SN7", 250, -8, 9, 2.6, 7.7 }, T { "6SL7", 250, -2, 2.3, 1.6, 44 } }) {
        double v[2] = { t.vg, t.vp }, i[2], g[4]; evalTriode(pick(triodes(), t.n), v, i, g);
        CHECK(std::abs(i[1] * 1e3 / t.ip - 1) < .05, "%s Ip %.3g want %.3g", t.n, i[1] * 1e3, t.ip); CHECK(std::abs(g[2] * 1e3 / t.gm - 1) < .06, "%s gm %.3g", t.n, g[2] * 1e3); CHECK(std::abs(1e-3 / g[3] / t.rp - 1) < .12, "%s rp %.3g", t.n, 1e-3 / g[3]);
    }
    struct P { const char* n; double vp, vs, vg, ip, is, gm; };
    for (auto t : { P { "EL34", 250, 265, -13.5, 100, 14.9, 11 }, P { "EL84", 250, 250, -7.3, 48, 5.5, 11.3 }, P { "6L6", 250, 250, -14, 72, 5, 6 }, P { "6L6", 350, 250, -18, 54, 2.5, 5.2 }, P { "5881", 250, 250, -14, 75, 4.3, 6.1 }, P { "6V6", 250, 250, -12.5, 45, 4.5, 4.1 }, P { "KT66", 250, 250, -15, 85, 6.3, 7 }, P { "KT88", 250, 250, -15, 140, 3, 11.5 }, P { "6550", 250, 250, -14, 140, 12, 11 } }) {
        double v[3] = { t.vg, t.vs, t.vp }, i[3], g[9]; evalPentode(pick(pentodes(), t.n), 1, v, i, g);
        CHECK(std::abs(i[2] * 1e3 / t.ip - 1) < .05, "%s Ip %.4g", t.n, i[2] * 1e3); CHECK(std::abs(i[1] * 1e3 / t.is - 1) < .22, "%s Is %.4g", t.n, i[1] * 1e3); CHECK(std::abs(g[6] * 1e3 / t.gm - 1) < .05, "%s gm %.4g", t.n, g[6] * 1e3);
    }
}
// Every analytic derivative must match a numerical one, or Newton's method silently slows or fails.
template <class F> static void deriv(const char* n, int m, F f, std::vector<double> v) {
    double i[3], g[9], a[3], b[3], t[9]; f(v.data(), i, g);
    for (int c = 0; c < m; ++c) { const double h = 1e-6; auto w = v; w[(size_t) c] += h; f(w.data(), a, t); w[(size_t) c] -= 2 * h; f(w.data(), b, t); for (int r = 0; r < m; ++r) { const double num = (a[r] - b[r]) / (2 * h), e = std::abs(num - g[r * m + c]); CHECK(e < 1e-9 + 2e-4 * std::abs(num), "%s d%d/d%d %.6g vs %.6g", n, r, c, g[r * m + c], num); } }
}
static void derivatives() {
    for (auto& m : triodes()) for (double vg : { -3., -.5, .6 }) for (double vp : { 5., 150., 380. }) deriv(m.name.c_str(), 2, [&](auto... x) { evalTriode(m, x...); }, { vg, vp });
    for (auto& m : pentodes()) for (double vg : { -30., -5., 2. }) for (double vp : { 8., 60., 400. }) deriv(m.name.c_str(), 3, [&](auto... x) { evalPentode(m, 2, x...); }, { vg, 300, vp });
    for (auto& m : bjts()) { const double s = m.pnp ? -1 : 1; for (double be : { .1, .3 }) for (double bc : { -5., .1 }) deriv(m.name.c_str(), 2, [&](auto... x) { evalBjt(m, x...); }, { s * be, s * bc }); }
    for (auto& m : jfets()) for (double d : { -.3, .2, 5. }) deriv(m.name.c_str(), 2, [&](auto... x) { evalJfet(m, x...); }, { m.vp * .5, d });
    for (auto& m : mosfets()) for (double d : { .2, 5. }) deriv(m.name.c_str(), 2, [&](auto... x) { evalMosfet(m, x...); }, { m.vth + .7, d });
}
static Circuit rc() { Circuit c; auto in = c.add(Kind::Input, 0, 0).uid; auto r = c.add(Kind::Resistor, 0, 0).uid; auto k = c.add(Kind::Capacitor, 0, 0).uid; auto g = c.add(Kind::Ground, 0, 0).uid; auto o = c.add(Kind::Output, 0, 0).uid; c.find(in)->params["rs"] = 1; c.find(r)->params["value"] = 10e3; c.find(k)->params["value"] = 10e-9; c.find(k)->params["esr"] = 0; c.connect({ in, 0 }, { r, 0 }); c.connect({ r, 1 }, { k, 0 }); c.connect({ k, 1 }, { g, 0 }); c.connect({ k, 0 }, { o, 0 }); return c; }
static void passive() {
    auto e = mk(rc(), 192000); for (double f : { 100., 1591.5, 10000. }) { const double want = -10 * std::log10(1 + std::pow(2 * M_PI * f * 10001 * 10e-9, 2)); CHECK(std::abs(db(e->transfer(f)) - want) < .01, "RC at %g: %g want %g", f, db(e->transfer(f)), want); }
    auto h = analyseHarmonics(*e, 1600, 1); CHECK(std::abs(20 * std::log10(h.fundamental) + 10 * std::log10(1 + std::pow(2 * M_PI * 1600 * 10001 * 10e-9, 2))) < .02, "transient RC"); CHECK(h.thd < 1e-9, "linear circuits must not distort: %g", h.thd);
}
static void files() {
    for (auto& l : library()) { auto c = l.make(); Circuit d; std::string er; CHECK(Circuit::load(c.save(), d, er), "%s", er.c_str()); CHECK(d.save() == c.save(), "round trip %s", c.name.c_str()); }
    Circuit d; std::string er; auto s = named("808").save(); CHECK(! Circuit::load(s.substr(0, s.size() / 2), d, er), "truncated file accepted"); CHECK(! Circuit::load("junk", d, er), "junk accepted");
    for (auto [t, v] : std::vector<std::pair<const char*, double>> { { "4k7", 4700 }, { "4.7k", 4700 }, { "22n", 22e-9 }, { "0.68u", .68e-6 }, { "1M", 1e6 }, { "2M2", 2.2e6 }, { "100", 100 }, { "1e-6", 1e-6 }, { "10R", 10 }, { "-38", -38 } }) { double x = 0; CHECK(parseValue(t, x) && std::abs(x - v) < std::abs(v) * 1e-9, "%s -> %g", t, x); }
    double x; CHECK(! parseValue("abc", x), "text parsed as number");
}
static void behaviour() {
    for (auto& l : library()) { auto c = l.make(); auto e = mk(c, 96000); if (! e) continue; const double a = l.category == "Power amps" ? 60 : 1.0; double pk = 0; for (int k = 0; k < 48000; ++k) { double y = e->tick(a * std::sin(k * .0214) * (k < 24000)); pk = std::max(pk, std::abs(y)); CHECK(std::isfinite(y), "%s", c.name.c_str()); if (! std::isfinite(y)) break; } CHECK(e->failures() == 0, "%s: %ld unsolved samples when overdriven", c.name.c_str(), e->failures()); CHECK(pk < 1000, "%s peak %g", c.name.c_str(), pk); }
    // Component changes must change the sound for electrical reasons.
    auto thd = [&](Circuit c, double v = .02) { auto e = mk(c); return e ? analyseHarmonics(*e, 440, v) : Harmonics {}; };
    auto a = named("808"); auto h0 = thd(a, .1); for (auto& p : a.parts) if (p.kind == Kind::Diode) p.model = "Red LED"; auto h1 = thd(a, .1); CHECK(h1.fundamental > h0.fundamental * 1.4, "LEDs clip later: %g vs %g", h1.fundamental, h0.fundamental);
    auto m = named("2203"); auto g0 = db(mk(m)->transfer(1000)); for (auto& p : m.parts) if (p.kind == Kind::Triode) p.model = "12AU7"; auto g1 = db(mk(m)->transfer(1000)); CHECK(g0 - g1 > 20, "12AU7 lowers gain: %g -> %g", g0, g1);
    auto f = named("blackface"); auto t0 = db(mk(f)->transfer(5000)); f.findName("Treble")->params["pos"] = 0; CHECK(t0 - db(mk(f)->transfer(5000)) > 6, "treble control");
    auto w = named("50 W"); const double z0 = std::abs(mk(w)->outputImpedance(1000)); std::vector<int> rm; for (auto& p : w.parts) if (p.kind == Kind::Resistor && p.get("value") == 100e3 && p.rot == 2) rm.push_back(p.uid); for (int u : rm) w.remove(u); CHECK(rm.size() == 1 && std::abs(mk(w)->outputImpedance(1000)) > z0 * 1.5, "removing feedback raises output impedance");
    // Sag: the supply must droop under drive.
    { auto s = named("50 W"); auto e = mk(s); const int net = e->netlist().nets.at(s.findName("Choke")->uid, 0); std::vector<double> v((size_t) e->numNets()); e->probe(v.data()); const double idle = v[(size_t) net]; double low = 1e9; for (int k = 0; k < 48000; ++k) { e->tick(50 * std::sin(k * .0065)); if (k % 64 == 0) { e->probe(v.data()); low = std::min(low, v[(size_t) net]); } } CHECK(idle - low > 8 && idle - low < 120, "supply sag %g V from %g", idle - low, idle); }
    { auto o = named("50 W"); auto e = mk(o); std::vector<double> y; double pw = 0; int n = 0; for (int k = 0; k < 96000; ++k) { const double v = e->tick(40 * std::sin(2 * M_PI * 400 * k / 96000.)); if (k > 48000) { pw += v * v; ++n; } } pw = pw / n / 16; CHECK(pw > 35 && pw < 95, "50 W amp delivers %g W when driven hard", pw); }
}
static void broken() {
    std::string er; Circuit c; CHECK(! Engine::build(c, 48000, er), "empty circuit built"); c.add(Kind::Resistor, 0, 0); Engine::build(c, 48000, er);
    for (int k = 0; k < (int) Kind::Count; ++k) { Circuit d; auto u = d.add((Kind) k, 0, 0).uid; d.add(Kind::Ground, 0, 0); d.add(Kind::Output, 0, 0); (void) u; auto e = Engine::build(d, 48000, er); if (e) for (int i = 0; i < 100; ++i) CHECK(std::isfinite(e->tick(.1)), "loose %s", info((Kind) k).id.c_str()); }
    // Cut every single wire of a real amp in turn: the app must survive whatever the user does.
    for (const char* n : { "50 W", "RAT", "Big Muff" }) { auto a = named(n); int built = 0; for (size_t i = 0; i < a.wires.size(); ++i) { auto b = a; b.wires.erase(b.wires.begin() + (long) i); auto e = Engine::build(b, 48000, er); if (! e) continue; ++built; for (int k = 0; k < 400; ++k) { double y = e->tick(std::sin(k * .1)); CHECK(std::isfinite(y), "%s wire %zu", n, i); if (! std::isfinite(y)) break; } } CHECK(built > (int) a.wires.size() * 9 / 10, "%s: only %d of %zu cut circuits solved", n, built, a.wires.size()); }
    for (double v : { 0., .5, 1.5, 3., 18. }) { auto a = named("808"); for (auto& p : a.parts) if (p.kind == Kind::Supply) p.params["value"] = v; mk(a); }
}
// Long, brutal, broadband drive on every circuit with both kernels: nothing may fail, latch or leave the supply range.
static void torture() {
    for (const Kernel* kn : { &kernelBase(), hasAvx2() ? &kernelAvx2() : &kernelBase() }) for (auto& l : library()) { if (l.name.find("mains") != l.name.npos) continue; for (double fs : { 44100., 96000. }) { auto c = l.make(); auto e = mk(c, fs); e->useKernel(*kn); const double pk = l.category == "Power amps" ? 80 : 4; unsigned seed = 1; std::vector<double> nv((size_t) e->numNets()); double top = 0;
        for (int k = 0; k < (int) (fs * .4); ++k) { seed = seed * 1664525 + 1013904223; const double noise = seed / 2147483648.0 - 1, t = k / fs, env = std::fmod(t, .25) < .15; e->tick(pk * env * (.5 * noise + (std::sin(2 * M_PI * 82 * t) > 0 ? .5 : -.5))); if (k % 97 == 0) { e->probe(nv.data()); for (double x : nv) top = std::max(top, std::abs(x)); } }
        for (int k = 0; k < (int) (fs * (l.category.rfind("Pedals: m", 0) == 0 || l.category.rfind("Pedals: d", 0) == 0 ? 2 : .7)); ++k) e->tick(0); const double a = std::abs(e->tick(0)); CHECK(e->failures() == 0, "%s at %g (%s): %ld unsolved", c.name.c_str(), fs, kn->name, e->failures()); CHECK(top < 5000, "%s: %g V somewhere", c.name.c_str(), top); CHECK(a < .05, "%s does not return to silence: %g", c.name.c_str(), a); } }
}
// Every control of every circuit, at random positions, on both kernels: a bias point must always be found.
static void knobs() {
    for (const Kernel* kn : { &kernelBase(), &kernel() }) { forceKernel(kn); unsigned seed = 7; auto U = [&] { seed = seed * 1664525 + 1013904223; return seed / 4294967296.0; };
        for (auto& l : library()) { if (l.name.find("mains") != l.name.npos) continue; int bad = 0; for (int t = 0; t < 150; ++t) { auto c = l.make(); for (auto& p : c.parts) if (p.kind == Kind::Pot) p.params["pos"] = U(); std::string er; if (! Engine::build(c, 96000, er)) ++bad; } CHECK(bad == 0, "%s (%s): %d of 150 knob settings have no bias point", l.name.c_str(), kn->name, bad); } }
    forceKernel(nullptr);
}
static void live() {
    // Turning a control and swapping tubes while a tone plays must not click.
    auto c = named("blackface"); const double fs = 96000; LiveCircuit l; l.submit(mk(c, fs), false); std::vector<double> y, b(64); const double w = 2 * M_PI * 200 / fs; long k = 0;
    auto run = [&](int blocks) { for (int i = 0; i < blocks; ++i) { for (auto& x : b) x = .02 * std::sin(w * (double) k++); l.process(b.data(), 64, fs); y.insert(y.end(), b.begin(), b.end()); } };
    run(1500); auto rough = [&](size_t from) { double m = 0; for (size_t i = from + 2; i < y.size(); ++i) m = std::max(m, std::abs(y[i] - 2 * y[i - 1] + y[i - 2])); return m; };
    const double steady = rough(y.size() - 9600); size_t at = y.size(); for (int s = 0; s < 40; ++s) { c.findName("Volume")->params["pos"] = .5 + .004 * s; l.submit(mk(c, fs), true); run(6); } CHECK(rough(at) < steady * 4, "knob: curvature %g, steady %g", rough(at), steady);
    at = y.size(); for (auto& p : c.parts) if (p.kind == Kind::Triode) p.model = "12AT7"; l.submit(mk(c, fs), false); run(300); CHECK(rough(at) < steady * 6, "tube swap: curvature %g, steady %g", rough(at), steady); CHECK(l.swaps == 42, "swaps %d", l.swaps.load());
    std::atomic<bool> stop { false }; auto base = named("808"); std::thread t([&] { for (int i = 0; i < 300 && ! stop; ++i) { base.findName("Drive")->params["pos"] = (i % 100) / 100.; std::string e; l.submit(Engine::build(base, fs, e), i % 7 != 0); } }); run(4000); stop = true; t.join(); run(10); for (size_t i = y.size() - 640; i < y.size(); ++i) CHECK(std::isfinite(y[i]), "after stress");
}
static void kernels() {
    for (double x = -690; x < 690; x += .37) CHECK(std::abs(fastExp(x) / std::exp(x) - 1) < 1e-13, "exp %g", x);
    for (double x = 1e-300; x < 1e300; x *= 1.37) CHECK(std::abs(fastLog(x) - std::log(x)) < 1e-15 * std::abs(std::log(x)) + 4e-16 + 1e-14 * (std::abs(std::log(x)) > 1), "log %g: %.17g", x, fastLog(x));
    std::printf("solver kernel in use: %s\n", kernel().name);
    if (hasAvx2()) for (auto& l : library()) { auto c = l.make(); auto a = mk(c), b = mk(c); a->useKernel(kernelBase()); b->useKernel(kernelAvx2()); const double pk = l.category == "Power amps" ? 20 : .3; double e = 0, m = 0; for (int k = 0; k < 9600; ++k) { const double x = pk * std::sin(k * .03), y = a->tick(x), z = b->tick(x); e = std::max(e, std::abs(y - z)); m = std::max(m, std::abs(y)); } CHECK(e < 1e-4 * m, "%s: baseline and AVX2 differ by %g of %g", c.name.c_str(), e, m); }
    // The batched tube equations against the one-at-a-time versions
    for (double vg : { -45., -3., -.7, .4, 3. }) for (double vp : { -20., .5, 40., 300. }) for (double vs : { 5., 250. }) { alignas(32) char bb[kBatchBytes]; KernelDev d[4] = { { Dev::Triode, 0, 2, 0, &triodes()[0], 0, 0 }, { Dev::Pentode, 2, 3, 0, &pentodes()[0], 1, 0 }, { Dev::Triode, 5, 2, 0, &triodes()[4], 0, 0 }, { Dev::Pentode, 7, 3, 0, &pentodes()[2], 2, 0 } }; const double v[10] = { vg, vp, vg, vs, vp, vg, vp, vg, vs, vp }; double i[10], g[30] {}, r[3], t[9]; kernel().batch(d, 4, bb); KernelView k; k.np = 10; k.devs = k.tubes = 4; k.dev = d; k.batches = bb; kernel().eval(k, v, i, g);
        for (int q = 0; q < 4; ++q) { const int m = d[q].ports; if (m == 2) evalTriode(*(const TriodeModel*) d[q].model, v + d[q].at, r, t); else evalPentode(*(const PentodeModel*) d[q].model, d[q].p0, v + d[q].at, r, t); for (int a = 0; a < m; ++a) { CHECK(std::abs(i[d[q].at + a] - r[a]) < 1e-11 + 1e-9 * std::abs(r[a]), "batch i vg %g vp %g: %g %g", vg, vp, i[d[q].at + a], r[a]); for (int c = 0; c < m; ++c) CHECK(std::abs(g[(d[q].at + a) * 3 + c] - t[a * m + c]) < 1e-11 + 1e-8 * std::abs(t[a * m + c]), "batch g %d%d vg %g vp %g vs %g: %g %g", a, c, vg, vp, vs, g[(d[q].at + a) * 3 + c], t[a * m + c]); } } }
}
// Each effect must do the job a player expects of it.
struct Rig1 { Circuit c; std::unique_ptr<Engine> e; double fs = 96000; long k = 0; explicit Rig1(const char* n, std::vector<std::pair<const char*, double>> knobs = {}) : c(named(n)) { for (auto& [a, b] : knobs) { auto* p = c.findName(a); CHECK(p, "no control %s", a); if (p) p->params["pos"] = b; } e = mk(c, fs); }
    std::vector<double> tone(double hz, double pk, double secs) { std::vector<double> y; for (long n = (long) (secs * fs); n > 0; --n, ++k) y.push_back(e->tick(pk * std::sin(2 * M_PI * hz * (double) k / fs))); return y; } };
static double level(const std::vector<double>& y, double hz, size_t from, size_t n, double fs = 96000) { std::complex<double> z = 0; for (size_t i = from; i < from + n; ++i) z += y[i] * std::polar(1.0, -2 * M_PI * hz * (double) i / fs) * (1 - std::cos(2 * M_PI * (double) (i - from) / (double) n)); return 2 * std::abs(z) / (double) n; }
static double sweep(const char* n, double hz, double secs, std::vector<std::pair<const char*, double>> kn = {}) { Rig1 r(n, kn); auto y = r.tone(hz, .05, secs + .5); double lo = 1e9, hi = 0; for (size_t i = 48000; i + 4800 < y.size(); i += 1200) { const double a = level(y, hz, i, 4800); lo = std::min(lo, a); hi = std::max(hi, a); } CHECK(r.e->failures() == 0, "%s failures", n); return 20 * std::log10(hi / std::max(lo, 1e-9)); }
static void pedals() {
    { Rig1 a("compressor"), b("compressor"); auto x = a.tone(440, .01, 2), y = b.tone(440, .2, 2); if (! a.e || ! b.e) return; const double q = 20 * std::log10(level(y, 440, 144000, 24000) / level(x, 440, 144000, 24000)); std::printf("compressor: 26 dB in -> %.1f dB out\n", q); CHECK(q > 0 && q < 17, "compressor ratio %.1f dB", q); }
    { Rig1 a("noise gate"), b("noise gate"); auto x = a.tone(220, .0003, 1.5), y = b.tone(220, .05, 1.5); const double ga = 20 * std::log10(level(x, 220, 96000, 24000) / .0003), gb = 20 * std::log10(level(y, 220, 96000, 24000) / .05); std::printf("gate: closed %.0f dB, open %.1f dB\n", ga, gb); CHECK(gb > -4 && ga < gb - 30, "gate %.1f / %.1f", ga, gb); }
    { const std::pair<const char*, double> band[] = { { "100 Hz", 100 }, { "250 Hz", 250 }, { "630 Hz", 630 }, { "1.6 kHz", 1600 }, { "4 kHz", 4000 } }; for (auto& [n, f] : band) { double g[3]; int k = 0; for (double p : { 0., .5, 1. }) { std::vector<std::pair<const char*, double>> kn; for (auto& q : band) kn.push_back({ q.first, q.first == n ? p : .5 }); g[k++] = db(Rig1("graphic EQ", kn).e->transfer(f)); } std::printf("EQ %s: %+.1f / %+.1f dB\n", n, g[0] - g[1], g[2] - g[1]); CHECK(std::abs(g[0] - g[1]) > 9 && std::abs(g[2] - g[1]) > 9 && (g[0] - g[1]) * (g[2] - g[1]) < 0 && std::abs(g[1]) < 1, "EQ %s %.1f %.1f %.1f", n, g[0], g[1], g[2]); } }
    { double pk[2]; int k = 0; for (double p : { .02, .98 }) { Rig1 r("wah", { { "Wah", p } }); double best = -999, at = 0; for (double f = 200; f < 5000; f *= 1.01) if (double g = db(r.e->transfer(f)); g > best) { best = g; at = f; } pk[k++] = at; std::printf("wah at %.0f%%: peak %.0f Hz, %.1f dB\n", p * 100, at, best); } CHECK(std::max(pk[0], pk[1]) / std::min(pk[0], pk[1]) > 2.5, "wah range %g-%g", pk[0], pk[1]); }
    { const double p = sweep("phaser", 700, 2), f = sweep("flanger", 1500, 4), c = sweep("chorus", 1000, 2), t = sweep("tremolo", 440, 1); std::printf("modulation depth: phaser %.0f, flanger %.0f, chorus %.0f, tremolo %.0f dB\n", p, f, c, t); CHECK(p > 9, "phaser"); CHECK(f > 12, "flanger"); CHECK(c > 6, "chorus"); CHECK(t > 6 && t < 40, "tremolo"); }
    for (auto n : { "echo", "Analog delay" }) { Rig1 r(n, { { "Mix", 1 }, { "Repeats", .5 } }); auto a = r.tone(700, .1, .02); auto y = r.tone(700, 0, 1.6); auto wet = [&](double t) { return level(y, 700, (size_t) (t * 96000), 1920); }; double best = 0, at = 0; for (double t = .015; t < .65; t += .002) if (wet(t) > best) { best = wet(t); at = t + .02; }      // time from the start of the burst
        const auto& chip = *std::find_if(r.c.parts.begin(), r.c.parts.end(), [](auto& p) { return p.kind == Kind::EchoChip || p.kind == Kind::Bbd; }); const double ctl = r.e->dcVolts()[(size_t) r.e->netlist().nets.at(chip.uid, 2)], want = chip.kind == Kind::EchoChip ? .0297 + 11.46e-6 * 10 * ctl / (2.5 - ctl) : 2048 / (26.5e3 * std::exp2(-.44 * (ctl - 4.5))); std::printf("%s: %.0f ms, chip says %.0f; second repeat %.0f%% of first\n", n, at * 1e3, want * 1e3, 100 * wet(2 * at - .02) / best); CHECK(std::abs(at - want) < .012, "%s arrives at %g, want %g", n, at, want); CHECK(wet(2 * at - .02) > .1 * best && wet(2 * at - .02) < .95 * best, "%s repeats", n); }
    { Rig1 r("reverb", { { "Mix", 1 }, { "Decay", .8 } }); r.tone(500, .2, .05); auto y = r.tone(500, 0, 4); auto en = [&](double t) { return 20 * std::log10(level(y, 500, (size_t) (t * 96000), 9600) + 1e-12); }; double t60 = 0; for (double t = .1; t < 3.8 && t60 == 0; t += .02) if (en(t) < en(.05) - 60) t60 = t; std::printf("reverb time %.2f s\n", t60); CHECK(t60 > .4, "reverb dies at %g", t60); }
    { Rig1 r("Octave-up"); auto y = r.tone(440, .1, 1); const double q = 20 * std::log10(level(y, 880, 48000, 24000) / level(y, 440, 48000, 24000)); std::printf("octave up: octave %.0f dB above the note\n", q); CHECK(q > 12, "octave %g", q); }
    { Rig1 r("Sub-octave", { { "Blend", 1 } }); auto y = r.tone(220, .1, 1.5); const double q = 20 * std::log10(level(y, 110, 96000, 24000) / level(y, 220, 96000, 24000)); std::printf("sub octave: %.0f dB above the note\n", q); CHECK(q > 12, "sub %g", q); }
    { auto e = mk(named("Line buffer")); for (double f : { 40., 1000., 15000. }) CHECK(std::abs(db(e->transfer(f))) < .3, "buffer at %g: %g", f, db(e->transfer(f))); }
    // The small-signal analysis and the running circuit must agree about a bucket-brigade line.
    { Rig1 r("Analog delay", { { "Mix", 1 }, { "Repeats", 0 } }); const double hz = 480; auto y = r.tone(hz, .05, 1.5); CHECK(std::abs(20 * std::log10(level(y, hz, 96000, 24000) / .05) - db(r.e->transfer(hz))) < .3, "delay analysis %g vs %g", 20 * std::log10(level(y, hz, 96000, 24000) / .05), db(r.e->transfer(hz))); }
    // Labels join nets by name; pasting a second circuit must not short its nets to the first.
    { auto a = named("chorus"); const int before = findNets(a).count; a.merge(named("flanger"), 0, 200); CHECK(findNets(a).count == before + findNets(named("flanger")).count - 1, "merged labels"); }
    // Loud playing must not disturb an LFO: the triangle's period with a hot signal equals the period in silence.
    for (auto n : { "phaser", "chorus" }) { double per[2]; for (int loud = 0; loud < 2; ++loud) { Rig1 r(n, { { "Rate", .6 } }); const int net = r.e->netlist().nets.at(r.c.findName("Rate")->uid, 1); std::vector<double> v((size_t) r.e->numNets()); double last = 0; long first = 0, end = 0; int c = 0; for (long k = 0; k < 96000 * 3; ++k) { const double t = k / 96000.; r.e->tick(loud * 6 * std::tanh(6 * std::sin(2 * M_PI * 110 * t) + 3 * std::sin(2 * M_PI * 1900 * t))); r.e->probe(v.data()); if (last < 4.5 && v[(size_t) net] >= 4.5 && k > 100) { if (! c++) first = k; end = k; } last = v[(size_t) net]; } per[loud] = (double) (end - first) / std::max(1, c - 1); CHECK(r.e->meanIterations() < 6, "%s works too hard: %g", n, r.e->meanIterations()); } CHECK(per[0] > 5000 && std::abs(per[1] / per[0] - 1) < .03, "%s LFO period %g quiet, %g loud", n, per[0], per[1]); }
    // Knobs on an oscillating pedal: the LFO keeps its place.
    { auto c = named("tremolo"); LiveCircuit l; l.submit(mk(c), false); std::vector<double> b(64); double top = 0; for (int i = 0; i < 3000; ++i) { for (auto& x : b) x = 0; if (i % 10 == 5) { c.findName("Rate")->params["pos"] = .3 + .4 * (i % 50) / 50; l.submit(mk(c), true); } l.process(b.data(), 64, 96000); if (i > 1500) for (double x : b) top = std::max(top, std::abs(x)); } CHECK(top < .01, "turning Rate thumps: %g V", top); CHECK(l.failures == 0, "failures"); }
}
static void dsp() {
    for (auto [h, m] : std::vector<std::pair<double, double>> { { 44100, 48000 }, { 96000, 48000 }, { 192000, 48000 }, { 48000, 44100 } }) { RateBridge r; r.prepare(h, m, 512); std::vector<double> x(512), y(512); double e = 0, s = 0; long k = 0; for (int b = 0; b < 300; ++b) { const int n = 1 + (b * 97) % 512; for (int i = 0; i < n; ++i) x[(size_t) i] = std::sin(2 * M_PI * 1000 * (double) (k + i) / h); r.process(x.data(), y.data(), n, [](double* a, double* o, int c) { std::copy(a, a + c, o); }); for (int i = 0; i < n; ++i) if (k + i > 4000) { const double w = std::sin(2 * M_PI * 1000 * (double) (k + i - r.latency()) / h); e += (y[(size_t) i] - w) * (y[(size_t) i] - w); s += w * w; } k += n; } CHECK(r.underruns == 0, "%g->%g ran dry", h, m); CHECK(10 * std::log10(e / s) < -60, "resampler %g->%g error %.1f dB", h, m, 10 * std::log10(e / s)); }
    for (int f : { 1, 2, 3 }) for (double hz : { 100., 10000., 19000. }) { Oversampler o; o.prepare(f, 128); double e = 0, r = 0; std::vector<double> x(128), y(128); long k = 0; for (int b = 0; b < 200; ++b) { for (auto& v : x) v = std::sin(2 * M_PI * hz * (double) k++ / 48000); o.up(x.data(), 128); o.down(y.data(), 128); if (b > 20) for (int i = 0; i < 128; ++i) { e += y[(size_t) i] * y[(size_t) i]; r += .5; } } CHECK(std::abs(10 * std::log10(e / r)) < .1, "%dx at %g Hz: %.3f dB", 1 << f, hz, 10 * std::log10(e / r)); }
    for (size_t s = 0; s < speakers().size(); ++s) for (size_t b = 0; b < boxes().size(); ++b) { CabSettings c; c.speaker = (int) s; c.box = (int) b; c.mic[1].on = c.mic[2].on = b % 2; c.mic[1].model = 3; c.mic[1].distanceCm = 20; auto ir = makeCabinetIr(c, 48000); double e = 0; for (float v : ir.l) e += v * v; CHECK(std::isfinite(e) && e > 1e-4 && e < 100, "cabinet %zu/%zu energy %g", s, b, e); }
    CabSettings near, far; near.mic[1].on = near.mic[2].on = far.mic[1].on = far.mic[2].on = false; near.room = far.room = 0; near.mic[0].offCentre = 0; far.mic[0].offCentre = .95; auto hf = [&](CabSettings& c) { auto ir = makeCabinetIr(c, 48000); auto at = [&](double f) { std::complex<double> z = 0; for (size_t i = 0; i < ir.l.size(); ++i) z += (double) ir.l[i] * std::polar(1.0, -2 * M_PI * f * (double) i / 48000); return db(z); }; return at(4000) - at(400); }; CHECK(hf(near) > hf(far) + 2, "off-centre mic is darker: %g vs %g", hf(near), hf(far));
}
int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0); tubes(); derivatives(); passive(); files(); behaviour(); broken(); knobs(); torture(); live(); kernels(); pedals(); dsp();
    std::printf("%d checks, %d failed\n", checks, failed); return failed ? 1 : 0;
}

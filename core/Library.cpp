#include "Library.h"
#include "Models.h"
#include <algorithm>
#include <climits>
#include <cmath>

namespace gcl {
namespace {
// Places parts by net name; ground symbols and shortest wiring are generated.
struct B {
    Circuit c; std::map<std::string, std::vector<PinRef>> nets; std::vector<std::string> labels;   // nets in `labels` are joined by name instead of drawn
    B(const char* n, const char* notes) { c.name = n; c.notes = notes; }
    Component& put(Kind k, const std::string& name, const std::string& model, int x, int y, int r, std::vector<std::string> pins, std::map<std::string, double> par = {}) {
        auto& p = c.add(k, x, y, r, model); if (! name.empty()) p.name = name;
        for (auto& [a, b] : par) p.params[a] = b;
        const int uid = p.uid;
        for (size_t i = 0; i < pins.size(); ++i) {
            if (pins[i] == "0") { int px, py; c.find(uid)->pinPos((int) i, px, py); const bool top = k == Kind::Pot && py < c.find(uid)->y; auto& g = c.add(Kind::Ground, px, py + (top ? -1 : 1), top ? 2 : 0); c.connect({ uid, (int) i }, { g.uid, 0 }); }
            else if (std::find(labels.begin(), labels.end(), pins[i]) != labels.end()) {
                int px, py; auto* q = c.find(uid); q->pinPos((int) i, px, py); double mx = 0, my = 0; const int np = (int) info(k).pins.size(); for (int j = 0; j < np; ++j) { int a, d; q->pinPos(j, a, d); mx += a / (double) np; my += d / (double) np; }
                const double ox = px - mx, oy = py - my; if (np > 1) { if (std::abs(oy) >= std::abs(ox)) py += oy > 0 ? 1 : -1; else px += ox > 0 ? 1 : -1; } else px += 2;
                auto& g = c.add(Kind::Label, px, py); g.name = pins[i]; c.connect({ uid, (int) i }, { g.uid, 0 }); }
            else if (! pins[i].empty()) nets[pins[i]].push_back({ uid, (int) i });
        }
        return *c.find(uid);
    }
    // r = 1 is vertical with pin 1 on top
    void R(double v, int x, int y, int r, const std::string& a, const std::string& b) { put(Kind::Resistor, "", "", x, y, r, { a, b }, { { "value", v } }); }
    void C(double v, int x, int y, int r, const std::string& a, const std::string& b) { put(Kind::Capacitor, "", v >= 0.9e-6 ? "Electrolytic" : v < 2e-9 ? "Ceramic" : "Film", x, y, r, { a, b }, { { "value", v } }); }
    void pot(const char* n, double v, double pos, const char* taper, int x, int y, int r, const std::string& a, const std::string& w, const std::string& b) { put(Kind::Pot, n, taper, x, y, r, { a, w, b }, { { "value", v }, { "pos", pos } }); }
    void in(int x, int y, const std::string& n, double rs = 10e3) { put(Kind::Input, "IN", "", x, y, 0, { n }, { { "rs", rs } }); }
    void out(int x, int y, const std::string& n, double ref) { put(Kind::Output, "OUT", "", x, y, 0, { n }, { { "ref", ref } }); }
    void V(double v, double rs, int x, int y, const std::string& n) { put(Kind::Supply, "", "", x, y, 0, { n }, { { "value", v }, { "rs", rs } }); }
    void tri(const char* m, int x, int y, const std::string& p, const std::string& g, const std::string& k) { put(Kind::Triode, "", m, x, y, 0, { p, g, k }); }
    void D(const char* m, int x, int y, int r, const std::string& a, const std::string& k) { put(Kind::Diode, "", m, x, y, r, { a, k }); }
    void Q(const char* m, int x, int y, const std::string& cc, const std::string& b, const std::string& e) { put(Kind::Bjt, "", m, x, y, 0, { cc, b, e }); }
    void op(const char* m, int x, int y, const std::string& p, const std::string& n, const std::string& o, const std::string& v) { put(Kind::OpAmp, "", m, x, y, 0, { p, n, o, v, "0" }); }
    // Common-cathode stage: tube at (x, 20), plate load up to the rail, cathode network below.
    void stage(const char* m, int x, const std::string& g, const std::string& p, const std::string& k, const std::string& rail, double rp, double rk, double ck) {
        tri(m, x, 20, p, g, k); R(rp, x + 2, 12, 1, rail, p); R(rk, x + 2, 24, 1, k, "0"); if (ck > 0) C(ck, x + 5, 24, 1, k, "0");
    }
    // Passive bass/middle/treble stack fed from net s.
    void stack(int x, const std::string& s, const std::string& o, double ct, double slope, double cb, double cm, double tr, double ba, double mid, bool midPot, double t = .5, double b = .5, double m = .5) {
        C(ct, x, 14, 0, s, "ts1"); R(slope, x, 20, 0, s, "ts2"); C(cb, x + 5, 20, 0, "ts2", "ts3"); C(cm, x + 5, 26, 0, "ts2", "ts5");
        pot("Treble", tr, t, "Linear", x + 12, 18, 3, "ts3", o, "ts1"); pot("Bass", ba, b, "Audio", x + 12, 25, 3, "ts4", "ts3", "ts3");
        if (midPot) pot("Middle", mid, m, "Linear", x + 12, 32, 3, "0", "ts5", "ts4"); else { R(mid, x + 12, 28, 1, "ts4", "0"); nets["ts4"].insert(nets["ts4"].end(), nets["ts5"].begin(), nets["ts5"].end()); nets.erase("ts5"); }
    }
    Circuit done() {
        for (auto& [name, pins] : nets) {            // minimum spanning tree over pin distance
            std::vector<bool> in(pins.size()); if (pins.empty()) continue; in[0] = true;
            for (size_t k = 1; k < pins.size(); ++k) { int best = INT_MAX; size_t bi = 0, bj = 0;
                for (size_t i = 0; i < pins.size(); ++i) if (in[i]) for (size_t j = 0; j < pins.size(); ++j) if (! in[j]) { int ax, ay, bx, by; c.find(pins[i].uid)->pinPos(pins[i].pin, ax, ay); c.find(pins[j].uid)->pinPos(pins[j].pin, bx, by); int d = std::abs(ax - bx) + std::abs(ay - by); if (d < best) { best = d; bi = i; bj = j; } }
                in[bj] = true; c.connect(pins[bi], pins[bj]); }
        }
        return c;
    }
};

Circuit blank() { B b("New circuit", "An empty bench with an input, an output and a 300 V supply."); b.in(2, 20, "in"); b.R(1e6, 6, 20, 1, "in", "0"); b.out(40, 20, "in", 1); b.V(300, 100, 20, 6, "+"); return b.done(); }

Circuit marshall() {
    B b("British 2203-style preamp", "Cascaded high-gain preamp in the style of the Marshall 2203/JCM800: 2.7k/0.68u first stage, unbypassed 10k cold clipper, direct-coupled cathode follower, 33k stack.");
    b.V(300, 1000, 4, 8, "B1"); b.C(50e-6, 8, 8, 1, "B1", "0");
    b.in(0, 20, "in"); b.R(1e6, 2, 20, 1, "in", "0"); b.R(68e3, 4, 20, 0, "in", "g1");
    b.stage("12AX7", 10, "g1", "p1", "k1", "B1", 100e3, 2.7e3, 0.68e-6);
    b.C(22e-9, 14, 18, 0, "p1", "v1"); b.pot("Gain", 1e6, .7, "Audio", 20, 24, 3, "0", "v2", "v1"); b.C(1e-9, 20, 16, 0, "v1", "v2");
    b.stage("12AX7", 26, "v2", "p2", "k2", "B1", 100e3, 10e3, 0);
    b.C(22e-9, 30, 18, 0, "p2", "x1"); b.R(470e3, 35, 18, 0, "x1", "g3"); b.C(470e-12, 35, 15, 0, "x1", "g3"); b.R(470e3, 39, 22, 1, "g3", "0");
    b.stage("12AX7", 42, "g3", "p3", "k3", "B1", 100e3, 820, 0.68e-6);
    b.tri("12AX7", 50, 16, "B1", "p3", "cf"); b.R(100e3, 52, 24, 1, "cf", "0");
    b.stack(56, "cf", "to", 470e-12, 33e3, 22e-9, 22e-9, 220e3, 1e6, 25e3, true, .6, .5, .6);
    b.pot("Master", 1e6, .5, "Audio", 76, 24, 3, "0", "out", "to"); b.out(82, 22, "out", 20); return b.done();
}
Circuit blackface() {
    B b("American blackface-style clean preamp", "Clean channel in the style of the Fender AB763 amps: tone stack between two 12AX7 stages, 100k slope, fixed 6.8k middle, bright cap on the volume control.");
    b.V(270, 1000, 4, 8, "B1"); b.C(20e-6, 8, 8, 1, "B1", "0"); b.in(0, 20, "in"); b.R(1e6, 2, 20, 1, "in", "0"); b.R(34e3, 4, 20, 0, "in", "g1");
    b.stage("12AX7", 10, "g1", "p1", "k1", "B1", 100e3, 1.5e3, 25e-6);
    b.stack(20, "p1", "to", 250e-12, 100e3, 100e-9, 47e-9, 250e3, 250e3, 6.8e3, false, .6, .4);
    b.pot("Volume", 1e6, .5, "Audio", 40, 24, 3, "0", "g2", "to"); b.C(120e-12, 40, 16, 0, "to", "g2");
    b.stage("12AX7", 48, "g2", "p2", "k2", "B1", 100e3, 1.5e3, 25e-6); b.C(22e-9, 52, 18, 0, "p2", "o1"); b.R(220e3, 58, 18, 0, "o1", "out"); b.R(100e3, 64, 22, 1, "out", "0"); b.out(68, 18, "out", 30); return b.done();
}
Circuit slo() {
    B b("American high-gain lead preamp", "Four-stage lead channel in the style of the Soldano SLO and the Peavey and Mesa designs that followed it: 220k first plate, 39k cold clipper, cathode follower into a 47k stack.");
    b.V(330, 1000, 4, 8, "B1"); b.C(47e-6, 8, 8, 1, "B1", "0"); b.in(0, 20, "in"); b.R(1e6, 2, 20, 1, "in", "0"); b.R(68e3, 4, 20, 0, "in", "g1");
    b.stage("12AX7", 10, "g1", "p1", "k1", "B1", 220e3, 1.8e3, 1e-6); b.C(22e-9, 14, 18, 0, "p1", "v1"); b.pot("Gain", 1e6, .6, "Audio", 20, 24, 3, "0", "v2", "v1"); b.C(1e-9, 20, 16, 0, "v1", "v2");
    b.stage("12AX7", 26, "v2", "p2", "k2", "B1", 100e3, 1.8e3, 1e-6); b.C(22e-9, 30, 18, 0, "p2", "x1"); b.R(470e3, 35, 18, 0, "x1", "g3"); b.R(470e3, 39, 22, 1, "g3", "0"); b.C(20e-12, 41, 24, 1, "g3", "0");
    b.stage("12AX7", 44, "g3", "p3", "k3", "B1", 100e3, 39e3, 0); b.C(22e-9, 48, 18, 0, "p3", "x2"); b.R(470e3, 53, 18, 0, "x2", "g4"); b.R(470e3, 57, 22, 1, "g4", "0");
    b.stage("12AX7", 60, "g4", "p4", "k4", "B1", 220e3, 1.8e3, 0); b.tri("12AX7", 68, 16, "B1", "p4", "cf"); b.R(100e3, 70, 24, 1, "cf", "0");
    b.stack(74, "cf", "to", 470e-12, 47e3, 20e-9, 20e-9, 250e3, 1e6, 25e3, true, .55, .5, .5); b.pot("Master", 1e6, .4, "Audio", 94, 24, 3, "0", "out", "to"); b.out(100, 22, "out", 20); return b.done();
}
Circuit topboost() {
    B b("British top-boost-style preamp", "Chiming preamp in the style of the Vox AC30 Top Boost: 220k first plate, bright-capped volume, cathode follower driving a 56 pF / 100k treble and bass stack.");
    b.V(275, 1000, 4, 8, "B1"); b.C(16e-6, 8, 8, 1, "B1", "0"); b.in(0, 20, "in"); b.R(1e6, 2, 20, 1, "in", "0"); b.R(34e3, 4, 20, 0, "in", "g1");
    b.stage("12AX7", 10, "g1", "p1", "k1", "B1", 220e3, 1.5e3, 25e-6); b.C(22e-9, 14, 18, 0, "p1", "v1"); b.pot("Volume", 500e3, .5, "Audio", 20, 24, 3, "0", "v2", "v1"); b.C(100e-12, 20, 16, 0, "v1", "v2");
    b.stage("12AX7", 26, "v2", "p2", "k2", "B1", 100e3, 1.5e3, 25e-6); b.tri("12AX7", 34, 16, "B1", "p2", "cf"); b.R(56e3, 36, 24, 1, "cf", "0");
    b.stack(40, "cf", "to", 56e-12, 100e3, 22e-9, 22e-9, 1e6, 1e6, 10e3, false, .6, .4); b.R(1e6, 60, 20, 1, "to", "0"); b.out(64, 18, "to", 20); return b.done();
}
// Long-tailed-pair push-pull output stage.
Circuit pushPull(const char* name, const char* notes, const char* pi, const char* tube, int perSide, double bplus, double bias, double tail, double rk, double rp1, double rp2, double cc, double raa, double zs, double watts, double nfb, double pres, double rkOut, bool cut, double piDrop) {
    B b(name, notes);
    b.V(bplus, 60, 4, 2, "HT"); b.C(50e-6, 10, 2, 1, "HT", "0"); b.put(Kind::Inductor, "Choke", "", 14, 2, 0, { "HT", "SC" }, { { "value", 5 }, { "dcr", 120 } }); b.C(50e-6, 20, 2, 1, "SC", "0"); b.R(piDrop, 23, 2, 0, "SC", "B1"); b.C(22e-6, 29, 2, 1, "B1", "0");
    b.in(0, 18, "in", 1000); b.pot("Volume", 1e6, .8, "Audio", 4, 24, 3, "0", "vi", "in"); b.C(22e-9, 8, 18, 0, "vi", "g1"); b.R(1e6, 13, 20, 1, "g1", "T");
    b.tri(pi, 16, 18, "a1", "g1", "k"); b.tri(pi, 16, 30, "a2", "g2", "k"); b.R(rk, 20, 21, 1, "k", "T"); b.R(tail, 20, 34, 1, "T", nfb > 0 ? "N" : "0"); b.R(1e6, 13, 26, 1, "T", "g2"); b.C(100e-9, 11, 32, 1, "g2", nfb > 0 ? "N" : "0");
    b.R(rp1, 18, 10, 1, "B1", "a1"); b.R(rp2, 26, 10, 1, "B1", "a2");
    b.C(cc, 30, 14, 0, "a1", "c1"); b.C(cc, 30, 30, 0, "a2", "c2");
    if (cut) { b.pot("Cut", 250e3, .5, "Linear", 32, 20, 1, "c1", "cu", "cu"); b.C(4.7e-9, 32, 25, 1, "cu", "c2"); }
    const std::string bn = rkOut > 0 ? "0" : "BI"; b.R(220e3, 37, 16, 1, "c1", bn); b.R(220e3, 37, 24, 1, "c2", bn); if (rkOut <= 0) { b.V(-std::abs(bias), 10e3, 33, 21, "BI"); b.C(10e-6, 40, 21, 1, "BI", "0"); }
    b.R(5.6e3 / perSide, 40, 14, 0, "c1", "pg1"); b.R(5.6e3 / perSide, 40, 30, 0, "c2", "pg2"); const std::string kn = rkOut > 0 ? "KO" : "0"; std::map<std::string, double> cnt { { "count", (double) perSide } };
    b.put(Kind::Pentode, "", tube, 46, 14, 0, { "o1", "s1", "pg1", kn }, cnt); b.put(Kind::Pentode, "", tube, 46, 30, 0, { "o2", "s2", "pg2", kn }, cnt); b.R(1000.0 / perSide, 54, 14, 3, "s1", "SC"); b.R(1000.0 / perSide, 54, 30, 3, "s2", "SC");
    if (rkOut > 0) { b.R(rkOut, 48, 35, 1, "KO", "0"); b.C(250e-6, 52, 35, 1, "KO", "0"); }
    b.put(Kind::OutputTransformer, "", "", 58, 18, 0, { "o1", "HT", "o2", "sp", "0" }, { { "zp", raa }, { "zs", zs }, { "satp", watts }, { "satf", 45 } });
    b.put(Kind::Speaker, "Speaker", "", 68, 18, 0, { "sp", "0" }, { { "z", zs } });
    if (nfb > 0) { b.R(nfb, 58, 40, 2, "sp", "N"); if (pres > 0) { b.pot("Presence", pres, .5, "Linear", 24, 44, 3, "0", "pw", "N"); b.C(100e-9, 28, 42, 0, "pw", "0"); } else b.R(47, 24, 40, 1, "N", "0"); }
    b.out(72, 14, "sp", std::sqrt(watts * zs) * 1.6); return b.done();
}
Circuit plexi50() { return pushPull("British 50 W power amp (2x EL34)", "Fixed-bias class AB push-pull in the style of the 50 W Marshall output stage: 12AX7 long-tailed pair, global feedback with presence, reactive speaker load, supply sag from the source resistance and filter caps.", "12AX7", "EL34", 1, 450, 40, 10e3, 470, 82e3, 100e3, 22e-9, 3400, 16, 50, 100e3, 5e3, 0, false, 10e3); }
Circuit rect100() { return pushPull("American 100 W power amp (4x 6L6)", "Four 6L6 tubes, fixed bias, light feedback: the big, tight American high-gain output stage.", "12AX7", "6L6", 2, 460, 44, 10e3, 470, 82e3, 100e3, 22e-9, 1900, 8, 100, 47e3, 5e3, 0, false, 10e3); }
Circuit deluxe22() { return pushPull("American 22 W power amp (2x 6V6)", "Fixed-bias 6V6 pair with a 12AT7 phase inverter and 820/47 ohm feedback, in the style of the blackface Fender Deluxe.", "12AT7", "6V6", 1, 415, 37, 22e3, 470, 82e3, 100e3, 100e-9, 6600, 8, 22, 820, 0, 0, false, 10e3); }
Circuit ac30() { return pushPull("British class A-style power amp (4x EL84)", "Cathode-biased EL84 quartet with no global feedback and a cut control, in the style of the Vox AC30.", "12AX7", "EL84", 2, 315, 0, 47e3, 1.2e3, 100e3, 100e3, 100e-9, 4000, 16, 30, 0, 0, 62, true, 22e3); }

Circuit champ(bool mains) {
    B b(mains ? "Single-ended 5 W amp with 5Y3 mains supply" : "Single-ended 5 W amp (6V6)", mains ? "The complete single-ended amp including power transformer, 5Y3 rectifier and filter chain: ripple, sag and hum are all produced by the circuit. Takes a few seconds to rebuild after each edit." : "Complete single-ended class A amp in the style of the tweed Fender Champ 5F1. The unbalanced plate current magnetises the output transformer core.");
    if (mains) { b.put(Kind::AcSource, "Mains", "", 0, 2, 1, { "m1", "0" }, { { "value", 120 }, { "freq", 60 }, { "rs", 0.5 } }); b.put(Kind::PowerTransformer, "", "", 6, 4, 0, { "m1", "0", "r1", "0", "r2" }, { { "vp", 120 }, { "vs", 640 }, { "rsec", 300 } }); b.D("5Y3GT rectifier", 13, 1, 0, "r1", "HT"); b.D("5Y3GT rectifier", 13, 7, 0, "r2", "HT"); }
    else b.V(345, 500, 14, 2, "HT");
    b.C(16e-6, 20, 2, 1, "HT", "0"); b.R(10e3, 23, 2, 0, "HT", "SC"); b.C(8e-6, 29, 2, 1, "SC", "0"); b.R(22e3, 32, 2, 0, "SC", "B1"); b.C(8e-6, 38, 2, 1, "B1", "0");
    b.in(0, 20, "in"); b.R(1e6, 2, 20, 1, "in", "0"); b.R(34e3, 4, 20, 0, "in", "g1"); b.stage("12AX7", 10, "g1", "p1", "k1", "B1", 100e3, 1.5e3, 25e-6);
    b.C(22e-9, 14, 18, 0, "p1", "v1"); b.pot("Volume", 1e6, .55, "Audio", 20, 24, 3, "0", "v2", "v1"); b.stage("12AX7", 26, "v2", "p2", "k2", "B1", 100e3, 1.5e3, 0);
    b.C(22e-9, 32, 18, 0, "p2", "g3"); b.R(220e3, 38, 22, 1, "g3", "0"); b.put(Kind::Pentode, "", "6V6", 42, 20, 0, { "o1", "SC", "g3", "k3" }); b.R(470, 44, 24, 1, "k3", "0"); b.C(25e-6, 48, 24, 1, "k3", "0");
    b.put(Kind::OutputTransformer, "", "", 52, 16, 0, { "o1", "", "HT", "sp", "0" }, { { "zp", 7000 }, { "zs", 4 }, { "lp", 12 }, { "rp", 300 }, { "rsec", 0.3 }, { "satp", 8 }, { "satf", 80 }, { "leak", 0.03 } });
    b.R(22e3, 48, 34, 2, "sp", "k2"); b.put(Kind::Speaker, "Speaker", "", 62, 16, 0, { "sp", "0" }, { { "z", 4 } }); b.out(66, 14, "sp", 9); return b.done();
}
Circuit screamer() {
    B b("Green overdrive (808-style)", "Tube Screamer-style overdrive: input buffer, clipping diodes inside the op-amp feedback loop, active tone control, output buffer.");
    b.V(9, 1, 2, 4, "9V"); b.R(10e3, 5, 4, 1, "9V", "VB"); b.R(10e3, 5, 10, 1, "VB", "0"); b.C(47e-6, 11, 10, 1, "VB", "0");
    b.in(0, 20, "in"); b.C(22e-9, 2, 20, 0, "in", "b1"); b.R(510e3, 8, 15, 1, "VB", "b1"); b.Q("2SC1815", 10, 20, "9V", "b1", "e1"); b.R(10e3, 12, 24, 1, "e1", "0"); b.C(1e-6, 14, 22, 0, "e1", "p1"); b.R(10e3, 19, 16, 1, "VB", "p1");
    b.op("JRC4558", 24, 21, "p1", "n1", "o1", "9V"); b.R(4.7e3, 22, 26, 1, "n1", "a1"); b.C(47e-9, 22, 31, 1, "a1", "0");
    b.R(51e3, 22, 10, 0, "n1", "a2"); b.pot("Drive", 500e3, .5, "Audio", 27, 10, 0, "a2", "o1", "o1"); b.C(51e-12, 24, 7, 0, "n1", "o1"); b.D("1N914", 24, 4, 0, "n1", "o1"); b.D("1N914", 28, 1, 2, "o1", "n1");
    b.R(1e3, 32, 21, 0, "o1", "t1"); b.C(220e-9, 37, 23, 1, "t1", "0"); b.R(10e3, 39, 15, 1, "VB", "t1"); b.op("JRC4558", 44, 20, "t1", "n2", "o2", "9V"); b.R(1e3, 44, 12, 0, "n2", "o2"); b.pot("Tone", 20e3, .5, "Linear", 40, 28, 0, "t1", "tw", "n2"); b.R(220, 42, 32, 1, "tw", "t2"); b.C(220e-9, 42, 37, 1, "t2", "0");
    b.R(1e3, 50, 20, 0, "o2", "l0"); b.C(1e-6, 55, 20, 0, "l0", "l1"); b.pot("Level", 100e3, .6, "Audio", 60, 26, 3, "0", "l2", "l1"); b.C(100e-9, 64, 20, 0, "l2", "b2"); b.R(510e3, 70, 14, 1, "VB", "b2"); b.Q("2SC1815", 72, 20, "9V", "b2", "e2"); b.R(10e3, 74, 24, 1, "e2", "0"); b.C(10e-6, 76, 22, 0, "e2", "o"); b.R(10e3, 82, 24, 1, "o", "0"); b.out(84, 22, "o", 1); return b.done();
}
Circuit rat() {
    B b("Black distortion (RAT-style)", "LM308 at very high gain, limited by its own slow slew rate, into hard-clipping diodes, a passive filter and a JFET follower.");
    b.V(9, 47, 2, 4, "9V"); b.R(100e3, 5, 4, 1, "9V", "VB"); b.R(100e3, 5, 10, 1, "VB", "0"); b.C(1e-6, 11, 10, 1, "VB", "0"); b.in(0, 20, "in"); b.C(22e-9, 2, 20, 0, "in", "a"); b.R(1e6, 8, 15, 1, "VB", "a"); b.R(1e3, 10, 20, 0, "a", "p"); b.C(1e-9, 15, 22, 1, "p", "0");
    b.op("LM308 (30 pF)", 20, 19, "p", "n", "o", "9V"); b.R(47, 17, 28, 1, "n", "a1"); b.C(2.2e-6, 17, 33, 1, "a1", "0"); b.R(560, 21, 28, 1, "n", "a2"); b.C(4.7e-6, 21, 33, 1, "a2", "0"); b.pot("Distortion", 100e3, .6, "Audio", 20, 11, 0, "n", "o", "o"); b.C(100e-12, 20, 8, 0, "n", "o");
    b.C(4.7e-6, 26, 19, 0, "o", "c1"); b.R(1e3, 31, 19, 0, "c1", "d"); b.D("1N914", 37, 21, 1, "d", "0"); b.put(Kind::Diode, "", "1N914", 40, 25, 3, { "0", "d" }); b.pot("Filter", 100e3, .3, "Audio", 42, 19, 0, "d", "f1", "f1"); b.R(1.5e3, 48, 19, 0, "f1", "f2"); b.C(3.3e-9, 53, 21, 1, "f2", "0");
    b.C(22e-9, 54, 19, 0, "f2", "gg"); b.R(1e6, 59, 13, 1, "VB", "gg"); b.put(Kind::Jfet, "", "2N5458", 61, 19, 0, { "9V", "gg", "s" }); b.R(10e3, 63, 23, 1, "s", "0"); b.C(1e-6, 65, 21, 0, "s", "v"); b.pot("Volume", 100e3, .6, "Audio", 71, 26, 3, "0", "out", "v"); b.out(76, 24, "out", 1); return b.done();
}
Circuit fuzz() {
    B b("Two-transistor fuzz (Fuzz Face-style)", "Direct-coupled feedback pair. Its low input impedance loads the guitar, so the source resistance of the input matters. Try AC127 germanium transistors.");
    b.V(9, 5, 2, 4, "9V"); b.in(0, 20, "in"); b.C(2.2e-6, 3, 20, 0, "in", "b1"); b.Q("BC108", 12, 20, "c1", "b1", "0"); b.R(33e3, 14, 8, 1, "9V", "c1"); b.Q("BC108", 22, 18, "c2", "c1", "e2"); b.R(330, 24, 4, 1, "9V", "j"); b.R(8.2e3, 24, 10, 1, "j", "c2");
    b.R(100e3, 14, 28, 0, "b1", "e2"); b.pot("Fuzz", 1e3, .9, "Linear", 24, 32, 3, "0", "fw", "e2"); b.C(22e-6, 29, 30, 1, "fw", "0"); b.C(10e-9, 28, 9, 0, "j", "v"); b.pot("Volume", 500e3, .7, "Audio", 36, 16, 3, "0", "out", "v"); b.out(42, 14, "out", 0.5); return b.done();
}
Circuit muff() {
    B b("Four-transistor sustain fuzz (Big Muff-style)", "Two cascaded clipping stages with diodes in the collector feedback path, the classic mid-scooped tone network and a recovery stage.");
    b.V(9, 10, 2, 2, "9V"); b.in(0, 20, "in"); b.C(100e-9, 2, 20, 0, "in", "a"); b.R(33e3, 7, 20, 0, "a", "b1");
    auto st = [&](int x, const std::string& n, double re, bool clip) { const std::string bb = "b" + n, cc = "c" + n, e = "e" + n; b.Q("2N5088", x, 20, cc, bb, e); b.R(12e3, x + 2, 8, 1, "9V", cc); b.R(re, x + 2, 24, 1, e, "0"); b.R(100e3, x - 1, 24, 1, bb, "0"); b.R(470e3, x - 2, 15, 0, bb, cc); b.C(470e-12, x - 2, 12, 0, bb, cc);
        if (clip) { b.C(100e-9, x - 6, 9, 0, bb, "d" + n); b.D("1N914", x - 2, 9, 0, "d" + n, cc); b.D("1N914", x + 2, 6, 2, cc, "d" + n); } };
    st(14, "1", 100, false); b.C(1e-6, 18, 18, 0, "c1", "s1"); b.pot("Sustain", 100e3, .7, "Linear", 24, 26, 3, "0", "s2", "s1"); b.C(100e-9, 27, 20, 0, "s2", "s3"); b.R(10e3, 32, 20, 0, "s3", "b2"); st(40, "2", 150, true); b.C(100e-9, 44, 18, 0, "c2", "s4"); b.R(10e3, 49, 18, 0, "s4", "b3"); st(58, "3", 150, true);
    b.R(39e3, 62, 18, 0, "c3", "t1"); b.C(10e-9, 67, 20, 1, "t1", "0"); b.C(3.9e-9, 62, 12, 0, "c3", "t3"); b.R(22e3, 74, 12, 1, "t3", "0"); b.pot("Tone", 100e3, .5, "Linear", 70, 21, 3, "t1", "tw", "t3"); b.C(100e-9, 76, 20, 0, "tw", "b4"); b.R(430e3, 81, 8, 1, "9V", "b4"); b.R(100e3, 81, 24, 1, "b4", "0"); b.Q("2N5088", 84, 20, "c4", "b4", "e4"); b.R(10e3, 86, 8, 1, "9V", "c4"); b.R(2.7e3, 86, 24, 1, "e4", "0"); b.C(100e-9, 88, 18, 0, "c4", "v"); b.pot("Volume", 100e3, .6, "Audio", 94, 24, 3, "0", "out", "v"); b.out(100, 22, "out", 1); return b.done();
}
Circuit ranger() {
    B b("Germanium treble booster (Rangemaster-style)", "One PNP germanium transistor on a -9 V supply. The 5 nF input capacitor against a low input impedance does the treble shaping.");
    b.V(-9, 5, 2, 4, "-9V"); b.C(47e-6, 6, 4, 1, "-9V", "0"); b.in(0, 20, "in"); b.C(5e-9, 3, 20, 0, "in", "b"); b.R(470e3, 9, 10, 1, "-9V", "b"); b.R(68e3, 9, 22, 1, "b", "0"); b.Q("OC44 (PNP germanium)", 12, 20, "c", "b", "e"); b.R(3.9e3, 14, 24, 1, "e", "0"); b.C(47e-6, 18, 24, 1, "e", "0"); b.pot("Boost", 10e3, .8, "Linear", 14, 14, 3, "-9V", "w", "c"); b.C(10e-9, 20, 12, 0, "w", "out"); b.R(1e6, 26, 14, 1, "out", "0"); b.out(28, 12, "out", 1); return b.done();
}
Circuit distPlus() {
    B b("Yellow distortion (MXR-style)", "LM741 gain stage into germanium diodes to ground, in the style of the MXR Distortion+.");
    b.V(9, 1, 2, 4, "9V"); b.R(1e6, 5, 4, 1, "9V", "VB"); b.R(1e6, 5, 10, 1, "VB", "0"); b.C(1e-6, 11, 10, 1, "VB", "0"); b.in(0, 20, "in"); b.C(10e-9, 2, 20, 0, "in", "a"); b.R(10e3, 7, 20, 0, "a", "p"); b.R(1e6, 13, 14, 1, "VB", "p"); b.op("LM741", 18, 19, "p", "n", "o", "9V"); b.R(1e6, 18, 11, 0, "n", "o");
    b.C(47e-9, 16, 24, 1, "n", "a1"); b.R(4.7e3, 16, 29, 1, "a1", "a2"); b.pot("Distortion", 500e3, .7, "Reverse audio", 18, 40, 3, "0", "0", "a2"); b.C(1e-6, 24, 19, 0, "o", "c1"); b.R(10e3, 29, 19, 0, "c1", "d"); b.D("1N270 germanium", 35, 21, 1, "d", "0"); b.put(Kind::Diode, "", "1N270 germanium", 38, 25, 3, { "0", "d" }); b.C(1e-9, 41, 21, 1, "d", "0"); b.pot("Output", 10e3, .8, "Audio", 45, 25, 3, "0", "out", "d"); b.out(50, 23, "out", 0.5); return b.done();
}
Circuit mosBoost() {
    B b("MOSFET clean boost", "A single 2N7000 with adjustable source degeneration. High input impedance and a soft, asymmetric overload.");
    b.V(9, 1, 2, 4, "9V"); b.C(100e-6, 6, 4, 1, "9V", "0"); b.in(0, 20, "in"); b.C(10e-9, 3, 20, 0, "in", "g"); b.R(10e6, 9, 14, 0, "g", "d"); b.R(10e6, 9, 22, 1, "g", "0"); b.put(Kind::Mosfet, "", "2N7000", 14, 20, 0, { "d", "g", "s" }); b.R(4.7e3, 16, 8, 1, "9V", "d"); b.R(220, 16, 24, 1, "s", "s2"); b.pot("Gain", 5e3, .8, "Reverse audio", 16, 35, 3, "0", "0", "s2"); b.C(10e-6, 20, 18, 0, "d", "v"); b.pot("Volume", 100e3, .7, "Audio", 26, 24, 3, "0", "out", "v"); b.out(32, 22, "out", 2); return b.done();
}
// ---------------------------------------------------------------- pedals with labelled supply nets
struct Pedal : B {
    Pedal(const char* n, const char* notes, bool half = true) : B(n, notes) {
        labels = { "9V", "VB" }; V(9, 1, 2, 5, "9V");
        if (half) { R(10e3, 8, 2, 1, "9V", "VB"); R(10e3, 14, 2, 1, "VB", "0"); C(100e-6, 18, 2, 1, "VB", "0"); }
    }
    void amp(const char* m, int x, int y, const std::string& p, const std::string& n, const std::string& o) { op(m, x, y, p, n, o, "9V"); }
    // AC-coupled unity-gain input buffer: "in" to net o
    void buffer(const char* m, const std::string& o) { in(0, 20, "in"); C(100e-9, 2, 20, 0, "in", "bi"); R(1e6, 7, 21, 1, "bi", "VB"); amp(m, 10, 19, "bi", o, o); }
    // Two-pole Sallen-Key low-pass, Butterworth
    void lowpass(int x, const std::string& a, const std::string& o, double hz) { const double r = 10e3; auto two = [](double v) { const double m = std::pow(10, std::floor(std::log10(v)) - 1); return std::round(v / m) * m; }; const double c1 = two(1 / (2 * 3.14159265 * hz * r) * .7071); const std::string p = o + "p", q = o + "q"; R(r, x, 20, 0, a, p); R(r, x + 5, 20, 0, p, q); C(c1, x + 9, 22, 1, q, "VB"); C(2 * c1, x + 6, 12, 0, p, o); amp("TL072", x + 11, 19, q, o, o); }
    // Relaxation LFO: triangle on net t around VB. swing = share of the op-amp swing used
    void lfo(int x, int y, const std::string& t, const char* knob, double cap, double rmin, double rpot, double pos, double rlow) { const std::string o = t + "o", q = t + "q", w = t + "w"; C(cap, x, y + 1, 1, t, "0"); amp("TL072", x + 3, y, q, t, o); R(120e3, x + 3, y + 7, 0, q, o); R(rlow, x + 1, y + 8, 1, q, "VB"); pot(knob, rpot, pos, "Reverse audio", x + 2, y - 7, 0, "", t, w); R(rmin, x + 7, y - 5, 0, w, o); }
    void level(int x, const std::string& a, double ref, double r = 100e3, const char* n = "Level", double pos = .7) { C(1e-6, x, 19, 0, a, "lv"); pot(n, r, pos, "Audio", x + 6, 25, 3, "0", "out", "lv"); out(x + 11, 23, "out", ref); }
};
Circuit klon() {
    Pedal b("Transparent overdrive (Klon-style)", "Hard-clipping germanium diodes on one path, clean signal mixed back in on the other, then an active treble shelf on an 18 V supply. A simplified Klon Centaur: the original's ganged gain pot is split here into Gain and Clean.");
    b.labels.push_back("18V"); b.V(18, 10, 2, 9, "18V");
    b.buffer("TL072", "a"); b.C(100e-9, 16, 19, 0, "a", "c"); b.R(470e3, 21, 21, 1, "c", "VB"); b.amp("TL072", 24, 20, "c", "n", "o"); b.R(422e3, 24, 12, 0, "n", "o"); b.C(47e-12, 24, 9, 0, "n", "o"); b.R(2e3, 23, 25, 1, "n", "g1"); b.C(82e-9, 23, 30, 1, "g1", "g2"); b.pot("Gain", 100e3, .5, "Reverse audio", 23, 39, 3, "", "VB", "g2");
    b.C(1e-6, 30, 20, 0, "o", "d0"); b.R(1e3, 35, 20, 0, "d0", "d"); b.D("1N34A germanium", 41, 22, 1, "d", "VB"); b.put(Kind::Diode, "", "1N34A germanium", 44, 26, 3, { "VB", "d" }); b.C(1e-6, 46, 20, 0, "d", "e"); b.R(15e3, 51, 20, 0, "e", "s");
    b.C(68e-9, 16, 34, 0, "a", "k1"); b.pot("Clean", 100e3, .5, "Reverse audio", 34, 34, 0, "", "k2", "k1"); b.R(22e3, 45, 34, 0, "k2", "s");
    b.op("TL072", 58, 21, "VB", "s", "m", "18V"); b.R(47e3, 58, 14, 0, "s", "m"); b.C(820e-12, 58, 11, 0, "s", "m");
    b.R(100e3, 64, 21, 0, "m", "t"); b.C(3.9e-9, 64, 26, 0, "m", "t1"); b.pot("Treble", 50e3, .45, "Reverse audio", 69, 28, 0, "", "t", "t1"); b.op("TL072", 74, 22, "VB", "t", "q", "18V"); b.R(100e3, 74, 14, 0, "t", "q"); b.C(100e-12, 74, 11, 0, "t", "q"); b.R(560, 79, 22, 0, "q", "q1"); b.level(84, "q1", 1.5, 10e3); return b.done();
}
Circuit bluesbreaker() {
    Pedal b("Low-gain blues drive (Bluesbreaker-style)", "Two op-amp stages with diode pairs and a series resistor in the second feedback loop, so the clipping stays soft and follows the pick. In the style of the Marshall Bluesbreaker.");
    b.in(0, 20, "in"); b.C(10e-9, 2, 20, 0, "in", "a"); b.R(1e6, 7, 21, 1, "a", "VB"); b.amp("TL072", 11, 19, "a", "n", "o"); b.pot("Drive", 100e3, .6, "Audio", 11, 11, 0, "n", "o", "o"); b.R(3.3e3, 9, 25, 1, "n", "g"); b.C(100e-9, 9, 30, 1, "g", "VB"); b.R(10e3, 18, 19, 0, "o", "m");
    b.amp("TL072", 25, 20, "VB", "m", "p"); b.R(220e3, 25, 13, 0, "m", "p"); b.C(47e-12, 25, 10, 0, "m", "p"); b.R(6.8e3, 23, 6, 0, "m", "x"); b.D("1N914", 28, 6, 0, "x", "y"); b.D("1N914", 33, 6, 0, "y", "p"); b.D("1N914", 32, 2, 2, "z", "x"); b.D("1N914", 37, 2, 2, "p", "z");
    b.R(1e3, 40, 20, 0, "p", "t"); b.pot("Tone", 25e3, .6, "Reverse audio", 46, 27, 3, "", "t2", "t"); b.C(47e-9, 50, 27, 1, "t2", "VB"); b.level(54, "t", 1.2); return b.done();
}
Circuit ds1() {
    Pedal b("Orange distortion (DS-1-style)", "Transistor booster into an op-amp gain stage and hard-clipping silicon diodes, with the blended low-pass and high-pass tone control. In the style of the Boss DS-1.");
    b.in(-22, 20, "in"); b.C(47e-9, -20, 20, 0, "in", "b0"); b.R(470e3, -15, 14, 1, "VB", "b0"); b.Q("2N5088", -13, 20, "9V", "b0", "e0"); b.R(10e3, -11, 24, 1, "e0", "0"); b.C(47e-9, -8, 22, 0, "e0", "bs"); b.R(10e3, -2, 20, 0, "bs", "b"); b.R(470e3, 8, 13, 0, "b", "c"); b.R(100e3, 7, 22, 1, "b", "0"); b.Q("2N5088", 12, 20, "c", "b", "e"); b.R(10e3, 14, 8, 1, "9V", "c"); b.R(22, 14, 24, 1, "e", "0"); b.C(250e-12, 8, 10, 0, "b", "c");
    b.C(68e-9, 18, 18, 0, "c", "p"); b.R(100e3, 23, 20, 1, "p", "VB"); b.amp("JRC4558", 27, 17, "p", "n", "o"); b.pot("Distortion", 100e3, .5, "Audio", 27, 9, 0, "n", "o", "o"); b.C(100e-12, 27, 6, 0, "n", "o"); b.R(4.7e3, 25, 24, 1, "n", "g"); b.C(470e-9, 25, 29, 1, "g", "VB");
    b.C(470e-9, 33, 17, 0, "o", "d0"); b.R(2.2e3, 38, 17, 0, "d0", "d"); b.D("1N4148", 44, 19, 1, "d", "0"); b.put(Kind::Diode, "", "1N4148", 47, 23, 3, { "0", "d" }); b.C(10e-9, 50, 19, 1, "d", "0");
    b.R(6.8e3, 53, 17, 0, "d", "l"); b.C(100e-9, 58, 19, 1, "l", "0"); b.C(22e-9, 53, 11, 0, "d", "h"); b.R(6.8e3, 64, 5, 1, "h", "0"); b.pot("Tone", 20e3, .5, "Linear", 62, 19, 3, "l", "w", "h"); b.level(67, "w", .5); return b.done();
}
Circuit dyna() {
    Pedal b("Studio compressor (Dyna Comp-style)", "A CA3080 transconductance amp sets the gain. A phase splitter and two transistors rectify the output and discharge a capacitor, which starves the amp's bias current on loud notes. In the style of the MXR Dyna Comp.");
    b.in(0, 20, "in"); b.C(100e-9, 2, 20, 0, "in", "b"); b.R(470e3, 7, 14, 1, "VB", "b"); b.Q("2N3904", 9, 20, "9V", "b", "e"); b.R(10e3, 11, 24, 1, "e", "0"); b.C(100e-9, 13, 22, 0, "e", "x"); b.R(6.8e3, 18, 22, 0, "x", "ip"); b.R(1e3, 23, 24, 1, "ip", "VB"); b.R(1e3, 24, 15, 1, "VB", "im");
    b.put(Kind::Ota, "", "CA3080", 28, 20, 0, { "ip", "im", "ot", "ib", "0" }); b.R(470e3, 34, 14, 1, "VB", "ot"); b.C(100e-12, 37, 14, 1, "VB", "ot"); b.Q("2N3904", 40, 20, "9V", "ot", "f"); b.R(10e3, 42, 24, 1, "f", "0");
    b.C(1e-6, 46, 26, 0, "f", "s0"); b.R(1e6, 51, 20, 1, "9V", "s0"); b.R(330e3, 51, 28, 1, "s0", "0"); b.Q("2N3904", 53, 26, "sc", "s0", "se"); b.R(10e3, 55, 16, 1, "9V", "sc"); b.R(10e3, 55, 30, 1, "se", "0"); b.C(10e-9, 58, 24, 0, "sc", "r1"); b.C(10e-9, 58, 34, 0, "se", "r2"); b.R(1e6, 63, 26, 1, "r1", "0"); b.R(1e6, 63, 36, 1, "r2", "0");
    b.Q("2N3904", 66, 24, "cv", "r1", "0"); b.Q("2N3904", 66, 34, "cv", "r2", "0"); b.R(150e3, 72, 14, 1, "9V", "cv"); b.C(10e-6, 72, 24, 1, "cv", "0"); b.Q("2N3904", 76, 20, "9V", "cv", "cf"); b.pot("Sensitivity", 500e3, .5, "Reverse audio", 80, 40, 2, "sg", "cf", ""); b.R(27e3, 74, 44, 2, "sg", "ib"); b.level(82, "f", 1, 50e3, "Level", 1); return b.done();
}
Circuit eq5() {
    Pedal b("Five-band graphic EQ", "Each slider connects a tuned circuit to the input or the feedback side of one op-amp, for about 12 dB of boost or cut. The inductors are op-amp gyrators, as in most graphic EQ pedals.");
    b.buffer("TL072", "a"); b.R(3.3e3, 17, 22, 0, "a", "p"); b.amp("TL072", 24, 21, "p", "n", "o"); b.R(3.3e3, 24, 14, 0, "n", "o");
    const struct { const char* n; double cs, cg; } band[] = { { "100 Hz", 1e-6, 33e-9 }, { "250 Hz", 390e-9, 12e-9 }, { "630 Hz", 150e-9, 5.1e-9 }, { "1.6 kHz", 56e-9, 2.2e-9 }, { "4 kHz", 22e-9, 820e-12 } };
    for (int k = 0; k < 5; ++k) { const int x = 6 + 15 * k; const std::string t = std::to_string(k); b.pot(band[k].n, 50e3, k == 1 ? .4 : k == 3 ? .65 : .5, "Linear", x, 32, 0, "p", "w" + t, "n"); b.C(band[k].cs, x + 2, 36, 1, "w" + t, "l" + t); b.R(820, x + 3, 41, 0, "l" + t, "o" + t); b.C(band[k].cg, x + 2, 43, 1, "l" + t, "g" + t); b.R(100e3, x + 2, 50, 1, "g" + t, "VB"); b.amp("TL072", x + 5, 47, "g" + t, "o" + t, "o" + t); }
    b.level(34, "o", 1, 100e3, "Level", 1); return b.done();
}
Circuit wah() {
    Pedal b("Inductor wah (Cry Baby-style)", "A 500 mH inductor and a capacitor whose effective size is multiplied by the pedal position. Automate the Wah control or map it to an expression pedal. In the style of the Dunlop Cry Baby.", false);
    b.in(0, 20, "in"); b.R(68e3, 2, 20, 0, "in", "i1"); b.C(10e-9, 7, 20, 0, "i1", "b"); b.Q("2N5088", 14, 20, "c", "b", "e"); b.R(22e3, 16, 8, 1, "9V", "c"); b.R(390, 16, 24, 1, "e", "0"); b.R(1.5e3, 12, 26, 1, "b", "l"); b.put(Kind::Inductor, "", "", 12, 32, 1, { "l", "n" }, { { "value", .5 }, { "dcr", 25 } }); b.R(33e3, 8, 32, 1, "l", "n");
    b.R(470e3, 20, 34, 1, "c", "n"); b.R(82e3, 5, 38, 1, "n", "0"); b.C(4.7e-6, 12, 38, 1, "n", "0"); b.C(220e-9, 22, 18, 0, "c", "t"); b.pot("Wah", 100e3, .5, "Linear", 28, 24, 3, "t", "w", "0"); b.C(220e-9, 32, 22, 0, "w", "b2"); b.R(470e3, 37, 14, 1, "c", "b2"); b.Q("2N5088", 40, 22, "9V", "b2", "e2"); b.R(10e3, 42, 26, 1, "e2", "0"); b.C(10e-9, 30, 33, 2, "e2", "l"); b.level(46, "t", .6, 100e3, "Level", 1); return b.done();
}
Circuit phaser() {
    Pedal b("Four-stage phaser (Phase 90-style)", "Four all-pass stages whose resistors are matched JFETs, swept together by an op-amp LFO. The Bias trim centres the sweep; readjust it if you swap the JFETs. In the style of the MXR Phase 90.");
    b.buffer("TL072", "s0"); for (int k = 0; k < 4; ++k) { const int x = 18 + 17 * k; const std::string a = "s" + std::to_string(k), o = "s" + std::to_string(k + 1), n = "n" + std::to_string(k), p = "p" + std::to_string(k); b.R(10e3, x, 18, 0, a, n); b.C(47e-9, x, 22, 0, a, p); b.R(24e3, x + 4, 24, 1, p, "VB"); b.put(Kind::Jfet, "", "2N5952", x + 6, 26, 0, { p, "gt", "VB" }); b.amp("TL072", x + 9, 19, p, n, o); b.R(10e3, x + 8, 12, 0, n, o); }
    b.R(100e3, 88, 19, 0, "s4", "m"); b.R(100e3, 88, 6, 0, "s0", "m"); b.amp("TL072", 95, 20, "VB", "m", "o"); b.R(100e3, 95, 13, 0, "m", "o"); b.lfo(10, 42, "tri", "Rate", 10e-6, 22e3, 500e3, .35, 22e3);
    b.R(1e6, 26, 36, 0, "tri", "gt"); b.pot("Bias trim", 2e6, .5, "Linear", 34, 42, 3, "0", "gt", ""); b.level(101, "o", 1, 100e3, "Level", 1); return b.done();
}
Circuit chorus() {
    Pedal b("Analog chorus (CE-2-style)", "An MN3007 bucket-brigade line around 5 ms, its clock swept by a triangle LFO, mixed with the dry signal. Turn Blend fully up for pitch vibrato. In the style of the Boss CE-2.");
    b.buffer("TL072", "a"); b.lowpass(16, "a", "f", 9000); b.put(Kind::Bbd, "", "MN3007 (1024 stages)", 34, 20, 0, { "f", "bo", "cv" }, { { "clk", 100e3 }, { "vref", 4.5 }, { "sens", .55 } }); b.lowpass(43, "bo", "w", 8000);
    b.pot("Blend", 50e3, .5, "Linear", 62, 17, 0, "a", "m", "w"); b.R(1e6, 66, 23, 1, "m", "VB"); b.amp("TL072", 69, 20, "m", "o", "o"); b.lfo(8, 38, "tri", "Rate", 4.7e-6, 15e3, 500e3, .45, 39e3); b.amp("TL072", 24, 34, "tri", "tb", "tb"); b.pot("Depth", 100e3, .5, "Linear", 33, 38, 3, "VB", "cv", "tb"); b.level(75, "o", 1, 100e3, "Level", 1); return b.done();
}
Circuit flanger() {
    Pedal b("Analog flanger", "A bucket-brigade line swept between about 0.5 and 10 ms, with regeneration from the output back to the input. Regeneration near the top rings at the comb frequencies.");
    b.buffer("TL072", "a"); b.R(22e3, 17, 20, 0, "a", "x"); b.amp("TL072", 24, 21, "VB", "x", "s"); b.R(22e3, 24, 14, 0, "x", "s"); b.lowpass(31, "s", "f", 12000); b.put(Kind::Bbd, "", "MN3007 (1024 stages)", 49, 20, 0, { "f", "bo", "cv" }, { { "clk", 230e3 }, { "vref", 4.5 }, { "sens", 1.3 } }); b.lowpass(58, "bo", "w", 11000);
    b.pot("Regeneration", 50e3, .55, "Linear", 60, 34, 3, "VB", "rg", "w"); b.R(27e3, 40, 32, 2, "rg", "x"); b.R(22e3, 76, 19, 0, "w", "m"); b.R(22e3, 76, 8, 0, "s", "m"); b.amp("TL072", 83, 20, "VB", "m", "o"); b.R(22e3, 83, 13, 0, "m", "o");
    b.lfo(8, 40, "tri", "Rate", 10e-6, 22e3, 1e6, .35, 68e3); b.amp("TL072", 24, 36, "tri", "tb", "tb"); b.pot("Depth", 100e3, .8, "Linear", 33, 40, 3, "VB", "dw", "tb"); b.R(47e3, 40, 42, 0, "dw", "cv"); b.pot("Manual", 100e3, .5, "Linear", 40, 54, 3, "0", "mv", "9V"); b.R(100e3, 45, 48, 0, "mv", "cv"); b.level(89, "o", 1, 100e3, "Level", 1); return b.done();
}
Circuit tremolo() {
    Pedal b("Optical tremolo", "A lamp-and-photocell tremolo: the LFO drives an LED, the photocell pulls the signal down as it brightens. The cell's slow fade gives the pulse its shape.");
    b.buffer("TL072", "a"); b.R(10e3, 17, 20, 0, "a", "x"); b.pot("Depth", 50e3, .75, "Reverse audio", 25, 28, 3, "", "dx", "x"); b.put(Kind::Opto, "", "Fast vactrol", 24, 36, 2, { "la", "0", "VB", "dx" }); b.amp("TL072", 31, 19, "x", "n", "o"); b.R(22e3, 31, 12, 0, "n", "o"); b.R(22e3, 29, 23, 1, "n", "VB");
    b.lfo(34, 42, "tri", "Rate", 680e-9, 33e3, 500e3, .5, 240e3); b.amp("TL072", 50, 38, "tri", "tb", "tb"); b.R(1e3, 56, 46, 1, "tb", "ld"); b.D("1N914", 56, 52, 2, "ld", "lc"); b.D("1N914", 50, 52, 2, "lc", "lf"); b.D("1N914", 44, 52, 2, "lf", "la"); b.level(37, "o", 1, 100e3, "Level", 1); return b.done();
}
Circuit echo() {
    Pedal b("Digital echo (PT2399)", "The chip behind most do-it-yourself delay pedals. A single resistor on its timing pin sets the delay from about 40 ms to 600 ms. The filters around it keep the repeats dark and the clock out.");
    b.buffer("TL072", "a"); b.R(22e3, 17, 20, 0, "a", "x"); b.amp("TL072", 24, 21, "VB", "x", "s"); b.R(22e3, 24, 14, 0, "x", "s"); b.C(1e-9, 24, 11, 0, "x", "s"); b.lowpass(31, "s", "f", 5000); b.put(Kind::EchoChip, "", "PT2399", 49, 20, 0, { "f", "eo", "tm" }); b.R(1e3, 52, 24, 1, "tm", "t2"); b.pot("Time", 50e3, .55, "Linear", 52, 33, 3, "0", "t2", ""); b.lowpass(58, "eo", "w", 4000);
    b.pot("Repeats", 50e3, .45, "Linear", 72, 34, 3, "VB", "rg", "w"); b.R(24e3, 40, 32, 2, "rg", "x"); b.pot("Mix", 50e3, .5, "Linear", 77, 30, 3, "VB", "mw", "w"); b.R(22e3, 80, 19, 0, "mw", "m"); b.R(22e3, 80, 8, 0, "s", "m"); b.amp("TL072", 87, 20, "VB", "m", "o"); b.R(22e3, 87, 13, 0, "m", "o"); b.level(93, "o", 1, 100e3, "Level", 1); return b.done();
}
Circuit bbdDelay() {
    Pedal b("Analog delay (bucket-brigade)", "An MN3005 with 4096 stages, 20 to 300 ms. Long settings slow the clock, so the repeats lose treble and grow grainy exactly as the hardware does. In the style of the Boss DM-2 and Memory Man.");
    b.buffer("TL072", "a"); b.R(22e3, 17, 20, 0, "a", "x"); b.amp("TL072", 24, 21, "VB", "x", "s"); b.R(22e3, 24, 14, 0, "x", "s"); b.lowpass(31, "s", "f", 2800); b.put(Kind::Bbd, "", "MN3005 (4096 stages)", 49, 20, 0, { "f", "bo", "cv" }, { { "clk", 26.5e3 }, { "vref", 4.5 }, { "sens", -.44 } }); b.pot("Time", 100e3, .85, "Linear", 52, 32, 3, "0", "cv", "9V"); b.lowpass(58, "bo", "w", 2800);
    b.pot("Repeats", 50e3, .45, "Linear", 72, 34, 3, "VB", "rg", "w"); b.R(24e3, 40, 32, 2, "rg", "x"); b.pot("Mix", 50e3, .5, "Linear", 77, 30, 3, "VB", "mw", "w"); b.R(22e3, 80, 19, 0, "mw", "m"); b.R(22e3, 80, 8, 0, "s", "m"); b.amp("TL072", 87, 20, "VB", "m", "o"); b.R(22e3, 87, 13, 0, "m", "o"); b.level(93, "o", 1, 100e3, "Level", 1); return b.done();
}
Circuit reverb() {
    Pedal b("Digital reverb (room, plate, hall)", "A reverb DSP chip with its analog dry path, mixer and tone controls. Change the chip's program to Plate, Room or Hall. Sounds best after the preamp or the cabinet.");
    b.labels.push_back("3V3"); b.V(3.3, 10, 24, 5, "3V3"); b.buffer("TL072", "a"); b.R(22e3, 17, 20, 0, "a", "x"); b.amp("TL072", 24, 21, "VB", "x", "s"); b.R(22e3, 24, 14, 0, "x", "s"); b.put(Kind::ReverbChip, "", "Plate program", 32, 21, 0, { "s", "w", "dc", "tn" });
    b.pot("Decay", 50e3, .45, "Linear", 33, 34, 3, "0", "dc", "3V3"); b.pot("Tone", 50e3, .6, "Linear", 41, 34, 3, "0", "tn", "3V3"); b.pot("Mix", 50e3, .4, "Linear", 48, 30, 3, "VB", "mw", "w"); b.R(22e3, 52, 20, 0, "mw", "m"); b.R(22e3, 52, 9, 0, "s", "m"); b.amp("TL072", 59, 21, "VB", "m", "o"); b.R(22e3, 59, 14, 0, "m", "o"); b.level(65, "o", 1, 100e3, "Level", 1); return b.done();
}
Circuit springUnit() {
    B b("Tube spring reverb unit", "A 12AT7 drives the spring tank through a small transformer, a 12AX7 recovers it, and a second 12AX7 mixes it with the dry signal, in the style of the outboard and blackface Fender reverbs. Place it between preamp and power amp.");
    b.labels = { "B+" }; b.V(340, 500, 2, 3, "B+"); b.C(47e-6, 8, 3, 1, "B+", "0"); b.in(0, 20, "in"); b.R(1e6, 3, 22, 1, "in", "0"); b.C(1e-9, 5, 20, 0, "in", "d0"); b.pot("Dwell", 500e3, .55, "Audio", 11, 26, 3, "0", "gd", "d0");
    b.tri("12AT7", 16, 24, "pd", "gd", "kd"); b.tri("12AT7", 24, 24, "pd", "gd", "kd"); b.R(1.5e3, 18, 29, 1, "kd", "0"); b.C(25e-6, 22, 29, 1, "kd", "0");
    b.put(Kind::OutputTransformer, "Driver transformer", "", 30, 14, 0, { "B+", "", "pd", "tk", "0" }, { { "zp", 22e3 }, { "zs", 8 }, { "lp", 18 }, { "leak", .06 }, { "rp", 800 }, { "rsec", .5 }, { "core", 200e3 }, { "satp", 2.5 }, { "satf", 150 } });
    b.put(Kind::SpringTank, "", "Long tank, 3 springs", 38, 18, 0, { "tk", "g2" }); b.R(220e3, 45, 20, 1, "g2", "0"); b.stage("12AX7", 48, "g2", "p2", "k2", "B+", 100e3, 1.5e3, 25e-6); b.C(3.3e-9, 52, 18, 0, "p2", "rv"); b.pot("Reverb", 100e3, .55, "Audio", 58, 24, 3, "0", "rw", "rv"); b.R(220e3, 62, 22, 0, "rw", "g3");
    b.R(3.3e6, 40, 36, 0, "in", "g3"); b.R(220e3, 67, 24, 1, "g3", "0"); b.stage("12AX7", 70, "g3", "p3", "k3", "B+", 100e3, 1.5e3, 25e-6); b.C(47e-9, 74, 18, 0, "p3", "o1"); b.R(120e3, 79, 18, 0, "o1", "out"); b.R(100e3, 84, 20, 1, "out", "0"); b.out(88, 18, "out", 20); return b.done();
}
Circuit octaveUp() {
    Pedal b("Octave-up fuzz (Octavia-style)", "The note and its mirror image pass through two germanium diodes, folding the wave so its pitch doubles. Clearest above the 12th fret with the neck pickup.");
    b.in(0, 20, "in"); b.C(47e-9, 2, 20, 0, "in", "a"); b.R(1e6, 7, 21, 1, "a", "VB"); b.amp("TL072", 11, 19, "a", "n", "p"); b.pot("Fuzz", 500e3, .6, "Audio", 11, 11, 0, "n", "p", "p"); b.R(4.7e3, 9, 25, 1, "n", "g"); b.C(220e-9, 9, 30, 1, "g", "VB");
    b.R(10e3, 18, 24, 0, "p", "m"); b.amp("TL072", 25, 25, "VB", "m", "q"); b.R(10e3, 25, 32, 0, "m", "q"); b.D("1N34A germanium", 32, 18, 0, "p", "r"); b.D("1N34A germanium", 32, 25, 0, "q", "r"); b.R(22e3, 38, 23, 1, "r", "VB"); b.C(220e-9, 40, 19, 0, "r", "u"); b.R(1e6, 45, 21, 1, "u", "VB"); b.amp("TL072", 48, 18, "u", "un", "o"); b.R(47e3, 48, 11, 0, "un", "o"); b.R(22e3, 46, 25, 1, "un", "VB"); b.level(54, "o", 1.5); return b.done();
}
Circuit subOctave() {
    Pedal b("Sub-octave fuzz (Blue Box-style)", "A high-gain stage squares the note, a CD4013 flip-flop halves its frequency, and Blend mixes the two. Change the divider to divide by 4 for two octaves down. Tracks single notes, as the original does.");
    b.buffer("TL072", "a"); b.C(100e-9, 16, 19, 0, "a", "p"); b.R(1e6, 21, 21, 1, "p", "VB"); b.amp("TL072", 24, 18, "p", "n", "f"); b.R(1e6, 24, 11, 0, "n", "f"); b.C(100e-12, 24, 8, 0, "n", "f"); b.R(2.2e3, 22, 25, 1, "n", "g"); b.C(470e-9, 22, 30, 1, "g", "VB"); b.R(10e3, 31, 18, 0, "f", "h"); b.C(47e-9, 36, 20, 1, "h", "VB"); b.R(1e6, 32, 29, 0, "sq", "sp"); b.R(47e3, 34, 23, 1, "h", "sp"); b.amp("TL072", 39, 28, "sp", "VB", "sq");
    b.put(Kind::Divider, "", "CD4013 divide by 2", 46, 28, 0, { "sq", "dv" }); b.C(1e-6, 53, 28, 0, "dv", "d1"); b.R(47e3, 58, 28, 0, "d1", "d2"); b.C(10e-9, 63, 30, 1, "d2", "0"); b.R(22e3, 60, 36, 1, "d2", "0"); b.C(1e-6, 41, 12, 0, "f", "f1"); b.R(47e3, 46, 12, 0, "f1", "f2"); b.R(22e3, 52, 14, 1, "f2", "0"); b.pot("Blend", 100e3, .6, "Linear", 66, 18, 3, "f2", "bw", "d2"); b.level(71, "bw", 1); return b.done();
}
Circuit gate() {
    Pedal b("Optical noise gate", "The amplified signal charges a capacitor that lights an LED; the photocell beside it carries the audio. When the string dies the light goes out and the path opens. An original design.");
    b.buffer("TL072", "a"); b.put(Kind::Opto, "", "Fast vactrol", 24, 18, 0, { "led", "0", "x", "a" }); b.R(100e3, 32, 20, 1, "x", "VB"); b.amp("TL072", 35, 18, "x", "o", "o");
    b.C(100e-9, 14, 34, 0, "a", "k"); b.R(470e3, 19, 36, 1, "k", "VB"); b.amp("TL072", 23, 33, "k", "n", "s"); b.R(1e6, 23, 41, 0, "n", "s"); b.R(470, 20, 44, 1, "n", "g"); b.pot("Threshold", 10e3, .5, "Reverse audio", 20, 54, 3, "g1", "g", "g"); b.C(10e-6, 24, 54, 1, "g1", "VB"); b.C(1e-6, 30, 33, 0, "s", "r"); b.put(Kind::Diode, "", "1N34A germanium", 36, 38, 3, { "0", "r" }); b.D("1N34A germanium", 37, 33, 0, "r", "cv"); b.C(470e-9, 43, 35, 1, "cv", "0"); b.pot("Release", 1e6, .4, "Audio", 47, 39, 3, "0", "cv", ""); b.Q("2N5088", 52, 33, "9V", "cv", "le"); b.R(1e3, 54, 37, 1, "le", "led"); b.level(41, "o", 1, 100e3, "Level", 1); return b.done();
}
Circuit bufferPedal() {
    Pedal b("Line buffer", "One op-amp follower: 1 megohm in, about 100 ohms out. Put it first in the chain to stop long cables and low-impedance pedals from dulling the guitar.");
    b.buffer("TL072", "o"); b.C(10e-6, 16, 19, 0, "o", "o1"); b.R(100, 21, 19, 0, "o1", "out"); b.R(100e3, 27, 21, 1, "out", "0"); b.out(30, 19, "out", 1); return b.done();
}
// ---------------------------------------------------------------- Hiwatt, Orange and Dumble families
Circuit hiwatt() {
    B b("British hi-fi preamp (Hiwatt-style)", "Clean, stiff and loud in the style of the Hiwatt DR103: moderate-gain stages, fully bypassed cathodes, and a low-loss tone stack after a cathode follower. Component values are representative.");
    b.V(310, 1000, 4, 8, "B1"); b.C(50e-6, 8, 8, 1, "B1", "0"); b.in(0, 20, "in"); b.R(1e6, 2, 20, 1, "in", "0"); b.R(47e3, 4, 20, 0, "in", "g1");
    b.stage("12AX7", 10, "g1", "p1", "k1", "B1", 220e3, 2.2e3, 47e-6); b.C(22e-9, 14, 18, 0, "p1", "v1"); b.pot("Volume", 500e3, .55, "Audio", 20, 24, 3, "0", "v2", "v1"); b.C(100e-12, 20, 16, 0, "v1", "v2");
    b.stage("12AX7", 26, "v2", "p2", "k2", "B1", 100e3, 1.5e3, 47e-6); b.tri("12AX7", 34, 16, "B1", "p2", "cf"); b.R(100e3, 36, 24, 1, "cf", "0");
    b.stack(40, "cf", "to", 220e-12, 100e3, 100e-9, 22e-9, 220e3, 500e3, 100e3, true, .6, .5, .5); b.pot("Master", 500e3, .5, "Audio", 60, 24, 3, "0", "out", "to"); b.out(66, 22, "out", 20); return b.done();
}
Circuit hiwattPower() { return pushPull("British hi-fi 100 W power amp (Hiwatt-style)", "Four EL34 tubes, a low-impedance 12AT7 phase inverter, a stiff supply and generous feedback: stays clean until very loud. In the style of the Hiwatt DR103.", "12AT7", "EL34", 2, 470, 43, 22e3, 470, 82e3, 91e3, 100e-9, 1700, 16, 100, 47e3, 5e3, 0, false, 10e3); }
Circuit orange() {
    B b("British F.A.C. preamp (Orange-style)", "Two stages with a passive bass and treble network between them and the switched coupling capacitors Orange calls F.A.C.: open both switches for a thin, cutting sound, close them for weight. In the style of the Orange Graphic 120. Component values are representative.");
    b.V(300, 1000, 4, 8, "B1"); b.C(32e-6, 8, 8, 1, "B1", "0"); b.in(0, 20, "in"); b.R(1e6, 2, 20, 1, "in", "0"); b.R(68e3, 4, 20, 0, "in", "g1"); b.stage("12AX7", 10, "g1", "p1", "k1", "B1", 100e3, 1.5e3, 25e-6); b.C(47e-9, 14, 18, 0, "p1", "t0");
    b.R(68e3, 20, 18, 0, "t0", "ba"); b.pot("Bass", 500e3, .5, "Audio", 27, 24, 3, "bb", "bw", "ba"); b.C(1.5e-9, 32, 18, 1, "ba", "bw"); b.C(15e-9, 32, 24, 1, "bw", "bb"); b.R(6.8e3, 27, 28, 1, "bb", "0"); b.R(68e3, 36, 22, 0, "bw", "t1"); b.C(270e-12, 36, 12, 0, "t0", "ta"); b.pot("Treble", 500e3, .55, "Audio", 44, 20, 3, "tb", "t1", "ta"); b.C(2.2e-9, 44, 24, 1, "tb", "0");
    b.C(680e-12, 49, 18, 0, "t1", "fa"); b.C(4.7e-9, 49, 25, 0, "t1", "f1"); b.put(Kind::Switch, "F.A.C. mid", "", 54, 25, 0, { "f1", "fa" }, { { "pos", 1 } }); b.C(47e-9, 49, 32, 0, "t1", "f2"); b.put(Kind::Switch, "F.A.C. low", "", 54, 32, 0, { "f2", "fa" }, { { "pos", 1 } });
    b.pot("Gain", 500e3, .65, "Audio", 62, 24, 3, "0", "v2", "fa"); b.stage("12AX7", 67, "v2", "p2", "k2", "B1", 220e3, 2.2e3, 25e-6); b.C(47e-9, 71, 18, 0, "p2", "ms"); b.pot("Master", 500e3, .5, "Audio", 78, 24, 3, "0", "out", "ms"); b.out(84, 22, "out", 20); return b.done();
}
Circuit orangePower() {
    B b("British 120 W power amp (Orange-style)", "Four EL34 tubes behind a split-load (cathodyne) phase inverter, which clips differently from the usual long-tailed pair. H.F. Drive lifts the top by cutting feedback. In the style of the Orange Graphic 120.");
    b.V(480, 50, 4, 2, "HT"); b.C(50e-6, 10, 2, 1, "HT", "0"); b.put(Kind::Inductor, "Choke", "", 14, 2, 0, { "HT", "SC" }, { { "value", 5 }, { "dcr", 100 } }); b.C(50e-6, 20, 2, 1, "SC", "0"); b.R(22e3, 23, 2, 0, "SC", "B1"); b.C(32e-6, 29, 2, 1, "B1", "0");
    b.in(-4, 18, "in", 1000); b.pot("Volume", 1e6, .65, "Audio", 0, 24, 3, "0", "vi", "in"); b.C(47e-9, 4, 20, 0, "vi", "gi"); b.C(330e-12, 17, 19, 1, "pd", "kd"); b.R(1e6, 9, 22, 1, "gi", "0"); b.tri("12AX7", 12, 20, "pd", "gi", "kd"); b.R(220e3, 14, 11, 1, "B1", "pd"); b.R(1.5e3, 14, 25, 1, "kd", "0"); b.pot("H.F. Drive", 25e3, .4, "Audio", 8, 40, 3, "", "hw", "kd"); b.C(47e-9, 12, 38, 1, "hw", "0");
    b.C(47e-9, 17, 16, 0, "pd", "gs"); b.R(1e6, 22, 24, 1, "gs", "kj"); b.tri("12AX7", 25, 20, "ps", "gs", "ks"); b.R(68e3, 27, 11, 1, "B1", "ps"); b.R(1.5e3, 27, 24, 1, "ks", "kj"); b.R(68e3, 27, 30, 1, "kj", "0"); b.C(100e-9, 30, 14, 0, "ps", "c1"); b.C(100e-9, 30, 30, 0, "ks", "c2");
    b.R(150e3, 37, 16, 1, "c1", "BI"); b.R(150e3, 37, 24, 1, "c2", "BI"); b.V(-42, 5e3, 33, 21, "BI"); b.C(10e-6, 40, 21, 1, "BI", "0"); b.R(2.7e3, 40, 14, 0, "c1", "g1"); b.R(2.7e3, 40, 30, 0, "c2", "g2");
    b.put(Kind::Pentode, "", "EL34", 46, 14, 0, { "o1", "s1", "g1", "0" }, { { "count", 2 } }); b.put(Kind::Pentode, "", "EL34", 46, 30, 0, { "o2", "s2", "g2", "0" }, { { "count", 2 } }); b.R(500, 54, 14, 3, "s1", "SC"); b.R(500, 54, 30, 3, "s2", "SC");
    b.put(Kind::OutputTransformer, "", "", 60, 18, 0, { "o2", "HT", "o1", "sp", "0" }, { { "zp", 1900 }, { "zs", 16 }, { "satp", 120 }, { "satf", 45 } }); b.put(Kind::Speaker, "Speaker", "", 70, 18, 0, { "sp", "0" }, { { "z", 16 } }); b.R(68e3, 40, 44, 2, "sp", "kd"); b.out(74, 14, "sp", 70); return b.done();
}
Circuit dumble() {
    B b("American boutique lead preamp (Dumble-style)", "A Fender-like clean channel, tone stack first, that feeds two further stages when Overdrive is switched on, so the drive takes its voice from the clean controls. In the style of the Dumble Overdrive Special. Originals varied from amp to amp; component values are representative.");
    b.V(310, 1000, 4, 8, "B1"); b.C(47e-6, 8, 8, 1, "B1", "0"); b.in(0, 20, "in"); b.R(1e6, 2, 20, 1, "in", "0"); b.R(47e3, 4, 20, 0, "in", "g1"); b.stage("12AX7", 10, "g1", "p1", "k1", "B1", 220e3, 2.2e3, 5e-6);
    b.stack(20, "p1", "to", 330e-12, 150e3, 100e-9, 47e-9, 250e3, 250e3, 100e3, true, .6, .45, .5); b.pot("Volume", 1e6, .6, "Audio", 40, 24, 3, "0", "g2", "to"); b.C(100e-12, 40, 16, 0, "to", "g2"); b.stage("12AX7", 48, "g2", "p2", "k2", "B1", 150e3, 1.8e3, 5e-6); b.C(47e-9, 52, 18, 0, "p2", "cl");
    b.R(220e3, 58, 24, 0, "cl", "oi"); b.pot("Overdrive", 100e3, .6, "Audio", 66, 30, 3, "0", "g3", "oi"); b.stage("12AX7", 72, "g3", "p3", "k3", "B1", 220e3, 2.2e3, 2.2e-6); b.C(22e-9, 76, 18, 0, "p3", "x1"); b.R(220e3, 81, 18, 0, "x1", "g4"); b.R(100e3, 86, 22, 1, "g4", "0"); b.stage("12AX7", 89, "g4", "p4", "k4", "B1", 150e3, 1.8e3, 2.2e-6); b.C(47e-9, 93, 18, 0, "p4", "x2"); b.R(100e3, 98, 18, 0, "x2", "x3"); b.pot("Ratio", 100e3, .5, "Audio", 104, 24, 3, "0", "od", "x3");
    b.R(47e3, 76, 40, 0, "cl", "ca"); b.put(Kind::SwitchDT, "Overdrive on", "", 112, 26, 2, { "sw", "ca", "od" }, { { "pos", 1 } }); b.pot("Master", 1e6, .5, "Audio", 118, 32, 3, "0", "out", "sw"); b.out(124, 30, "out", 20); return b.done();
}
Circuit dumblePower() { return pushPull("American boutique 100 W power amp (Dumble-style)", "Four 6L6 tubes, 12AX7 phase inverter and firm feedback with presence: touch-sensitive and tight. In the style of the Dumble Overdrive Special.", "12AX7", "6L6", 2, 470, 45, 10e3, 470, 91e3, 100e3, 47e-9, 2000, 8, 100, 27e3, 5e3, 0, false, 10e3); }
} // namespace

const std::vector<LibraryEntry>& library() {
    static const std::vector<LibraryEntry> l {
        { "Start", "New circuit", blank },
        { "Preamps", "British 2203-style preamp", marshall }, { "Preamps", "American blackface-style clean preamp", blackface }, { "Preamps", "American high-gain lead preamp", slo }, { "Preamps", "British top-boost-style preamp", topboost },
        { "Preamps", "British hi-fi preamp (Hiwatt-style)", hiwatt }, { "Preamps", "British F.A.C. preamp (Orange-style)", orange }, { "Preamps", "American boutique lead preamp (Dumble-style)", dumble },
        { "Power amps", "British hi-fi 100 W power amp (Hiwatt-style)", hiwattPower }, { "Power amps", "British 120 W power amp (Orange-style)", orangePower }, { "Power amps", "American boutique 100 W power amp (Dumble-style)", dumblePower },
        { "Power amps", "British 50 W power amp (2x EL34)", plexi50 }, { "Power amps", "American 100 W power amp (4x 6L6)", rect100 }, { "Power amps", "American 22 W power amp (2x 6V6)", deluxe22 }, { "Power amps", "British class A-style power amp (4x EL84)", ac30 },
        { "Complete amps", "Single-ended 5 W amp (6V6)", [] { return champ(false); } }, { "Complete amps", "Single-ended 5 W amp with 5Y3 mains supply", [] { return champ(true); } },
        { "Pedals: drive and fuzz", "Green overdrive (808-style)", screamer }, { "Pedals: drive and fuzz", "Transparent overdrive (Klon-style)", klon }, { "Pedals: drive and fuzz", "Low-gain blues drive (Bluesbreaker-style)", bluesbreaker }, { "Pedals: drive and fuzz", "Orange distortion (DS-1-style)", ds1 }, { "Pedals: drive and fuzz", "Black distortion (RAT-style)", rat }, { "Pedals: drive and fuzz", "Yellow distortion (MXR-style)", distPlus }, { "Pedals: drive and fuzz", "Two-transistor fuzz (Fuzz Face-style)", fuzz }, { "Pedals: drive and fuzz", "Four-transistor sustain fuzz (Big Muff-style)", muff },
        { "Pedals: boost and utility", "Germanium treble booster (Rangemaster-style)", ranger }, { "Pedals: boost and utility", "MOSFET clean boost", mosBoost }, { "Pedals: boost and utility", "Line buffer", bufferPedal }, { "Pedals: boost and utility", "Studio compressor (Dyna Comp-style)", dyna }, { "Pedals: boost and utility", "Optical noise gate", gate },
        { "Pedals: filter", "Five-band graphic EQ", eq5 }, { "Pedals: filter", "Inductor wah (Cry Baby-style)", wah },
        { "Pedals: modulation", "Four-stage phaser (Phase 90-style)", phaser }, { "Pedals: modulation", "Analog flanger", flanger }, { "Pedals: modulation", "Analog chorus (CE-2-style)", chorus }, { "Pedals: modulation", "Optical tremolo", tremolo },
        { "Pedals: delay and reverb", "Analog delay (bucket-brigade)", bbdDelay }, { "Pedals: delay and reverb", "Digital echo (PT2399)", echo }, { "Pedals: delay and reverb", "Digital reverb (room, plate, hall)", reverb }, { "Pedals: delay and reverb", "Tube spring reverb unit", springUnit },
        { "Pedals: octave", "Octave-up fuzz (Octavia-style)", octaveUp }, { "Pedals: octave", "Sub-octave fuzz (Blue Box-style)", subOctave } };
    return l;
}
} // namespace gcl

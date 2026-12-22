#include "Library.h"
#include "Models.h"
#include <climits>
#include <cmath>

namespace gcl {
namespace {
// Places parts by net name; ground symbols and shortest wiring are generated.
struct B {
    Circuit c; std::map<std::string, std::vector<PinRef>> nets;
    B(const char* n, const char* notes) { c.name = n; c.notes = notes; }
    Component& put(Kind k, const std::string& name, const std::string& model, int x, int y, int r, std::vector<std::string> pins, std::map<std::string, double> par = {}) {
        auto& p = c.add(k, x, y, r, model); if (! name.empty()) p.name = name;
        for (auto& [a, b] : par) p.params[a] = b;
        const int uid = p.uid;
        for (size_t i = 0; i < pins.size(); ++i) {
            if (pins[i] == "0") { int px, py; c.find(uid)->pinPos((int) i, px, py); auto& g = c.add(Kind::Ground, px, py + 1); c.connect({ uid, (int) i }, { g.uid, 0 }); }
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
} // namespace

const std::vector<LibraryEntry>& library() {
    static const std::vector<LibraryEntry> l {
        { "Start", "New circuit", blank },
        { "Preamps", "British 2203-style preamp", marshall }, { "Preamps", "American blackface-style clean preamp", blackface }, { "Preamps", "American high-gain lead preamp", slo }, { "Preamps", "British top-boost-style preamp", topboost },
        { "Power amps", "British 50 W power amp (2x EL34)", plexi50 }, { "Power amps", "American 100 W power amp (4x 6L6)", rect100 }, { "Power amps", "American 22 W power amp (2x 6V6)", deluxe22 }, { "Power amps", "British class A-style power amp (4x EL84)", ac30 },
        { "Complete amps", "Single-ended 5 W amp (6V6)", [] { return champ(false); } }, { "Complete amps", "Single-ended 5 W amp with 5Y3 mains supply", [] { return champ(true); } },
        { "Pedals", "Green overdrive (808-style)", screamer }, { "Pedals", "Black distortion (RAT-style)", rat }, { "Pedals", "Two-transistor fuzz (Fuzz Face-style)", fuzz }, { "Pedals", "Four-transistor sustain fuzz (Big Muff-style)", muff }, { "Pedals", "Germanium treble booster (Rangemaster-style)", ranger }, { "Pedals", "Yellow distortion (MXR-style)", distPlus }, { "Pedals", "MOSFET clean boost", mosBoost } };
    return l;
}
} // namespace gcl

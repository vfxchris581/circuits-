#include "Circuit.h"
#include "Models.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <locale>
#include <sstream>

namespace gcl {

static std::vector<KindInfo> makeKinds() {
    std::vector<KindInfo> k((size_t) Kind::Count);
    auto set = [&](Kind id, KindInfo i) { k[(size_t) id] = std::move(i); };
    const std::vector<PinDef> two { { "1", 0, 0 }, { "2", 4, 0 } };
    set(Kind::Ground,   { "ground", "Ground", "GND", { { "gnd", 0, 0 } }, {}, "" });
    set(Kind::Junction, { "junction", "Junction", "J", { { "j", 0, 0 } }, {}, "" });
    set(Kind::Input,    { "input", "Input jack", "IN", { { "tip", 0, 0 } },
        { { "rs", "Source resistance", "ohm", 1, 1e6, 10e3 } }, "" });
    set(Kind::Output,   { "output", "Output jack", "OUT", { { "tip", 0, 0 } },
        { { "ref", "Volts at full scale", "V", 0.01, 500, 1.0 } }, "" });
    set(Kind::Supply,   { "supply", "DC supply", "B", { { "+", 0, 0 } },
        { { "value", "Voltage", "V", -700, 700, 300 }, { "rs", "Source resistance", "ohm", 0.01, 1e5, 1 } }, "" });
    set(Kind::AcSource, { "acsource", "AC mains / LFO source", "AC", two,
        { { "value", "RMS voltage", "V", 0, 1000, 120 }, { "freq", "Frequency", "Hz", 0.01, 1000, 60 }, { "rs", "Source resistance", "ohm", 0.01, 1e5, 1 } }, "" });
    set(Kind::Resistor, { "resistor", "Resistor", "R", two,
        { { "value", "Resistance", "ohm", 0.01, 1e9, 100e3 }, { "vcr", "Voltage coefficient", "ppm/V", 0, 2000, 0 } }, "Metal film" });
    set(Kind::Pot,      { "pot", "Potentiometer", "VR", { { "1", 0, 0 }, { "wiper", 2, 2 }, { "3", 4, 0 } },
        { { "value", "Resistance", "ohm", 10, 1e8, 1e6 }, { "pos", "Rotation", "", 0, 1, 0.5 } }, "Audio" });
    set(Kind::Capacitor,{ "capacitor", "Capacitor", "C", two,
        { { "value", "Capacitance", "F", 1e-13, 1, 22e-9 }, { "esr", "Series resistance", "ohm", 0, 1e4, 0.05 }, { "leak", "Leakage resistance", "ohm", 1e4, 1e13, 1e11 } }, "Film" });
    set(Kind::Inductor, { "inductor", "Inductor / choke", "L", two,
        { { "value", "Inductance", "H", 1e-7, 1000, 1 }, { "dcr", "Winding resistance", "ohm", 0.001, 1e5, 50 } }, "" });
    set(Kind::Switch,   { "switch", "Switch / relay contact", "SW", two, { { "pos", "Closed", "", 0, 1, 1 } }, "" });
    set(Kind::SwitchDT, { "switchdt", "Changeover switch / relay", "SW", { { "common", 0, 0 }, { "A", 4, -1 }, { "B", 4, 1 } }, { { "pos", "Position (0 A, 1 B)", "", 0, 1, 0 } }, "" });
    set(Kind::Diode,    { "diode", "Diode / rectifier", "D", { { "A", 0, 0 }, { "K", 4, 0 } }, {}, "1N4148" });
    set(Kind::Triode,   { "triode", "Triode", "V", { { "plate", 2, -2 }, { "grid", 0, 0 }, { "cathode", 2, 2 } }, {}, "12AX7" });
    set(Kind::Pentode,  { "pentode", "Power tube", "V", { { "plate", 2, -2 }, { "screen", 4, 0 }, { "grid", 0, 0 }, { "cathode", 2, 2 } },
        { { "count", "Tubes in parallel", "", 1, 4, 1 } }, "EL34" });
    set(Kind::Bjt,      { "bjt", "Transistor", "Q", { { "C", 2, -2 }, { "B", 0, 0 }, { "E", 2, 2 } }, {}, "2N5088" });
    set(Kind::Jfet,     { "jfet", "JFET", "Q", { { "D", 2, -2 }, { "G", 0, 0 }, { "S", 2, 2 } }, {}, "J201" });
    set(Kind::Mosfet,   { "mosfet", "MOSFET", "Q", { { "D", 2, -2 }, { "G", 0, 0 }, { "S", 2, 2 } }, {}, "2N7000" });
    set(Kind::OpAmp,    { "opamp", "Op-amp", "U", { { "in+", 0, 1 }, { "in-", 0, -1 }, { "out", 4, 0 }, { "V+", 2, -2 }, { "V-", 2, 2 } }, {}, "JRC4558" });
    set(Kind::OutputTransformer, { "ot", "Output transformer", "OT",
        { { "P1", 0, -2 }, { "CT", 0, 0 }, { "P2", 0, 2 }, { "S1", 4, -2 }, { "S2", 4, 2 } },
        { { "zp", "Primary impedance", "ohm", 100, 50e3, 3400 }, { "zs", "Secondary impedance", "ohm", 1, 1000, 16 },
          { "lp", "Primary inductance", "H", 0.1, 500, 30 }, { "leak", "Leakage inductance", "H", 1e-5, 1, 0.010 },
          { "rp", "Primary winding resistance", "ohm", 0.1, 5000, 90 }, { "rsec", "Secondary winding resistance", "ohm", 0.001, 50, 0.4 },
          { "core", "Core loss resistance", "ohm", 1e3, 1e7, 80e3 },
          { "satp", "Core power rating", "W", 0.1, 1000, 50 }, { "satf", "...at frequency", "Hz", 5, 500, 40 } }, "" });
    set(Kind::PowerTransformer, { "pt", "Power transformer", "PT",
        { { "P1", 0, -2 }, { "P2", 0, 2 }, { "S1", 4, -2 }, { "CT", 4, 0 }, { "S2", 4, 2 } },
        { { "vp", "Primary RMS volts", "V", 1, 1000, 120 }, { "vs", "Secondary RMS volts, end to end", "V", 1, 2000, 650 },
          { "lp", "Primary inductance", "H", 0.1, 500, 5 }, { "leak", "Leakage inductance", "H", 1e-6, 1, 0.001 },
          { "rp", "Primary winding resistance", "ohm", 0.01, 500, 2 }, { "rsec", "Secondary winding resistance", "ohm", 0.01, 5000, 60 },
          { "core", "Core loss resistance", "ohm", 100, 1e7, 5e3 } }, "" });
    set(Kind::Speaker,  { "speaker", "Speaker load", "SPK", { { "+", 0, 0 }, { "-", 0, 4 } },
        { { "z", "Nominal impedance", "ohm", 2, 32, 16 }, { "fs", "Resonance", "Hz", 30, 200, 85 },
          { "peak", "Resonance peak (x nominal)", "", 1, 12, 5 }, { "q", "Mechanical Q", "", 0.5, 12, 3.5 }, { "le", "Voice coil inductance", "H", 1e-5, 0.01, 0.0011 } }, "" });
    set(Kind::Label,    { "label", "Net label", "NET", { { "net", 0, 0 } }, {}, "" });
    set(Kind::Ota,      { "ota", "Transconductance amp", "U", { { "in+", 0, 1 }, { "in-", 0, -1 }, { "out", 4, 0 }, { "Iabc", 3, 2 }, { "V-", 1, 2 } }, {}, "CA3080" });
    set(Kind::Opto,     { "opto", "Optocoupler (LED + photocell)", "OC", { { "A", 0, -1 }, { "K", 0, 1 }, { "1", 4, -1 }, { "2", 4, 1 } }, {}, "Medium vactrol" });
    set(Kind::Bbd,      { "bbd", "Bucket-brigade delay", "U", { { "in", 0, 0 }, { "out", 6, 0 }, { "clock CV", 3, 2 } },
        { { "clk", "Clock rate at the reference CV", "Hz", 2e3, 2e6, 100e3 }, { "vref", "Reference CV", "V", -20, 20, 4.5 }, { "sens", "Clock sensitivity", "oct/V", -5, 5, 0.5 } }, "MN3007 (1024 stages)" });
    set(Kind::EchoChip, { "echochip", "Digital echo chip", "U", { { "in", 0, 0 }, { "out", 6, 0 }, { "time", 3, 2 } }, {}, "PT2399" });
    set(Kind::ReverbChip, { "reverbchip", "Reverb DSP chip", "U", { { "in", 0, 0 }, { "out", 6, 0 }, { "decay", 2, 2 }, { "tone", 4, 2 } }, {}, "Plate program" });
    set(Kind::SpringTank, { "springtank", "Spring reverb tank", "TANK", { { "in", 0, 0 }, { "out", 6, 0 } }, {}, "Long tank, 3 springs" });
    set(Kind::Divider,  { "divider", "Flip-flop octave divider", "U", { { "in", 0, 0 }, { "out", 6, 0 } }, { { "vdd", "Logic supply", "V", 1, 18, 9 } }, "CD4013 divide by 2" });
    return k;
}
const KindInfo& info(Kind k) { static const auto all = makeKinds(); return all[(size_t) k]; }
Kind kindFromId(const std::string& s) {
    for (int i = 0; i < (int) Kind::Count; ++i) if (info((Kind) i).id == s) return (Kind) i;
    return Kind::Count;
}

double Component::get(const std::string& id) const {
    auto it = params.find(id);
    if (it != params.end()) return it->second;
    for (auto& p : info(kind).params) if (p.id == id) return p.def;
    return 0;
}
void Component::pinPos(int pin, int& px, int& py) const {
    auto& p = info(kind).pins[(size_t) pin];
    int a = p.x, b = p.y;
    for (int i = 0; i < (rot & 3); ++i) { int t = a; a = -b; b = t; }
    px = x + a; py = y + b;
}
Component* Circuit::find(int uid) { for (auto& p : parts) if (p.uid == uid) return &p; return nullptr; }
const Component* Circuit::find(int uid) const { for (auto& p : parts) if (p.uid == uid) return &p; return nullptr; }
Component* Circuit::findName(const std::string& n) { for (auto& p : parts) if (p.name == n) return &p; return nullptr; }

Component& Circuit::add(Kind k, int x, int y, int rot, const std::string& model) {
    Component c; c.uid = uidFloor;
    for (auto& p : parts) c.uid = std::max(c.uid, p.uid);
    ++c.uid; c.kind = k; c.x = x; c.y = y; c.rot = rot & 3;
    c.model = model.empty() ? info(k).defaultModel : model;
    for (int n = 1;; ++n) { c.name = info(k).prefix + std::to_string(n); if (! findName(c.name)) break; }
    applyModelDefaults(c);
    parts.push_back(c);
    return parts.back();
}
void Circuit::remove(int uid) {
    std::erase_if(parts, [&](auto& p) { return p.uid == uid; });
    std::erase_if(wires, [&](auto& w) { return w.a.uid == uid || w.b.uid == uid; });
}
void Circuit::connect(PinRef a, PinRef b) {
    if (a == b) return;
    for (auto& w : wires) if ((w.a == a && w.b == b) || (w.a == b && w.b == a)) return;
    wires.push_back({ a, b });
}
void Circuit::merge(const Circuit& o, int dx, int dy, bool joinLabels) {
    std::map<int, int> id;
    // Labels connect by name. Two different circuits must not be joined by accident, so clashing labels are renamed as a group.
    std::map<std::string, std::string> label; for (auto& p : o.parts) if (p.kind == Kind::Label && ! label.count(p.name)) { std::string t = p.name; for (int k = 2; ! joinLabels && findName(t); ++k) t = p.name + "." + std::to_string(k); label[p.name] = t; }
    for (auto& p : o.parts) {
        auto& n = add(p.kind, p.x + dx, p.y + dy, p.rot, p.model);
        n.params = p.params;
        if (std::count_if(parts.begin(), parts.end(), [&](auto& q) { return q.name == p.name; }) == 0) n.name = p.name;
        if (p.kind == Kind::Label) n.name = label[p.name];
        id[p.uid] = n.uid;
    }
    for (auto& w : o.wires) connect({ id[w.a.uid], w.a.pin }, { id[w.b.uid], w.b.pin });
}

static std::string quote(const std::string& s) {
    std::string r = "\"";
    for (char c : s) { if (c == '\n') { r += "\\n"; continue; } if (c == '"' || c == '\\') r += '\\'; r += c; }
    return r + "\"";
}
static bool readQuoted(std::istream& in, std::string& out) {
    out.clear(); char c;
    if (! (in >> std::ws) || in.get() != '"') return false;
    while (in.get(c)) {
        if (c == '"') return true;
        if (c == '\\') { if (! in.get(c)) return false; if (c == 'n') c = '\n'; }
        out += c;
    }
    return false;
}
std::string Circuit::save() const {
    std::ostringstream o; o.imbue(std::locale::classic()); o.precision(12);
    o << "gcl-circuit 1\nname " << quote(name) << "\nnotes " << quote(notes) << "\n";
    for (auto& p : parts) {
        o << "part " << p.uid << ' ' << info(p.kind).id << ' ' << quote(p.name) << ' ' << quote(p.model) << ' ' << p.x << ' ' << p.y << ' ' << p.rot;
        for (auto& [k, v] : p.params) o << ' ' << k << '=' << v;
        o << "\n";
    }
    for (auto& w : wires) o << "wire " << w.a.uid << ' ' << w.a.pin << ' ' << w.b.uid << ' ' << w.b.pin << "\n";
    return o.str() + "end\n";
}
bool Circuit::load(const std::string& text, Circuit& out, std::string& err) {
    std::istringstream in(text); std::string line; Circuit c; int no = 0; bool ended = false;
    auto fail = [&](const std::string& m) { err = "line " + std::to_string(no) + ": " + m; return false; };
    if (! std::getline(in, line) || line.rfind("gcl-circuit 1", 0) != 0) { err = "not a Guitar Circuit Lab circuit"; return false; }
    while (std::getline(in, line)) {
        ++no; std::istringstream l(line); l.imbue(std::locale::classic()); std::string t;
        if (! (l >> t)) continue;
        if (t == "end") { ended = true; break; }
        if (t == "name") { if (! readQuoted(l, c.name)) return fail("bad name"); }
        else if (t == "notes") { if (! readQuoted(l, c.notes)) return fail("bad notes"); }
        else if (t == "part") {
            Component p; std::string kind;
            if (! (l >> p.uid >> kind) || ! readQuoted(l, p.name) || ! readQuoted(l, p.model) || ! (l >> p.x >> p.y >> p.rot)) return fail("bad part");
            p.kind = kindFromId(kind); p.rot &= 3;
            if (p.kind == Kind::Count) return fail("unknown part type " + kind);
            if (p.uid <= 0 || c.find(p.uid)) return fail("bad or repeated part id");
            while (l >> t) {
                auto e = t.find('='); if (e == std::string::npos) return fail("bad parameter");
                std::istringstream vs(t.substr(e + 1)); vs.imbue(std::locale::classic()); double v;
                if (! (vs >> v) || ! std::isfinite(v)) return fail("bad number");
                p.params[t.substr(0, e)] = v;
            }
            c.parts.push_back(p);
        } else if (t == "wire") {
            Wire w; if (! (l >> w.a.uid >> w.a.pin >> w.b.uid >> w.b.pin)) return fail("bad wire");
            for (auto& r : { w.a, w.b }) { auto* p = c.find(r.uid); if (! p || r.pin < 0 || r.pin >= (int) info(p->kind).pins.size()) return fail("wire to a missing pin"); }
            c.connect(w.a, w.b);
        } else return fail("unknown entry " + t);
    }
    if (! ended) { err = "file is cut short"; return false; }
    out = std::move(c); return true;
}

int Nets::at(int uid, int pin) const { auto i = of.find({ uid, pin }); return i == of.end() ? -1 : i->second; }
Nets findNets(const Circuit& c) {
    std::map<std::pair<int, int>, int> idx; std::vector<int> up;
    std::vector<int> grounds;
    for (auto& p : c.parts) for (int i = 0; i < (int) info(p.kind).pins.size(); ++i) {
        idx[{ p.uid, i }] = (int) up.size();
        if (p.kind == Kind::Ground) grounds.push_back((int) up.size());
        up.push_back((int) up.size());
    }
    std::function<int(int)> root = [&](int a) { while (up[(size_t) a] != a) a = up[(size_t) a] = up[(size_t) up[(size_t) a]]; return a; };
    for (auto& w : c.wires) up[(size_t) root(idx[{ w.a.uid, w.a.pin }])] = root(idx[{ w.b.uid, w.b.pin }]);
    std::map<std::string, int> labels; for (auto& p : c.parts) if (p.kind == Kind::Label) { const int i = idx[{ p.uid, 0 }]; auto [it, fresh] = labels.try_emplace(p.name, i); if (! fresh) up[(size_t) root(i)] = root(it->second); }
    for (size_t i = 1; i < grounds.size(); ++i) up[(size_t) root(grounds[i])] = root(grounds[0]);
    Nets n; std::map<int, int> num;
    if (! grounds.empty()) num[root(grounds[0])] = 0;
    for (auto& [k, i] : idx) { auto [it, fresh] = num.try_emplace(root(i), n.count); if (fresh) ++n.count; n.of[k] = it->second; }
    return n;
}

std::string formatValue(double v, const std::string& unit) {
    static const struct { double m; const char* s; } pre[] = { { 1e9, "G" }, { 1e6, "M" }, { 1e3, "k" }, { 1, "" }, { 1e-3, "m" }, { 1e-6, "u" }, { 1e-9, "n" }, { 1e-12, "p" } };
    const char* s = ""; double a = std::abs(v), m = 1;
    if (a > 0) for (auto& p : pre) { m = p.m; s = p.s; if (a >= p.m * 0.99999) break; }
    char b[48]; std::snprintf(b, sizeof b, "%.4g%s", v / m, s);
    return b + (unit == "ohm" ? std::string() : unit);
}
bool parseValue(const std::string& in, double& out) {
    std::string t; for (char ch : in) if (ch != ' ' && ch != ',') t += ch;
    size_t i = 0; std::string num;
    while (i < t.size() && (isdigit((unsigned char) t[i]) || t[i] == '.' || ((t[i] == '-' || t[i] == '+') && (i == 0 || t[i - 1] == 'e' || t[i - 1] == 'E'))
           || ((t[i] == 'e' || t[i] == 'E') && i + 1 < t.size() && i > 0))) num += t[i++];
    if (num.empty()) return false;
    double m = 1; bool pre = true;
    if (i < t.size()) switch (t[i]) {
        case 'G': m = 1e9; break; case 'M': m = 1e6; break; case 'k': case 'K': m = 1e3; break; case 'm': m = 1e-3; break;
        case 'u': m = 1e-6; break; case 'n': m = 1e-9; break; case 'p': m = 1e-12; break; case 'R': break; default: pre = false; }
    if (i < t.size() && pre) { ++i; if (num.find('.') == std::string::npos && i < t.size() && isdigit((unsigned char) t[i])) { num += '.'; while (i < t.size() && isdigit((unsigned char) t[i])) num += t[i++]; } }
    std::istringstream s(num); s.imbue(std::locale::classic()); double v;
    if (! (s >> v)) return false;
    out = v * m; return std::isfinite(out);
}
} // namespace gcl

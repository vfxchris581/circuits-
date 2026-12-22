#include "Models.h"
#include <algorithm>
#include <cmath>
#include <math.h>
#include <string.h>
#include "Devices.inl"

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
const std::vector<OtaModel>& otas() { static const std::vector<OtaModel> t { { "CA3080", 1e-15, 1.0 }, { "LM13700 (half)", 2e-15, 1.0 } }; return t; }
const std::vector<OptoModel>& optos() {
    // Photocells vary widely from part to part; these are representative, not measured.
    static const std::vector<OptoModel> t { { "Medium vactrol", 9.32e-11, 3.73, 1 / 1500.0, .9, 1e-7, .006, .045 }, { "Fast vactrol", 9.32e-11, 3.73, 1 / 4000.0, .9, 1e-7, .0025, .02 }, { "Slow vactrol", 9.32e-11, 3.73, 1 / 700.0, .85, 4e-7, .012, .25 } };
    return t; }
const std::vector<BbdModel>& bbds() {
    static const std::vector<BbdModel> t { { "MN3007 (1024 stages)", 1024, 2.6 }, { "MN3207 (1024 stages)", 1024, 1.4 }, { "MN3204 (512 stages)", 512, 1.4 }, { "SAD512 (512 stages)", 512, 2.4 }, { "MN3008 (2048 stages)", 2048, 2.6 }, { "MN3005 (4096 stages)", 4096, 2.6 }, { "MN3205 (4096 stages)", 4096, 1.4 } };
    return t; }
const std::vector<EchoModel>& echoes() { static const std::vector<EchoModel> t { { "PT2399", 16384, .0297, 11.46e-6, 2.2 } }; return t; }
const std::vector<DividerModel>& dividers() { static const std::vector<DividerModel> t { { "CD4013 divide by 2", 2 }, { "CD4013 divide by 4", 4 } }; return t; }
const std::vector<ReverbModel>& reverbs() { static const std::vector<ReverbModel> t { { "Plate program", .8, .002, .4, 6, 1.5 }, { "Room program", .5, .004, .2, 1.8, 1.5 }, { "Hall program", 1.55, .022, .9, 12, 1.5 } }; return t; }
const std::vector<TankModel>& tanks() { static const std::vector<TankModel> t { { "Long tank, 3 springs", .066, 3.0, .22, 1.27e-3, .81, .36, 200 }, { "Medium tank, 3 springs", .046, 2.2, .22, 1.27e-3, .81, .36, 200 }, { "Short tank, 3 springs", .033, 1.5, .2, 1.27e-3, .81, .36, 200 } }; return t; }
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
        case Kind::Resistor: all(resistors()); break; case Kind::Ota: all(otas()); break; case Kind::Opto: all(optos()); break;
        case Kind::Bbd: all(bbds()); break; case Kind::EchoChip: all(echoes()); break; case Kind::Divider: all(dividers()); break; case Kind::ReverbChip: all(reverbs()); break; case Kind::SpringTank: all(tanks()); break;
        case Kind::Pot: r = { "Audio", "Linear", "Reverse audio" }; break;
        default: break;
    }
    return r;
}
void applyModelDefaults(Component& c) {
    if (c.kind == Kind::Capacitor) { auto& m = pick(caps(), c.model); c.params["esr"] = m.esr; c.params["leak"] = m.leak; }
    if (c.kind == Kind::Resistor) c.params["vcr"] = pick(resistors(), c.model).vcr;
}

void evalTriode(const TriodeModel& m, const double* v, double* i, double* g) { dTriode(m, v, i, g); }
void evalPentode(const PentodeModel& m, double n, const double* v, double* i, double* g) { dPentode(m, n, v, i, g); }
void evalDiode(const DiodeModel& m, double v, double& i, double& g) { dDiode(m, v, i, g); }
void evalBjt(const BjtModel& m, const double* v, double* i, double* g) { dBjt(m, v, i, g); }
void evalJfet(const JfetModel& m, const double* v, double* i, double* g) { dJfet(m, v, i, g); }
void evalMosfet(const MosfetModel& m, const double* v, double* i, double* g) { dMosfet(m, v, i, g); }
double optoTarget(const OptoModel& m, double led) { double d; return optoG(m, led, d); }
double fastExp(double x) { return fexp(x); }
double fastLog(double x) { return flog(x); }
double potTaper(const std::string& t, double p) {
    p = std::clamp(p, 0.0, 1.0);
    auto audio = [](double x) { return (std::pow(81.0, x) - 1) / 80; };   // 10% of the track at mid rotation
    return t == "Audio" ? audio(p) : t == "Reverse audio" ? 1 - audio(1 - p) : p;
}
} // namespace gcl

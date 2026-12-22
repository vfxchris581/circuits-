// Command-line access to the engine: list, report, spice, wave, ac, save.
#include "Engine.h"
#include "Library.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace gcl;
int main(int n, char** a) {
    const std::string cmd = n > 1 ? a[1] : "";
    if (cmd == "list") { for (size_t i = 0; i < library().size(); ++i) std::printf("%zu\t%s\t%s\n", i, library()[i].category.c_str(), library()[i].name.c_str()); return 0; }
    if (n < 3) { std::puts("gcl_cli list\ngcl_cli report|spice|save|dc <index or .gcl file>\ngcl_cli wave <circuit> <Hz> <peak V> <rate> <seconds>\ngcl_cli ac <circuit>"); return 1; }
    Circuit c; std::string err, arg = a[2];
    if (arg.find('.') == std::string::npos) { const size_t i = (size_t) std::atoi(a[2]); if (i >= library().size()) return 1; c = library()[i].make(); }
    else { std::ifstream f(arg); std::stringstream s; s << f.rdbuf(); if (! Circuit::load(s.str(), c, err)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; } }
    if (cmd == "save") { std::cout << c.save(); return 0; }
    if (cmd == "spice") { std::cout << toSpice(flatten(c), c.name); return 0; }
    const double rate = cmd == "wave" && n > 5 ? std::atof(a[5]) : 192000;
    auto e = Engine::build(c, rate, err); if (! e) { std::fprintf(stderr, "%s\n", err.c_str()); return 2; }
    if (cmd == "dc") { for (int i = 1; i < e->numNets(); ++i) std::printf("%d %.9g\n", i, e->dcVolts()[(size_t) i]); }
    else if (cmd == "ac") { for (double f = 20; f < 20001; f *= std::pow(10, .1)) { auto h = e->transfer(f); std::printf("%.6g %.9g %.9g\n", f, h.real(), h.imag()); } }
    else if (cmd == "wave") { const double w = 2 * 3.14159265358979323846 * std::atof(a[3]) / rate, pk = std::atof(a[4]); const long m = std::lround(rate * std::atof(a[6])); for (long k = 1; k <= m; ++k) std::printf("%.9g\n", e->tick(pk * std::sin(w * (double) k))); }
    else for (auto& r : e->readings(c)) { std::printf("%-4s %-24s", r.name.c_str(), r.model.c_str()); for (auto& [k, v] : r.values) std::printf(" %s=%.4g", k.c_str(), v); std::puts(r.over ? "  ABOVE RATING" : ""); }
    return 0;
}

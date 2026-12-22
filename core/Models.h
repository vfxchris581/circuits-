// Device models: datasheet-fitted tubes, semiconductors, op-amps and passive materials.
#pragma once
#include "Circuit.h"

namespace gcl {

struct TriodeModel { std::string name; double mu, ex, kg, kp, kvb, gg, gx, gc, cgp, cgk, cpk, pmax; };
struct PentodeModel { std::string name; double mu, ex, kg, kg2, kp, kvb, lam, gg, gx, gc, cgp, cgk, cpk, pmax; };
struct DiodeModel { std::string name; double is, n, rs, cj, bv, perv; };       // perv > 0: tube rectifier; bv > 0: zener
struct BjtModel { std::string name; bool pnp; double is, nf, bf, br, vaf, cbe, cbc; };
struct JfetModel { std::string name; double idss, vp, lam, cgs, cgd; };
struct MosfetModel { std::string name; double vth, k, lam, cgs, cgd; };
struct OpAmpModel { std::string name; double a0, gbw, slew, rin, rout, headHi, headLo; };
struct OtaModel { std::string name; double is, gain; };                         // gain: output current / bias current
struct OptoModel { std::string name; double is, n, g1, gamma, dark, attack, release; };   // g1: cell conductance at 1 mA
struct BbdModel { std::string name; int stages; double sat; };                 // sat: volts of swing where the output flattens
struct EchoModel { std::string name; int cells; double base, perOhm, sat; };   // delay = base + perOhm * R(time pin)
struct ReverbModel { std::string name; double size, predelay, tmin, tmax, sat; };
struct TankModel { std::string name; double trip, t60, gain, lin, rin, lout, rout; };   // round trip s; coils H and ohm
struct DividerModel { std::string name; int ratio; };
struct CapModel { std::string name; double esr, leak; };
struct ResModel { std::string name; double vcr, tol; };

const std::vector<TriodeModel>& triodes();
const std::vector<PentodeModel>& pentodes();
const std::vector<DiodeModel>& diodes();
const std::vector<BjtModel>& bjts();
const std::vector<JfetModel>& jfets();
const std::vector<MosfetModel>& mosfets();
const std::vector<OpAmpModel>& opamps();
const std::vector<OtaModel>& otas(); const std::vector<OptoModel>& optos(); const std::vector<BbdModel>& bbds(); const std::vector<EchoModel>& echoes(); const std::vector<DividerModel>& dividers(); const std::vector<ReverbModel>& reverbs(); const std::vector<TankModel>& tanks();
const std::vector<CapModel>& caps();
const std::vector<ResModel>& resistors();

template <class M> const M& pick(const std::vector<M>& v, const std::string& n) { for (auto& m : v) if (m.name == n) return m; return v.front(); }

std::vector<std::string> modelNames(Kind);
void applyModelDefaults(Component&);      // e.g. choosing Electrolytic sets its ESR and leakage

// Static device equations. Ports are listed beside each function; i flows in at the first
// node of a port and out at the second. g is row-major di/dv.
void evalTriode(const TriodeModel&, const double* v, double* i, double* g);              // gk, pk
void evalPentode(const PentodeModel&, double n, const double* v, double* i, double* g);  // gk, sk, pk
void evalDiode(const DiodeModel&, double v, double& i, double& g);                       // ak
void evalBjt(const BjtModel&, const double* v, double* i, double* g);                    // be, bc
void evalJfet(const JfetModel&, const double* v, double* i, double* g);                  // gs, ds
void evalMosfet(const MosfetModel&, const double* v, double* i, double* g);              // gs, ds

constexpr double kVt = 0.025852;
double optoTarget(const OptoModel&, double ledAmps);
double fastExp(double); double fastLog(double);   // the kernel's own exp and log, exposed for testing
double potTaper(const std::string& model, double pos);

} // namespace gcl

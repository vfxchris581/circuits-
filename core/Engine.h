// Guitar Circuit Lab - nonlinear circuit solver.
//
// The schematic becomes a full modified-nodal system (Kirchhoff's current law at every net).
// Reactive parts use trapezoidal companion models. Because the linear part of the system is
// constant between edits, it is eliminated once, exactly, leaving only the nonlinear device
// ports to be solved at each sample:   v = p + K i(v)   by Newton's method.
// Nothing is approximated by the reduction; see tests for the comparison against ngspice.
#pragma once
#include "Reverb.h"
#include "Kernel.h"
#include <complex>
#include <memory>

namespace gcl {

// Flattened circuit: only primitives the solver understands. Node 0 is ground.
struct Netlist {
    struct Res { int a, b; double g; };
    struct Vccs { int p, n, sp, sn; double gm; };                  // gm*(v(sp)-v(sn)) leaves p, enters n
    struct React { int a, b; bool cap; double val, r; int key; };  // C or L with series resistance
    struct Winding { int a, b, core; double turns; };              // v(a)-v(b) = turns * v(core)
    struct Source { int a, b; double amps; double freq; bool input; };   // current injected into a
    using Dev = gcl::Dev;
    struct Port { int sp, sn, ip, in; };
    struct Device { Dev type; int uid; const void* model; double p0 = 0, p1 = 0, p2 = 0; std::vector<Port> ports; int react = -1; };
    // Clocked chips: an output buffer (rout to ground) whose voltage comes from the chip's own memory.
    struct Chip { enum Type { Bbd, Echo, Divide, Reverb, Spring } type; int uid, in, ctl, out; double rout; const void* model; double p0 = 0, p1 = 0, p2 = 0; int ctl2 = 0; };
    std::vector<Chip> chips;
    int nodes = 1;
    std::vector<Res> res; std::vector<Vccs> vccs; std::vector<React> react; std::vector<Winding> wind;
    std::vector<Source> src; std::vector<Device> dev;
    std::vector<std::pair<int, double>> outs;                      // node, gain
    Nets nets;
    std::vector<std::string> warnings;
};
Netlist flatten(const Circuit&);
std::string toSpice(const Netlist&, const std::string& title);     // same equations, for ngspice/LTspice

struct DeviceReading { int uid; std::string name, model; std::vector<std::pair<std::string, double>> values; bool over = false; };

class Engine {
public:
    // sampleRate is the rate process() will be called at (after oversampling).
    // Returns null and sets error if the circuit has no valid operating point.
    static std::unique_ptr<Engine> build(const Circuit&, double sampleRate, std::string& error, const Engine* carryStateFrom = nullptr);

    double tick(double inVolts);                       // one sample; real-time safe
    bool carryState(const Engine& from);               // same topology only; real-time safe
    void probe(double* nodeVolts) const;               // every net, real-time safe
    int numNets() const { return net.nets.count; }
    int numPorts() const { return np; }
    // Newton stopping point. The last step is a full second-order correction, so the remaining error is
    // roughly the square of this. The live setting is checked against ngspice in tests/.
    double tolAbs = 1e-4, tolRel = 1e-5;
    void useKernel(const Kernel& k) { kern = &k; makeBatches(); }     // tests compare the instruction-set builds
    int numUnknowns() const { return n; }
    double sampleRate() const { return fs; }
    double fullScale() const { return ref; }           // output jack volts at 0 dBFS
    long failures() const { return fails; }
    double meanIterations() const { return ticks ? (double) iters / (double) ticks : 0; }
    const Netlist& netlist() const { return net; }
    const std::vector<double>& dcVolts() const { return dcX; }
    std::vector<DeviceReading> readings(const Circuit&) const;   // bias point

    // Small-signal analysis about the operating point.
    std::complex<double> transfer(double hz) const;    // output / input jack source voltage
    std::complex<double> inputImpedance(double hz) const;
    std::complex<double> outputImpedance(double hz) const;

private:
    using Vec = std::vector<double>;
    Netlist net; double fs = 48000, ref = 1; int n = 0, nn = 0, np = 0, ns = 0, nz = 0, inIdx = -1;
    std::string signature;
    std::vector<int> devAt;                            // first port of each device
    int rowsP = 0, rowsS = 0; Vec P, K, S, Sk, Y, Yk, Xz, Xk;   // reduced matrices; P K S Sk are column-major with padded columns
    std::vector<KernelDev> kdev; const Kernel* kern = &kernel();
    struct alignas(32) BatchBytes { char b[kBatchBytes]; }; std::vector<BatchBytes> batches; int tubes = 0; void makeBatches();
    KernelView kview(bool dc) const;
    Vec s, sNext, z, v, vPrev, vPrev2, cur, dcX; std::vector<double> coreFlux, coreV, coreFluxDc, phase, dphase; std::vector<int> acIdx;
    struct ChipState { std::vector<float> ring; int at = 0, count = 0; double phase = 0, held = 0, out = 0, vin = 0, bias = 0, ctl = 0; bool high = false, q = false; ReverbNet reverb; SpringNet spring; };
    std::vector<ChipState> chip; std::vector<int> chipIdx; std::vector<double> chipCtlDc;
    double chipClock(const Netlist::Chip&, double ctl) const; void tickChips(); void startChips(); double nodeVolts(int node) const;
    int constIdx = 0; double lastOut = 0;
    std::vector<double> dcG;                           // device conductance blocks at the operating point
    struct Junction { int port; double sign, knee; }; std::vector<Junction> junctions; std::vector<std::pair<int, double>> opamps;
    struct Rest { Vec s, v, flux, fluxV; } rest; long stuck = 0;   // settled state, kept for recovery
    long fails = 0, iters = 0, ticks = 0;

    void probeAll(double*, int) const; void startOscillators();
    struct Trigger { int port, top, bottom; double headHi, headLo; }; std::vector<Trigger> triggers;   // op-amps wired with positive feedback
    Vec assemble(double T, bool dc) const;             // system matrix
    bool reduce(double T, bool dc);
    bool solveDc(std::string& error);
    void evalDevices(const double* v, double* i, double* G, bool dc) const { kern->eval(kview(dc), v, i, G); }
    int newton(const double* p, double* v, double* i, bool dc, int maxIt, double tolA, double tolR, bool bold = false) const { auto k = kview(dc); k.bold = bold; return kern->newton(k, p, v, i, maxIt, tolA, tolR); }
    std::vector<std::complex<double>> acSolve(double hz, const std::vector<std::complex<double>>& rhs) const;
};

struct Harmonics { double thd = 0, fundamental = 0, dc = 0; std::vector<double> db; };   // db[k] relative to fundamental, k=0 is H1
Harmonics analyseHarmonics(Engine&, double hz, double peakVolts, int count = 10);
std::vector<double> simulateSine(Engine&, double hz, double peakVolts, int settleCycles, int cycles);   // output samples

} // namespace gcl

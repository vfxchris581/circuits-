// The per-sample numerical kernel. Kernel.inl is compiled twice, for the baseline instruction set
// and for AVX2+FMA, and picked at run time, so one binary is fast on every machine.
#pragma once
#include "Models.h"
namespace gcl {
enum class Dev : int { Triode, Pentode, Diode, Bjt, Jfet, Mosfet, OpAmp, Core, Vcr, Ota, Opto };
struct KernelDev { Dev type; int at, ports, core; const void* model; double p0, p1; };
constexpr int kMaxPorts = 48; constexpr int kBatchBytes = 640;
struct KernelView {
    int np = 0, stride = 0, devs = 0; const KernelDev* dev = nullptr;
    const double* K = nullptr;                      // np x np, column-major, columns `stride` apart
    const double* flux = nullptr; const double* fluxV = nullptr; double halfStep = 0; bool dc = false, bold = false;   // bold: take full Newton steps even when the residual grows
    int tubes = 0; const void* batches = nullptr;   // tubes are the first devices; batches are prepared by the same kernel
};
struct Kernel {
    void (*eval)(const KernelView&, const double* v, double* i, double* g);                    // g: 3 columns per port row
    int (*newton)(const KernelView&, const double* p, double* v, double* i, int maxIt, double tolA, double tolR);
    void (*mul)(const double* a, int stride, int cols, const double* x, double* y);           // y += A x, whole padded columns
    void (*batch)(const KernelDev*, int tubes, void* out); // out: kBatchBytes for every four tubes, 32-byte aligned
    const char* name;
};
const Kernel& kernelBase();
const Kernel& kernelAvx2();                          // only call when hasAvx2()
bool hasAvx2();
const Kernel& kernel();
void forceKernel(const Kernel*);                     // tests only; null restores the automatic choice
inline int padded(int n) { return (n + 3) & ~3; }
}

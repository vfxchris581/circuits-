#include "Kernel.h"
#if defined(_MSC_VER) && defined(_M_X64)
#include <intrin.h>
#include <immintrin.h>
#endif
namespace gcl {
bool hasAvx2() {
#if defined(__x86_64__)
    return __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma");
#elif defined(_M_X64)
    int r[4]; __cpuid(r, 0); if (r[0] < 7) return false; __cpuid(r, 1); const bool fma = r[2] & (1 << 12), os = (r[2] & (1 << 27)) && (r[2] & (1 << 28)); if (! os || ! fma || (_xgetbv(0) & 6) != 6) return false; __cpuidex(r, 7, 0); return r[1] & (1 << 5);
#else
    return false;
#endif
}
static const Kernel* forced = nullptr;
void forceKernel(const Kernel* k) { forced = k; }
const Kernel& kernel() { static const Kernel& k = hasAvx2() ? kernelAvx2() : kernelBase(); return forced ? *forced : k; }
}

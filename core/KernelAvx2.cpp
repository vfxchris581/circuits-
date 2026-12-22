// Compiled with AVX2 and FMA enabled on x86-64 (see CMakeLists.txt); on ARM it is the ordinary build.
#include "Kernel.inl"
static_assert(sizeof(TubeBatch) <= gcl::kBatchBytes);
namespace gcl { const Kernel& kernelAvx2() { static const Kernel k { kEval, kNewton, kMul, kBatches, "AVX2" }; return k; } }

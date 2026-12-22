#include "Kernel.inl"
static_assert(sizeof(TubeBatch) <= gcl::kBatchBytes);
namespace gcl { const Kernel& kernelBase() { static const Kernel k { kEval, kNewton, kMul, kBatches, "baseline" }; return k; } }

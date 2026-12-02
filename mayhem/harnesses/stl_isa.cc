// Definition of the VC runtime's CPU-feature word that stl/src/vector_algorithms.cpp dispatches on.
// Bits: 1<<2 = SSE4.2 kernels, 1<<5 = AVX2 kernels. Callers set it before each operation.
extern "C" int __isa_enabled = 0;

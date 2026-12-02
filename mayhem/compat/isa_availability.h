// mayhem/compat/isa_availability.h — the VC runtime's CPU-dispatch globals. The STL selects its
// SSE4.2/AVX2 kernels from these; the harness sets __isa_enabled per input (see the harness).
#pragma once
enum { __ISA_AVAILABLE_X86 = 0, __ISA_AVAILABLE_SSE2 = 1, __ISA_AVAILABLE_SSE42 = 2, __ISA_AVAILABLE_AVX = 3,
       __ISA_AVAILABLE_ENFSTRG = 4, __ISA_AVAILABLE_AVX2 = 5, __ISA_AVAILABLE_AVX512 = 6 };
#define __IA_SUPPORT_VECTOR128 0x1
#define __IA_SUPPORT_VECTOR256 0x2
#define __IA_SUPPORT_VECTOR512 0x4
#define __IA_SUPPORT_SSE42 0x10
extern "C" int __isa_enabled;
#define __check_arch_support(a, b) false

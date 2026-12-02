// mayhem/compat/yvals_core.h — Linux/clang stand-in for the MSVC toolset configuration header.
// The real stl/inc/yvals_core.h hard-requires MSVC or clang targeting the MSVC ABI and pulls in
// vcruntime.h/crtdefs.h (proprietary VC runtime). This defines only the macros the compiled STL
// sources (stl/src/xmbtowc.cpp, stl/src/vector_algorithms.cpp) and the internal headers they
// include (stl/inc/__msvc_minmax.hpp, stl/inc/__msvc_xlocinfo_types.hpp) use.
#pragma once
#include <stddef.h>
#include <stdint.h>
#define _STL_COMPILER_PREPROCESSOR 1
#define _CRT_PACKING 8
#define _STL_WARNING_LEVEL 3
#define _STL_DISABLED_WARNINGS 4100
#define _STL_DISABLE_CLANG_WARNINGS
#define _STL_RESTORE_CLANG_WARNINGS
#ifdef __cplusplus
#define _EXTERN_C_UNLESS_PURE extern "C" {
#define _END_EXTERN_C_UNLESS_PURE }
#define _EXTERN_C extern "C" {
#define _END_EXTERN_C }
#else
#define _EXTERN_C_UNLESS_PURE
#define _END_EXTERN_C_UNLESS_PURE
#define _EXTERN_C
#define _END_EXTERN_C
#endif
#define _STD ::std::
#define _STD_BEGIN namespace std {
#define _STD_END }
#define _NODISCARD [[nodiscard]]
#define _MRTIMP2
#define _CRTIMP2_PURE
#define _CRTIMP2_PURE_IMPORT
#ifndef __cdecl
#define __cdecl
#endif
#ifndef __stdcall
#define __stdcall
#endif
#ifndef __forceinline
#define __forceinline inline __attribute__((always_inline))
#endif
// __declspec(noalias)/(noinline) are the only spellings the sources use.
#define __declspec(x) __stl_compat_declspec_##x
#define __stl_compat_declspec_noalias
#define __stl_compat_declspec_noinline __attribute__((noinline))
// SAL annotations: no-ops.
#define _Success_(x)
#define _When_(c, a)
#define _Out_
#define _In_
#define _Inout_
#define _ASSERT_EXPR(c, m) ((void) 0)
#define _ASSERTE(c) ((void) 0)
#define _STL_INTERNAL_CHECK(c) ((void) 0)
#define _STL_ASSERT(c, m) ((void) 0)
#define _STL_UNREACHABLE __builtin_unreachable()

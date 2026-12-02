// Declarations of the vectorized kernels stl/src/vector_algorithms.cpp exports (the STL headers call
// them from std::find, std::search, basic_string::find_first_of, ...). Shared by the fuzz harness and
// the self-test. wchar_t-sized (2-byte) kernels take uint16_t: the TU is built with -fshort-wchar to
// match the Windows ABI the code was written for.
#pragma once
#include <cstddef>
#include <cstdint>
extern "C" {
extern int __isa_enabled;
#define STL_VA_DECL(N, T)                                                                                     \
    const void* __std_find_trivial_##N(const void*, const void*, T) noexcept;                                \
    const void* __std_find_last_trivial_##N(const void*, const void*, T) noexcept;                           \
    size_t __std_count_trivial_##N(const void*, const void*, T) noexcept;                                    \
    const void* __std_search_n_##N(const void*, const void*, size_t, T) noexcept;                            \
    const void* __std_find_first_of_trivial_##N(const void*, const void*, const void*, const void*) noexcept; \
    size_t __std_find_first_of_trivial_pos_##N(const void*, size_t, const void*, size_t) noexcept;           \
    const void* __std_search_##N(const void*, const void*, const void*, size_t) noexcept;                    \
    const void* __std_find_end_##N(const void*, const void*, const void*, size_t) noexcept;                  \
    size_t __std_mismatch_##N(const void*, const void*, size_t) noexcept;
STL_VA_DECL(1, uint8_t)
STL_VA_DECL(2, uint16_t)
STL_VA_DECL(4, uint32_t)
STL_VA_DECL(8, uint64_t)
size_t __std_find_last_of_trivial_pos_1(const void*, size_t, const void*, size_t) noexcept;
size_t __std_find_last_of_trivial_pos_2(const void*, size_t, const void*, size_t) noexcept;
size_t __std_find_first_not_of_trivial_pos_1(const void*, size_t, const void*, size_t) noexcept;
size_t __std_find_first_not_of_trivial_pos_2(const void*, size_t, const void*, size_t) noexcept;
size_t __std_find_last_not_of_trivial_pos_1(const void*, size_t, const void*, size_t) noexcept;
size_t __std_find_last_not_of_trivial_pos_2(const void*, size_t, const void*, size_t) noexcept;
}
// The VC runtime defines __isa_enabled; on Linux the harness/self-test does (stl_isa.cc).

// The rest of the x64 exports: minmax/sorting, adjacent_find, find_not_ch, replace/remove/unique,
// reverse and bitset <-> string. Result structs are layout copies of stl/inc/__msvc_minmax.hpp.
extern "C" {
struct _Min_max_element_t { const void* _Min; const void* _Max; };
#define STL_VA_MM(S, T) struct _Min_max_##S { T _Min; T _Max; };
STL_VA_MM(1i, int8_t) STL_VA_MM(1u, uint8_t) STL_VA_MM(2i, int16_t) STL_VA_MM(2u, uint16_t)
STL_VA_MM(4i, int32_t) STL_VA_MM(4u, uint32_t) STL_VA_MM(8i, int64_t) STL_VA_MM(8u, uint64_t)
STL_VA_MM(f, float) STL_VA_MM(d, double)
#define STL_VA_SORT(S, T)                                                                                     \
    const void* __std_min_element_##S(const void*, const void*) noexcept;                                    \
    const void* __std_max_element_##S(const void*, const void*) noexcept;                                    \
    _Min_max_element_t __std_minmax_element_##S(const void*, const void*) noexcept;                          \
    T __std_min_##S(const void*, const void*) noexcept;                                                      \
    T __std_max_##S(const void*, const void*) noexcept;                                                      \
    _Min_max_##S __std_minmax_##S(const void*, const void*) noexcept;                                        \
    const void* __std_is_sorted_until_##S(const void*, const void*, bool) noexcept;
STL_VA_SORT(1i, int8_t) STL_VA_SORT(1u, uint8_t) STL_VA_SORT(2i, int16_t) STL_VA_SORT(2u, uint16_t)
STL_VA_SORT(4i, int32_t) STL_VA_SORT(4u, uint32_t) STL_VA_SORT(8i, int64_t) STL_VA_SORT(8u, uint64_t)
const void* __std_min_element_f_(const void*, const void*) noexcept;
const void* __std_min_element_d_(const void*, const void*) noexcept;
const void* __std_max_element_f_(const void*, const void*) noexcept;
const void* __std_max_element_d_(const void*, const void*) noexcept;
_Min_max_element_t __std_minmax_element_f_(const void*, const void*) noexcept;
_Min_max_element_t __std_minmax_element_d_(const void*, const void*) noexcept;
float __std_min_f(const void*, const void*) noexcept;
double __std_min_d(const void*, const void*) noexcept;
float __std_max_f(const void*, const void*) noexcept;
double __std_max_d(const void*, const void*) noexcept;
_Min_max_f __std_minmax_f(const void*, const void*) noexcept;
_Min_max_d __std_minmax_d(const void*, const void*) noexcept;
const void* __std_is_sorted_until_f(const void*, const void*, bool) noexcept;
const void* __std_is_sorted_until_d(const void*, const void*, bool) noexcept;
#define STL_VA_MISC(N, T)                                                                                     \
    const void* __std_adjacent_find_##N(const void*, const void*) noexcept;                                  \
    const void* __std_find_not_ch_##N(const void*, const void*, T) noexcept;                                 \
    size_t __std_find_last_not_ch_pos_##N(const void*, const void*, T) noexcept;                             \
    const void* __std_find_trivial_unsized_##N(const void*, T) noexcept;                                     \
    void __std_replace_copy_##N(const void*, const void*, void*, T, T) noexcept;                             \
    void* __std_remove_##N(void*, void*, T) noexcept;                                                        \
    void* __std_remove_copy_##N(const void*, const void*, void*, T) noexcept;                                \
    void* __std_unique_##N(void*, void*) noexcept;                                                           \
    void* __std_unique_copy_##N(const void*, const void*, void*) noexcept;                                   \
    void __std_reverse_trivially_swappable_##N(void*, void*) noexcept;                                       \
    void __std_reverse_copy_trivially_copyable_##N(const void*, const void*, void*) noexcept;
STL_VA_MISC(1, uint8_t)
STL_VA_MISC(2, uint16_t)
STL_VA_MISC(4, uint32_t)
STL_VA_MISC(8, uint64_t)
// x64 has in-place replace kernels for 4- and 8-byte elements only.
void __std_replace_4(void*, void*, uint32_t, uint32_t) noexcept;
void __std_replace_8(void*, void*, uint64_t, uint64_t) noexcept;
void __std_bitset_to_string_1(char*, const void*, size_t, char, char) noexcept;
void __std_bitset_to_string_2(uint16_t*, const void*, size_t, uint16_t, uint16_t) noexcept;
bool __std_bitset_from_string_1(void*, const char*, size_t, size_t, size_t, char, char) noexcept;
bool __std_bitset_from_string_2(void*, const uint16_t*, size_t, size_t, size_t, uint16_t, uint16_t) noexcept;
}

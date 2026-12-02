// Differential fuzzer for the MSVC STL's vectorized algorithm kernels (stl/src/vector_algorithms.cpp:
// SSE4.2/AVX2 implementations behind std::find, std::count, std::search, std::search_n, std::find_end,
// std::mismatch, basic_string(_view)::find_first_of/find_last_of/find_first_not_of/..., std::min_element/
// max_element/minmax_element/min/max/minmax/is_sorted_until (integer and floating), std::adjacent_find,
// std::replace(_copy), std::remove(_copy), std::unique(_copy), std::reverse(_copy) and bitset <-> string).
// Input layout: [isa][op][elem size][split][align] rest = haystack | needle bytes.
// Each kernel result is compared with a naive scalar reference; a mismatch aborts.
// The isa byte selects scalar / SSE4.2 / AVX2 dispatch (clamped to what the CPU supports) and is
// written to the global dispatch word before every input, so no state carries between inputs.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <type_traits>
#include <vector>

#include "stl_vector_algorithms.h"

namespace {
[[noreturn]] void fail(const char* what, int op, size_t esz) {
    fprintf(stderr, "vector_algorithms mismatch: %s (op %d, element size %zu, isa %d)\n", what, op, esz,
        __isa_enabled);
    abort();
}

template <class T>
struct Ref {
    static size_t find(const T* h, size_t n, T v) { size_t i = 0; while (i < n && h[i] != v) ++i; return i; }
    static size_t find_last(const T* h, size_t n, T v) { for (size_t i = n; i-- > 0;) if (h[i] == v) return i; return n; }
    static size_t count(const T* h, size_t n, T v) { size_t c = 0; for (size_t i = 0; i < n; ++i) c += h[i] == v; return c; }
    static bool in(const T* s, size_t m, T v) { for (size_t j = 0; j < m; ++j) if (s[j] == v) return true; return false; }
    static size_t first_of(const T* h, size_t n, const T* s, size_t m, bool any) {
        for (size_t i = 0; i < n; ++i) if (in(s, m, h[i]) == any) return i; return n; }
    static size_t last_of(const T* h, size_t n, const T* s, size_t m, bool any) {
        for (size_t i = n; i-- > 0;) if (in(s, m, h[i]) == any) return i; return SIZE_MAX; }
    static bool eq_at(const T* h, const T* s, size_t m) { for (size_t j = 0; j < m; ++j) if (h[j] != s[j]) return false; return true; }
    static size_t search(const T* h, size_t n, const T* s, size_t m) {
        if (m == 0) return 0; for (size_t i = 0; i + m <= n; ++i) if (eq_at(h + i, s, m)) return i; return n; }
    static size_t find_end(const T* h, size_t n, const T* s, size_t m) {
        if (m == 0 || m > n) return n; for (size_t i = n - m + 1; i-- > 0;) if (eq_at(h + i, s, m)) return i; return n; }
    static size_t search_n(const T* h, size_t n, size_t c, T v) {
        if (c == 0) return 0; size_t run = 0;
        for (size_t i = 0; i < n; ++i) { run = h[i] == v ? run + 1 : 0; if (run == c) return i + 1 - c; } return n; }
    static size_t mismatch(const T* a, const T* b, size_t n) { size_t i = 0; while (i < n && a[i] == b[i]) ++i; return i; }
};

// find_last_of has kernels for 1- and 2-byte elements only (basic_string<char/wchar_t>).
template <size_t N>
size_t last_of_pos(const void* h, size_t n, const void* s, size_t m) {
    if constexpr (N == 1) return __std_find_last_of_trivial_pos_1(h, n, s, m);
    else if constexpr (N == 2) return __std_find_last_of_trivial_pos_2(h, n, s, m);
    else return SIZE_MAX;
}

template <class T>
size_t idx(const void* p, const T* base) { return static_cast<size_t>(static_cast<const T*>(p) - base); }

#define DISPATCH(N, T)                                                                                       \
    case N: {                                                                                                \
        const T* h = reinterpret_cast<const T*>(hay);                                                        \
        const T* s = reinterpret_cast<const T*>(ndl);                                                        \
        const T v  = m ? s[0] : T{0};                                                                         \
        using R    = Ref<T>;                                                                                  \
        switch (op) {                                                                                        \
        case 0: if (idx(__std_find_trivial_##N(h, h + n, v), h) != R::find(h, n, v)) fail("find", op, N); break; \
        case 1: if (idx(__std_find_last_trivial_##N(h, h + n, v), h) != R::find_last(h, n, v)) fail("find_last", op, N); break; \
        case 2: if (__std_count_trivial_##N(h, h + n, v) != R::count(h, n, v)) fail("count", op, N); break;   \
        case 3: if (idx(__std_search_n_##N(h, h + n, m, v), h) != R::search_n(h, n, m, v)) fail("search_n", op, N); break; \
        case 4: if (idx(__std_find_first_of_trivial_##N(h, h + n, s, s + m), h) != R::first_of(h, n, s, m, true)) fail("find_first_of", op, N); break; \
        case 5: if (__std_find_first_of_trivial_pos_##N(h, n, s, m) != (R::first_of(h, n, s, m, true) == n ? SIZE_MAX : R::first_of(h, n, s, m, true))) fail("find_first_of_pos", op, N); break; \
        case 6: if (N <= 2 && last_of_pos<N>(h, n, s, m) != R::last_of(h, n, s, m, true)) fail("find_last_of_pos", op, N); break; \
        case 7: if (idx(__std_search_##N(h, h + n, s, m), h) != R::search(h, n, s, m)) fail("search", op, N); break; \
        case 8: if (idx(__std_find_end_##N(h, h + n, s, m), h) != R::find_end(h, n, s, m)) fail("find_end", op, N); break; \
        case 9: { size_t k = n < m ? n : m; if (__std_mismatch_##N(h, s, k) != R::mismatch(h, s, k)) fail("mismatch", op, N); break; } \
        case 10: if (N <= 2) { size_t r = R::first_of(h, n, s, m, false);                                    \
            if ((N == 1 ? __std_find_first_not_of_trivial_pos_1(h, n, s, m) : __std_find_first_not_of_trivial_pos_2(h, n, s, m)) != (r == n ? SIZE_MAX : r)) fail("find_first_not_of_pos", op, N); } break; \
        case 11: if (N <= 2) { size_t r = R::last_of(h, n, s, m, false);                                     \
            if ((N == 1 ? __std_find_last_not_of_trivial_pos_1(h, n, s, m) : __std_find_last_not_of_trivial_pos_2(h, n, s, m)) != r) fail("find_last_not_of_pos", op, N); } break; \
        default: extra<N>(op, h, n, s, m, flag); break;                                                     \
        }                                                                                                    \
        break;                                                                                               \
    }

// ---- ops 12..29: the remaining x64 kernels, each against a scalar reference ----
template <size_t N> struct K;
#define STL_K(N, U, I)                                                                                        \
    template <> struct K<N> {                                                                                \
        using u = U; using i = I;                                                                            \
        static const void* min_el(const void* f, const void* l, bool sg) { return sg ? __std_min_element_##N##i(f, l) : __std_min_element_##N##u(f, l); } \
        static const void* max_el(const void* f, const void* l, bool sg) { return sg ? __std_max_element_##N##i(f, l) : __std_max_element_##N##u(f, l); } \
        static _Min_max_element_t mm_el(const void* f, const void* l, bool sg) { return sg ? __std_minmax_element_##N##i(f, l) : __std_minmax_element_##N##u(f, l); } \
        static const void* sorted(const void* f, const void* l, bool sg, bool gt) { return sg ? __std_is_sorted_until_##N##i(f, l, gt) : __std_is_sorted_until_##N##u(f, l, gt); } \
        static I min_i(const void* f, const void* l) { return __std_min_##N##i(f, l); }                    \
        static U min_u(const void* f, const void* l) { return __std_min_##N##u(f, l); }                    \
        static I max_i(const void* f, const void* l) { return __std_max_##N##i(f, l); }                    \
        static U max_u(const void* f, const void* l) { return __std_max_##N##u(f, l); }                    \
        static _Min_max_##N##i mm_i(const void* f, const void* l) { return __std_minmax_##N##i(f, l); }     \
        static _Min_max_##N##u mm_u(const void* f, const void* l) { return __std_minmax_##N##u(f, l); }     \
        static const void* adj(const void* f, const void* l) { return __std_adjacent_find_##N(f, l); }     \
        static const void* not_ch(const void* f, const void* l, U v) { return __std_find_not_ch_##N(f, l, v); } \
        static size_t last_not_ch(const void* f, const void* l, U v) { return __std_find_last_not_ch_pos_##N(f, l, v); } \
        static const void* unsized(const void* f, U v) { return __std_find_trivial_unsized_##N(f, v); }    \
        static void repl_copy(const void* f, const void* l, void* d, U o, U w) { __std_replace_copy_##N(f, l, d, o, w); } \
        static void* rem(void* f, void* l, U v) { return __std_remove_##N(f, l, v); }                       \
        static void* rem_copy(const void* f, const void* l, void* d, U v) { return __std_remove_copy_##N(f, l, d, v); } \
        static void* uniq(void* f, void* l) { return __std_unique_##N(f, l); }                              \
        static void* uniq_copy(const void* f, const void* l, void* d) { return __std_unique_copy_##N(f, l, d); } \
        static void rev(void* f, void* l) { __std_reverse_trivially_swappable_##N(f, l); }                  \
        static void rev_copy(const void* f, const void* l, void* d) { __std_reverse_copy_trivially_copyable_##N(f, l, d); } \
    };
STL_K(1, uint8_t, int8_t)
STL_K(2, uint16_t, int16_t)
STL_K(4, uint32_t, int32_t)
STL_K(8, uint64_t, int64_t)

// Exact-size heap copy (never a null pointer, see the note in LLVMFuzzerTestOneInput).
template <class T>
std::vector<T> buf(const T* p, size_t n) { std::vector<T> v(n ? n : 1); if (n) memcpy(v.data(), p, n * sizeof(T)); return v; }

// First smallest / first largest / last largest, as std::min_element/max_element/minmax_element.
template <class E> size_t ref_min(const E* a, size_t n) { size_t r = 0; for (size_t j = 1; j < n; ++j) if (a[j] < a[r]) r = j; return n ? r : 0; }
template <class E> size_t ref_max(const E* a, size_t n) { size_t r = 0; for (size_t j = 1; j < n; ++j) if (a[r] < a[j]) r = j; return n ? r : 0; }
template <class E> size_t ref_lmax(const E* a, size_t n) { size_t r = 0; for (size_t j = 1; j < n; ++j) if (!(a[j] < a[r])) r = j; return n ? r : 0; }
template <class E> size_t ref_sorted(const E* a, size_t n, bool gt) {
    for (size_t j = 1; j < n; ++j) if (gt ? a[j - 1] < a[j] : a[j] < a[j - 1]) return j; return n; }

// min/max/minmax element and value, is_sorted_until over elements of type E (signed, unsigned or
// floating). EL = element-pointer kernels, the value kernels are passed in.
template <class E, class MinEl, class MaxEl, class MmEl, class Sorted, class MinV, class MaxV, class MmV>
void sorting(const E* a, size_t n, bool gt, int op, size_t esz, MinEl min_el, MaxEl max_el, MmEl mm_el,
    Sorted sorted, MinV min_v, MaxV max_v, MmV mm_v) {
    const E* l = a + n;
    auto at = [&](const void* p) { return static_cast<size_t>(static_cast<const E*>(p) - a); };
    const size_t rmin = n ? ref_min(a, n) : n, rmax = n ? ref_max(a, n) : n, rlmax = n ? ref_lmax(a, n) : n;
    if (at(min_el(a, l)) != rmin) fail("min_element", op, esz);
    if (at(max_el(a, l)) != rmax) fail("max_element", op, esz);
    const _Min_max_element_t r = mm_el(a, l);
    if (at(r._Min) != rmin || at(r._Max) != rlmax) fail("minmax_element", op, esz);
    if (at(sorted(a, l, gt)) != ref_sorted(a, n, gt)) fail("is_sorted_until", op, esz);
    if (n) { // std::min/max/minmax(initializer_list) require a non-empty range
        if (!(min_v(a, l) == a[rmin])) fail("min", op, esz);
        if (!(max_v(a, l) == a[rmax])) fail("max", op, esz);
        const auto v = mm_v(a, l);
        if (!(v._Min == a[rmin]) || !(v._Max == a[rmax])) fail("minmax", op, esz);
    }
}

template <class T>
bool same(const T* a, const T* b, size_t n) { return n == 0 || memcmp(a, b, n * sizeof(T)) == 0; }

template <size_t N>
void extra(int op, const typename K<N>::u* h, size_t n, const typename K<N>::u* s, size_t m, bool flag) {
    using KK = K<N>;
    using T  = typename KK::u;
    using I  = typename KK::i;
    const T v = m ? s[0] : T{0};
    const T w = m > 1 ? s[1] : T(~v);
    auto at   = [&](const void* p, const T* base) { return static_cast<size_t>(static_cast<const T*>(p) - base); };
    switch (op) {
    case 12: // integer min/max/minmax (element and value), is_sorted_until; signedness = flag
        if (flag) {
            auto a = buf(reinterpret_cast<const I*>(h), n);
            sorting<I>(a.data(), n, m && (s[0] & 1), op, N,
                [](const void* f, const void* l) { return KK::min_el(f, l, true); },
                [](const void* f, const void* l) { return KK::max_el(f, l, true); },
                [](const void* f, const void* l) { return KK::mm_el(f, l, true); },
                [](const void* f, const void* l, bool g) { return KK::sorted(f, l, true, g); }, KK::min_i, KK::max_i, KK::mm_i);
        } else {
            sorting<T>(h, n, m && (s[0] & 1), op, N,
                [](const void* f, const void* l) { return KK::min_el(f, l, false); },
                [](const void* f, const void* l) { return KK::max_el(f, l, false); },
                [](const void* f, const void* l) { return KK::mm_el(f, l, false); },
                [](const void* f, const void* l, bool g) { return KK::sorted(f, l, false, g); }, KK::min_u, KK::max_u, KK::mm_u);
        }
        break;
    case 13: { // adjacent_find
        size_t r = n; for (size_t j = 1; j < n; ++j) if (h[j - 1] == h[j]) { r = j - 1; break; }
        if (at(KK::adj(h, h + n), h) != r) fail("adjacent_find", op, N);
        break;
    }
    case 14: { // find_not_ch (basic_string::find_first_not_of(ch))
        size_t r = 0; while (r < n && h[r] == v) ++r;
        if (at(KK::not_ch(h, h + n, v), h) != r) fail("find_not_ch", op, N);
        break;
    }
    case 15: { // find_last_not_ch_pos (basic_string::find_last_not_of(ch)), npos when none
        size_t r = SIZE_MAX; for (size_t j = n; j-- > 0;) if (h[j] != v) { r = j; break; }
        if (KK::last_not_ch(h, h + n, v) != r) fail("find_last_not_ch_pos", op, N);
        break;
    }
    case 16: // find_trivial_unsized: the caller guarantees the value is present, so search for the last element
        if (n && at(KK::unsized(h, h[n - 1]), h) != Ref<T>::find(h, n, h[n - 1])) fail("find_unsized", op, N);
        break;
    case 17: { // replace (in place; x64 has 4/8-byte kernels) and replace_copy
        std::vector<T> ref = buf(h, n);
        for (size_t j = 0; j < n; ++j) if (ref[j] == v) ref[j] = w;
        std::vector<T> out(n ? n : 1);
        KK::repl_copy(h, h + n, out.data(), v, w);
        if (!same(out.data(), ref.data(), n)) fail("replace_copy", op, N);
        if constexpr (N >= 4) {
            std::vector<T> a = buf(h, n);
            if constexpr (N == 4) __std_replace_4(a.data(), a.data() + n, v, w);
            else __std_replace_8(a.data(), a.data() + n, v, w);
            if (!same(a.data(), ref.data(), n)) fail("replace", op, N);
        }
        break;
    }
    case 18: { // remove (in place) and remove_copy into an exact-size destination
        std::vector<T> ref; for (size_t j = 0; j < n; ++j) if (h[j] != v) ref.push_back(h[j]);
        std::vector<T> a = buf(h, n);
        const size_t k = at(KK::rem(a.data(), a.data() + n, v), a.data());
        if (k != ref.size() || !same(a.data(), ref.data(), k)) fail("remove", op, N);
        std::vector<T> out(ref.size() ? ref.size() : 1);
        const size_t k2 = at(KK::rem_copy(h, h + n, out.data(), v), out.data());
        if (k2 != ref.size() || !same(out.data(), ref.data(), k2)) fail("remove_copy", op, N);
        break;
    }
    case 19: { // unique (in place) and unique_copy into an exact-size destination
        std::vector<T> ref; for (size_t j = 0; j < n; ++j) if (j == 0 || h[j] != h[j - 1]) ref.push_back(h[j]);
        std::vector<T> a = buf(h, n);
        const size_t k = at(KK::uniq(a.data(), a.data() + n), a.data());
        if (k != ref.size() || !same(a.data(), ref.data(), k)) fail("unique", op, N);
        std::vector<T> out(ref.size() ? ref.size() : 1);
        const size_t k2 = at(KK::uniq_copy(h, h + n, out.data()), out.data());
        if (k2 != ref.size() || !same(out.data(), ref.data(), k2)) fail("unique_copy", op, N);
        break;
    }
    case 20: { // reverse (in place) and reverse_copy
        std::vector<T> ref(n ? n : 1); for (size_t j = 0; j < n; ++j) ref[j] = h[n - 1 - j];
        std::vector<T> a = buf(h, n);
        KK::rev(a.data(), a.data() + n);
        if (!same(a.data(), ref.data(), n)) fail("reverse", op, N);
        std::vector<T> out(n ? n : 1);
        KK::rev_copy(h, h + n, out.data());
        if (!same(out.data(), ref.data(), n)) fail("reverse_copy", op, N);
        break;
    }
    case 21: // floating min/max/minmax/is_sorted_until: 4-byte = float, 8-byte = double
        if constexpr (N == 4 || N == 8) {
            using F = std::conditional_t<N == 4, float, double>;
            auto a = buf(reinterpret_cast<const F*>(h), n);
            // The algorithms require a strict weak ordering (std::min_element etc.), which NaN breaks.
            for (size_t j = 0; j < n; ++j) if (a[j] != a[j]) return;
            if constexpr (N == 4)
                sorting<F>(a.data(), n, flag, op, N, __std_min_element_f_, __std_max_element_f_,
                    __std_minmax_element_f_, __std_is_sorted_until_f, __std_min_f, __std_max_f, __std_minmax_f);
            else
                sorting<F>(a.data(), n, flag, op, N, __std_min_element_d_, __std_max_element_d_,
                    __std_minmax_element_d_, __std_is_sorted_until_d, __std_min_d, __std_max_d, __std_minmax_d);
        }
        break;
    case 22: // bitset(string, elem0, elem1): haystack = chars, needle[0..1] = elem0/elem1, needle[2] = bit count
    case 23: // bitset::to_string(elem0, elem1): haystack = the bitset's words
        if constexpr (N <= 2) {
            const T e0 = m > 1 ? s[0] : T('0'), e1 = m > 1 ? s[1] : T('1');
            // <bitset> only calls these kernels for bitset<B> with B >= 16 (from_string) / B >= 32 (to_string).
            const size_t bits = (op == 22 ? 16 : 32) + (m > 2 ? s[2] % 1024 : n);
            const size_t wbytes = bits <= 32 ? 4 : 8; // bitset's word: unsigned long (4 bytes on Windows) or 8
            const size_t nbytes = ((bits - 1) / (wbytes * 8) + 1) * wbytes;
            if (op == 22) {
                std::vector<uint8_t> got(nbytes, 0xA5), ref(nbytes, 0);
                bool ok = true;
                const size_t conv = n < bits ? n : bits;
                for (size_t j = 0; j < n; ++j) if (h[j] != e1 && h[j] != e0) ok = false;
                for (size_t j = 0; ok && j < conv; ++j) ref[j >> 3] |= uint8_t(h[conv - 1 - j] == e1) << (j & 7);
                bool r;
                if constexpr (N == 1) r = __std_bitset_from_string_1(got.data(), reinterpret_cast<const char*>(h), nbytes, bits, n, char(e0), char(e1));
                else r = __std_bitset_from_string_2(got.data(), h, nbytes, bits, n, e0, e1);
                // Known upstream divergence: with elem0 == elem1 the SSE4.2/AVX2 paths also set the bits past
                // the string's end up to the vector width (bitset<246>(string(69, 'x'), 0, npos, 'x', 'x')
                // gets bits 69..71 set; the standard and the scalar fallback set bits 0..68 only). Reported
                // in the integration PR; for that degenerate case only bits [0, min(n, B)) are compared.
                bool bad = r != ok;
                if (ok && !bad) {
                    if (e0 != e1) bad = got != ref;
                    else for (size_t j = 0; j < conv; ++j) bad |= ((got[j >> 3] >> (j & 7)) & 1) != ((ref[j >> 3] >> (j & 7)) & 1);
                }
                if (bad) fail("bitset_from_string", op, N);
            } else {
                std::vector<uint8_t> words(nbytes, 0);
                memcpy(words.data(), h, n * N < nbytes ? n * N : nbytes);
                if (bits % 8) words[bits / 8] &= uint8_t((1u << (bits % 8)) - 1); // bitset keeps bits >= B zero
                std::vector<T> got(bits), ref(bits);
                for (size_t j = 0; j < bits; ++j) ref[j] = (words[(bits - 1 - j) >> 3] >> ((bits - 1 - j) & 7)) & 1 ? e1 : e0;
                if constexpr (N == 1) __std_bitset_to_string_1(reinterpret_cast<char*>(got.data()), words.data(), bits, char(e0), char(e1));
                else __std_bitset_to_string_2(got.data(), words.data(), bits, e0, e1);
                if (got != ref) fail("bitset_to_string", op, N);
            }
        }
        break;
    }
}

int isa_word(uint8_t sel) {
    static const bool sse42 = __builtin_cpu_supports("sse4.2") && __builtin_cpu_supports("popcnt");
    static const bool avx2  = sse42 && __builtin_cpu_supports("avx2") && __builtin_cpu_supports("bmi")
                          && __builtin_cpu_supports("bmi2");
    int w = 0;
    if ((sel % 3) >= 1 && sse42) w |= 1 << 2;
    if ((sel % 3) == 2 && avx2) w |= 1 << 5;
    return w;
}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    if (size < 5) return 0;
    __isa_enabled  = isa_word(data[0]);
    const int op   = data[1] % 24;
    const size_t esz = size_t{1} << (data[2] % 4);
    const uint8_t split = data[3];
    const size_t align = (data[4] % 4) * esz; // keeps element alignment, varies vector alignment
    const bool flag = (data[4] >> 2) & 1;      // signed elements (op 12) / greater-ordering (op 21)
    data += 5;
    size -= 5;
    size_t hbytes = size ? (size * split) / 256 : 0;
    size_t nbytes = size - hbytes;
    const size_t n = hbytes / esz, m = nbytes / esz;
    // Separate exact-size heap buffers (plus a misalignment offset) so ASan sees any overread.
    // Never hand the kernels a null pointer for an empty range: the STL passes it on to memcpy, which
    // MSVC's CRT accepts but glibc declares nonnull (a platform difference, not an STL bug).
    std::vector<uint8_t> hbuf(align + n * esz + (n ? 0 : 8)), nbuf(align + m * esz + (m ? 0 : 8));
    if (n) memcpy(hbuf.data() + align, data, n * esz);
    if (m) memcpy(nbuf.data() + align, data + hbytes, m * esz);
    const uint8_t* hay = hbuf.data() + align;
    const uint8_t* ndl = nbuf.data() + align;
    switch (esz) {
        DISPATCH(1, uint8_t)
        DISPATCH(2, uint16_t)
        DISPATCH(4, uint32_t)
        DISPATCH(8, uint64_t)
    }
    return 0;
}

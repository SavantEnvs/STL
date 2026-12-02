// Known-answer self-test for the STL sources this integration compiles (stl/src/xmbtowc.cpp and
// stl/src/vector_algorithms.cpp). Upstream's own suite (tests/std, run with lit) needs the MSVC
// toolset and cannot run on Linux, so these are known answers for the same exported functions: UTF-8
// decoding rules of _Mbrtowc (incl. overlong/surrogate rejection) and the vectorized search kernels
// at every ISA level, cross-checked against libstdc++'s std::string results.
// Each case prints "PASS name" or "FAIL name"; mayhem/test.sh counts them.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <algorithm>
#include <string>

#include "stl_mbrtowc.h"
#include "stl_vector_algorithms.h"

static int failures = 0;
static void check(const char* name, bool ok) {
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) ++failures;
}

static int mb(const char* s, size_t n, wchar_t* wc, int mode = 3) {
    _Cvtvec c{};
    if (mode == 3) { c._Page = 65001; c._Mbcurmax = 4; }
    else { c._Page = 0; c._Mbcurmax = 1; c._Isclocale = 1; }
    mbstate_t st{};
    return _Mbrtowc(wc, s, n, &st, &c);
}

int main() {
    wchar_t wc = 0;
    check("mbrtowc_ascii", mb("A", 1, &wc) == 1 && wc == L'A');
    check("mbrtowc_2byte", mb("\xC3\xA9", 2, &wc) == 2 && wc == 0xE9);
    check("mbrtowc_3byte", mb("\xE2\x82\xAC", 3, &wc) == 3 && wc == 0x20AC);
    check("mbrtowc_partial", mb("\xE2\x82", 2, &wc) == -2);
    check("mbrtowc_overlong_2", mb("\xC0\xAF", 2, &wc) == -1);
    check("mbrtowc_overlong_3", mb("\xE0\x80\xAF", 3, &wc) == -1);
    check("mbrtowc_surrogate", mb("\xED\xA0\x80", 3, &wc) == -1);
    check("mbrtowc_4byte_rejected", mb("\xF0\x9F\x98\x80", 4, &wc) == -1);
    check("mbrtowc_bad_trail", mb("\xC3\x41", 2, &wc) == -1);
    check("mbrtowc_null", mb("\0", 1, &wc) == 0 && wc == 0);
    check("mbrtowc_clocale", mb("\xE9", 1, &wc, 0) == 1 && wc == 0xE9);

    const int isas[] = {0, 1 << 2, (1 << 2) | (1 << 5)};
    const char* isa_names[] = {"scalar", "sse42", "avx2"};
    const bool have_avx2 = __builtin_cpu_supports("avx2") && __builtin_cpu_supports("bmi2");
    for (int k = 0; k < 3; ++k) {
        if (k == 2 && !have_avx2) continue;
        __isa_enabled = isas[k];
        std::string hay = "the quick brown fox jumps over the lazy dog; the quick brown fox jumps again!!";
        const char* h = hay.data();
        const size_t n = hay.size();
        char name[96];
        auto at = [&](const void* p) { return static_cast<size_t>(static_cast<const char*>(p) - h); };
        snprintf(name, sizeof name, "find_%s", isa_names[k]);
        check(name, at(__std_find_trivial_1(h, h + n, 'z')) == hay.find('z'));
        snprintf(name, sizeof name, "find_last_%s", isa_names[k]);
        check(name, at(__std_find_last_trivial_1(h, h + n, 'q')) == hay.rfind('q'));
        snprintf(name, sizeof name, "count_%s", isa_names[k]);
        check(name, __std_count_trivial_1(h, h + n, 'o') == static_cast<size_t>(std::count(hay.begin(), hay.end(), 'o')));
        snprintf(name, sizeof name, "search_%s", isa_names[k]);
        check(name, at(__std_search_1(h, h + n, "fox jumps a", 11)) == hay.find("fox jumps a"));
        snprintf(name, sizeof name, "find_end_%s", isa_names[k]);
        check(name, at(__std_find_end_1(h, h + n, "quick", 5)) == hay.rfind("quick"));
        snprintf(name, sizeof name, "find_first_of_%s", isa_names[k]);
        check(name, __std_find_first_of_trivial_pos_1(h, n, ";!", 2) == hay.find_first_of(";!"));
        snprintf(name, sizeof name, "find_first_of_absent_%s", isa_names[k]);
        check(name, __std_find_first_of_trivial_pos_1(h, n, "#$%", 3) == static_cast<size_t>(-1));
        snprintf(name, sizeof name, "find_last_of_%s", isa_names[k]);
        check(name, __std_find_last_of_trivial_pos_1(h, n, "xyz", 3) == hay.find_last_of("xyz"));
        snprintf(name, sizeof name, "find_first_not_of_%s", isa_names[k]);
        check(name, __std_find_first_not_of_trivial_pos_1(h, n, "the ", 4) == hay.find_first_not_of("the "));
        snprintf(name, sizeof name, "find_last_not_of_%s", isa_names[k]);
        check(name, __std_find_last_not_of_trivial_pos_1(h, n, "!", 1) == hay.find_last_not_of("!"));
        snprintf(name, sizeof name, "search_n_%s", isa_names[k]);
        check(name, at(__std_search_n_1(h, h + n, 2, '!')) == hay.find("!!"));
        std::string other = hay;
        other[57] = 'X';
        snprintf(name, sizeof name, "mismatch_%s", isa_names[k]);
        check(name, __std_mismatch_1(h, other.data(), n) == 57);
        const uint16_t wide[] = {1, 2, 3, 500, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 500, 19};
        const uint16_t set[]  = {500, 900};
        snprintf(name, sizeof name, "find_first_of_wide_%s", isa_names[k]);
        check(name, __std_find_first_of_trivial_pos_2(wide, 19, set, 2) == 3);
        snprintf(name, sizeof name, "find_last_of_wide_%s", isa_names[k]);
        check(name, __std_find_last_of_trivial_pos_2(wide, 19, set, 2) == 17);
        const uint64_t q[] = {5, 9, 9, 9, 1, 9, 9, 9, 9, 2};
        snprintf(name, sizeof name, "search_n_8_%s", isa_names[k]);
        check(name, static_cast<const uint64_t*>(__std_search_n_8(q, q + 10, 4, 9)) - q == 5);
        snprintf(name, sizeof name, "count_8_%s", isa_names[k]);
        check(name, __std_count_trivial_8(q, q + 10, 9) == 7);
        // Sorting / modifying kernels on 40 4-byte elements (longer than one AVX2 vector, with a tail).
        int32_t v[40];
        for (int j = 0; j < 40; ++j) v[j] = (j * 37) % 23 - 11; // values -11..11, repeating
        v[29] = -50; v[33] = 70; v[35] = 70;
        auto at4 = [&](const void* p) { return static_cast<const int32_t*>(p) - v; };
        snprintf(name, sizeof name, "min_element_%s", isa_names[k]);
        check(name, at4(__std_min_element_4i(v, v + 40)) == 29);
        snprintf(name, sizeof name, "minmax_element_%s", isa_names[k]);
        { auto r = __std_minmax_element_4i(v, v + 40); check(name, at4(r._Min) == 29 && at4(r._Max) == 35); }
        snprintf(name, sizeof name, "max_element_unsigned_%s", isa_names[k]);
        check(name, at4(__std_max_element_4u(v, v + 40)) == 4); // first -1 (0xFFFFFFFF), the largest as uint32_t
        snprintf(name, sizeof name, "minmax_value_%s", isa_names[k]);
        { auto r = __std_minmax_4i(v, v + 40); check(name, r._Min == -50 && r._Max == 70); }
        snprintf(name, sizeof name, "is_sorted_until_%s", isa_names[k]);
        { int32_t s[40]; for (int j = 0; j < 40; ++j) s[j] = j / 3; s[31] = 0;
          check(name, static_cast<const int32_t*>(__std_is_sorted_until_4i(s, s + 40, false)) - s == 31); }
        const double dv[] = {3.5, -1.25, 8.0, 2.0, -1.25, 8.0, 0.5, 7.0, 6.0};
        snprintf(name, sizeof name, "minmax_element_double_%s", isa_names[k]);
        { auto r = __std_minmax_element_d_(dv, dv + 9);
          check(name, static_cast<const double*>(r._Min) - dv == 1 && static_cast<const double*>(r._Max) - dv == 5); }
        std::string rm = hay;
        snprintf(name, sizeof name, "remove_%s", isa_names[k]);
        { char* e = static_cast<char*>(__std_remove_1(rm.data(), rm.data() + n, ' '));
          std::string want = hay; want.erase(std::remove(want.begin(), want.end(), ' '), want.end());
          check(name, std::string(rm.data(), e) == want); }
        snprintf(name, sizeof name, "unique_copy_%s", isa_names[k]);
        { const char src[] = "aaabbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbccddddddddddddddddddddeeeeeeeeefff";
          char out[sizeof src];
          char* e = static_cast<char*>(__std_unique_copy_1(src, src + sizeof src - 1, out));
          check(name, std::string(out, e) == "abcdef"); }
        snprintf(name, sizeof name, "reverse_copy_%s", isa_names[k]);
        { std::string out(n, '\0'); __std_reverse_copy_trivially_copyable_1(h, h + n, out.data());
          check(name, out == std::string(hay.rbegin(), hay.rend())); }
        snprintf(name, sizeof name, "adjacent_find_%s", isa_names[k]);
        check(name, at(__std_adjacent_find_1(h, h + n)) == hay.find("!!"));
        snprintf(name, sizeof name, "replace_copy_%s", isa_names[k]);
        { std::string out(n, '\0'); __std_replace_copy_1(h, h + n, out.data(), 'o', '0');
          std::string want = hay; std::replace(want.begin(), want.end(), 'o', '0'); check(name, out == want); }
        // bitset<40>("1011" + 36 x '0') and an invalid character.
        snprintf(name, sizeof name, "bitset_from_string_%s", isa_names[k]);
        { std::string bs = "1011" + std::string(36, '0'); uint64_t w = 0;
          check(name, __std_bitset_from_string_1(&w, bs.data(), 8, 40, 40, '0', '1') && w == (uint64_t{0xB} << 36)); }
        snprintf(name, sizeof name, "bitset_from_string_invalid_%s", isa_names[k]);
        { std::string bs = std::string(30, '1') + "2" + std::string(9, '0'); uint64_t w = 0;
          check(name, !__std_bitset_from_string_1(&w, bs.data(), 8, 40, 40, '0', '1')); }
        snprintf(name, sizeof name, "bitset_to_string_%s", isa_names[k]);
        { const uint64_t w = 0x8000000005ull; char out[40];
          __std_bitset_to_string_1(out, &w, 40, '.', '#');
          check(name, std::string(out, 40) == "#" + std::string(36, '.') + "#.#"); }
    }
    printf("%d failure(s)\n", failures);
    return failures ? 1 : 0;
}

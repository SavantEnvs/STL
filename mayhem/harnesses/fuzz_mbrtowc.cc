// Fuzzer for the MSVC STL's multibyte decoder _Mbrtowc (stl/src/xmbtowc.cpp), the routine
// codecvt<wchar_t, char, mbstate_t>::in uses under a UTF-8 (or other code-page) locale.
// Input: [mode][chunk] then the byte string. mode picks the _Cvtvec the facet would pass:
//   0 = "C" locale, 1 = single-byte code page, 2 = DBCS code page (lead-byte table from the input),
//   3 = UTF-8 (_Mbcurmax 4, code page 65001).
// The string is decoded as codecvt::do_in does: repeatedly, n = min(remaining, chunk). In UTF-8 mode
// every result is checked against an independent strict decoder of the same rules (no overlong forms,
// no surrogates, nothing beyond U+FFFF since the Windows wchar_t is 16-bit); a disagreement aborts.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "stl_mbrtowc.h"

namespace {
// Reference: returns bytes consumed (>0), -1 invalid, -2 incomplete; sets *out.
int ref_utf8(const unsigned char* s, size_t n, unsigned long* out) {
    unsigned char c = s[0];
    if (c < 0x80) { *out = c; return 1; }
    int len;
    unsigned long v;
    if ((c & 0xE0) == 0xC0) { len = 2; v = c & 0x1F; }
    else if ((c & 0xF0) == 0xE0) { len = 3; v = c & 0x0F; }
    else return -1; // 4-byte forms (surrogate pairs) and invalid leads
    for (int i = 1; i < len; ++i) {
        if (static_cast<size_t>(i) >= n) return -2;
        if ((s[i] & 0xC0) != 0x80) return -1;
        v = (v << 6) | (s[i] & 0x3F);
    }
    if ((len == 2 && v < 0x80) || (len == 3 && v < 0x800)) return -1;
    if (v >= 0xD800 && v <= 0xDFFF) return -1;
    *out = v;
    return len;
}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    if (size < 2) return 0;
    const int mode     = data[0] % 4;
    const size_t chunk = data[1] % 8 + 1;
    data += 2;
    size -= 2;

    _Cvtvec cvt{};
    switch (mode) {
    case 0: cvt._Page = 0; cvt._Mbcurmax = 1; cvt._Isclocale = 1; break;
    case 1: cvt._Page = 1252; cvt._Mbcurmax = 1; break;
    case 2: // DBCS: the first 32 bytes are the lead-byte bitmap (as _Getcvt fills it from the code page)
        if (size < 32) return 0;
        cvt._Page = 932; cvt._Mbcurmax = 2;
        memcpy(cvt._Isleadbyte, data, 32);
        data += 32;
        size -= 32;
        break;
    case 3: cvt._Page = 65001; cvt._Mbcurmax = 4; break;
    }

    // Exact-size copy so ASan catches any read past the n bytes the caller allowed.
    std::vector<char> buf(data, data + size);
    size_t pos = 0;
    mbstate_t st{};
    while (pos < size) {
        const size_t n = size - pos < chunk ? size - pos : chunk;
        char* s = buf.data() + pos;
        wchar_t wc = 0;
        const int r = _Mbrtowc(&wc, s, n, &st, &cvt);
        if (mode == 3) {
            unsigned long want = 0;
            int ref = *s ? ref_utf8(reinterpret_cast<const unsigned char*>(s), n, &want) : 0;
            if (ref != r || (r > 0 && static_cast<unsigned long>(wc) != want)) {
                fprintf(stderr, "_Mbrtowc disagrees with strict UTF-8: returned %d (wc U+%04lX), expected %d (U+%04lX)\n",
                    r, static_cast<unsigned long>(wc), ref, want);
                abort();
            }
        }
        if (r == 0) { // null character
            ++pos;
        } else if (r > 0) {
            if (static_cast<size_t>(r) > n) { fprintf(stderr, "_Mbrtowc consumed %d > n=%zu\n", r, n); abort(); }
            pos += r;
        } else if (r == -2) { // partial: codecvt waits for more input; at the end, stop
            if (n == size - pos) break;
            ++pos;
        } else { // invalid: skip one byte and resynchronize
            ++pos;
        }
    }
    return 0;
}

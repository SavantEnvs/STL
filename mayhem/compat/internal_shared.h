// mayhem/compat/internal_shared.h — stand-in for the VC CRT internal header plus the one Win32 API
// stl/src/xmbtowc.cpp calls for non-UTF-8 code pages. MultiByteToWideChar is mocked as a single-byte
// Latin-1 code page (byte -> same code point), which is what the harness's 1-/2-unit code-page modes
// exercise. Only the UTF-8 path (the STL's own decoder) is the code under test.
#pragma once
#include <wchar.h>
#define MB_PRECOMPOSED 0x1
#define MB_ERR_INVALID_CHARS 0x8
#define CP_UTF8 65001
static inline int MultiByteToWideChar(unsigned int, unsigned long, const char* s, int n, wchar_t* out, int cap) {
    if (n <= 0 || cap < 1) return 0;
    *out = (wchar_t) (unsigned char) s[n - 1];
    return 1;
}

// _Mbrtowc is the multibyte->wide decoder the MSVC STL exports from msvcp140 (stl/src/xmbtowc.cpp);
// codecvt<wchar_t, char, mbstate_t>::do_in and the other locale facets call it for every character.
#pragma once
#include <cstddef>
#include <cwchar>
#include <__msvc_xlocinfo_types.hpp>
extern "C" int _Mbrtowc(wchar_t* pwc, const char* s, size_t n, mbstate_t* pst, const _Cvtvec* ploc) noexcept;

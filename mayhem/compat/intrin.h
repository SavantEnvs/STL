// mayhem/compat/intrin.h — MSVC <intrin.h> on clang/Linux: <immintrin.h> plus the MSVC-only
// bit-scan intrinsics vector_algorithms.cpp uses.
#pragma once
#include <immintrin.h>
#include <x86intrin.h>
static inline unsigned char _BitScanForward(unsigned long* i, unsigned long m) {
    if (!(unsigned) m) return 0; *i = (unsigned long) __builtin_ctz((unsigned) m); return 1; }
static inline unsigned char _BitScanReverse(unsigned long* i, unsigned long m) {
    if (!(unsigned) m) return 0; *i = 31ul - (unsigned long) __builtin_clz((unsigned) m); return 1; }
static inline unsigned char _BitScanForward64(unsigned long* i, unsigned long long m) {
    if (!m) return 0; *i = (unsigned long) __builtin_ctzll(m); return 1; }
static inline unsigned char _BitScanReverse64(unsigned long* i, unsigned long long m) {
    if (!m) return 0; *i = 63ul - (unsigned long) __builtin_clzll(m); return 1; }
static inline unsigned int __popcnt(unsigned int v) { return (unsigned int) __builtin_popcount(v); }
static inline unsigned short __popcnt16(unsigned short v) { return (unsigned short) __builtin_popcount(v); }
static inline unsigned long long __popcnt64(unsigned long long v) { return (unsigned long long) __builtin_popcountll(v); }
static inline unsigned long long __ull_rshift(unsigned long long v, int s) { return v >> (s & 63); }

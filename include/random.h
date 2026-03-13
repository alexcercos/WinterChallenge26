#pragma once
#include <bits/stdc++.h>

using namespace std;

uint64_t seed = 0x12345678;

inline uint64_t xorshift32()
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

inline float fast_random()
{
    uint32_t x = uint32_t(xorshift32());
    x = (x >> 9) | 0x3f800000;   // IEEE 754 trick
    float f;
    memcpy(&f, &x, sizeof(float)); // avoid strict-aliasing UB
    return f - 1.0f;
}

inline uint64_t randMod(uint64_t n)
{
    uint64_t x = xorshift32() >> 32;
    uint64_t m = x * n;
    return m >> 32;
}

inline float randFloat()
{
    return float(randMod(65536))/65535.0f;
}

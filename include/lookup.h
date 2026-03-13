#pragma once
#include <bits/stdc++.h>

using namespace std;

constexpr size_t TOTAL_LOOKUP = 100000;

constexpr array<float, TOTAL_LOOKUP> make_sqrt_ln_lookup()
{
    array<float, TOTAL_LOOKUP> arr{};

    for (size_t i = 0; i < TOTAL_LOOKUP; i++)
        arr[i] = sqrtf(logf(i+1));

    return arr;
}

constexpr array<float, TOTAL_LOOKUP> make_inv_sqrt_lookup()
{
    array<float, TOTAL_LOOKUP> arr{};

    for (size_t i = 0; i < TOTAL_LOOKUP; ++i)
        arr[i] = 1.0 / sqrtf(i+1);
    
    return arr;
}

//Works live
constinit array<float, TOTAL_LOOKUP> SQRT_LN_LOOKUP = make_sqrt_ln_lookup();
constinit array<float, TOTAL_LOOKUP> INV_SQRT_LOOKUP = make_inv_sqrt_lookup();
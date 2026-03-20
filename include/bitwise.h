#pragma once
#include <bits/stdc++.h>

using namespace std;

// Check if bit is set
template <typename T>
constexpr bool check_bit(T x, unsigned pos) { 
    return (x >> pos) & T(1); 
}
// Set (turn ON) bit
template <typename T>
constexpr void set_bit(T &x, unsigned pos) { 
    x |= (T(1) << pos); 
}
// Clear (turn OFF) bit
template <typename T>
constexpr void clear_bit(T &x, unsigned pos) {
    x &= ~(T(1) << pos);
}
// Toggle (flip) bit
template <typename T>
constexpr void toggle_bit(T &x, unsigned pos) {
    x ^= (T(1) << pos);
}
// Assign bit to value (0 or 1)
template <typename T>
constexpr void assign_bit(T &x, unsigned pos, bool value) {
    x = (x & ~(T(1) << pos)) | (T(value) << pos);
}
// Get lowest set bit
template <typename T>
constexpr T lowest_set_bit(T x) {
    return x & (-x);
}
// Remove lowest set bit
template <typename T>
constexpr void remove_lowest_set_bit(T &x) {
    x &= (x - 1);
}

inline int select_kth_bit(uint64_t x, int k)
{
    while (k--)
    {
        x &= (x - 1); // remove lowest set bit
    }

    return __builtin_ctzll(x);
}
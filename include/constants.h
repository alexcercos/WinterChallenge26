#pragma once
#include <bits/stdc++.h>

using namespace std;

//TODO remove
#define constinit constexpr

constexpr int MAX_PLAYER_SNAKES = 4;
constexpr int MAX_WIDTH = 44; //Can go out of bounds though
constexpr int MAX_HEIGHT = 24;
constexpr int MAX_TURNS = 200;

constexpr int X_DISP = 10; //Displace in mask lookup position
constexpr int Y_DISP = 64 - MAX_HEIGHT + 8; //Some margin for down-drops
constexpr int GRID_SIZE = 64; //For simmetry purposes

constexpr uint32_t D_UP = 0;     // 00
constexpr uint32_t D_DOWN = 1;   // 01
constexpr uint32_t D_LEFT = 2;   // 10
constexpr uint32_t D_RIGHT = 3;  // 11

constexpr int16_t DX[] = {0, 0, -1, 1};
constexpr int16_t DY[] = {-1, 1, 0, 0};
const string DNAME[] = {"UP","DOWN","LEFT","RIGHT"};

inline uint64_t calc_move(int dx, int dy)
{
    assert(dx!=dy);
    assert(dx<=1);
    assert(dx>=-1);
    assert(dy<=1);
    assert(dy>=-1);
    if (dx < 0) return D_LEFT;
    if (dx > 0) return D_RIGHT;
    if (dy < 0) return D_UP;
    return D_DOWN;
}

inline bool invalid_move(uint32_t prev_move, uint32_t move) { return (prev_move ^ move) == 1U; }
inline bool out_of_bounds(int16_t x, int16_t y) { return (x<0 || x>=GRID_SIZE || y<0 || y>=GRID_SIZE); }

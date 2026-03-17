#pragma once
#include <bits/stdc++.h>

using namespace std;

constexpr int MAX_PLAYER_SNAKES = 4;
constexpr int MAX_WIDTH = 45; //Can go out of bounds though
constexpr int MAX_HEIGHT = 30;
constexpr int MAX_TURNS = 200;

constexpr int X_DISP = 10; //Displace in mask lookup position
constexpr int Y_DISP = 64 - MAX_HEIGHT + 10; //Some margin for down-drops
constexpr int GRID_COLS = 64; //For simmetry purposes

constexpr uint32_t D_UP = 0;     // 00
constexpr uint32_t D_DOWN = 1;   // 01
constexpr uint32_t D_LEFT = 2;   // 10
constexpr uint32_t D_RIGHT = 3;  // 11
constexpr uint32_t ALLOWED_MOVES[4][3] ={
    {0, 2, 3}, //Up
    {1, 2, 3}, //Down
    {0, 1, 2}, //Left
    {0, 1, 3}, //Right
};

constexpr int DX[] = {0, 0, -1, 1};
constexpr int DY[] = {-1, 1, 0, 0};
const string DNAME[] = {"UP","DOWN","LEFT","RIGHT"};

inline uint64_t calc_move(int dx, int dy)
{
    if (dx < 0) return D_LEFT;
    if (dx > 0) return D_RIGHT;
    if (dy < 0) return D_UP;
    return D_DOWN;
}


constexpr uint64_t INITIALIZE_TIME_MCS = 200'000; //Time to initialize mutable lists
constexpr int LIMIT_MOVES = 100; //Maximum simulation moves
constexpr int ROLLING_WINDOW_STEP = 10;
constexpr int TOTAL_RW_STEPS = LIMIT_MOVES/ROLLING_WINDOW_STEP;

//Exponents in score decay (could test e^-hx instead of 1/x^h?)
constexpr float HEURISTIC_MAX_EXP = 1.5f;
constexpr float HEURISTIC_MIN_EXP = 0.5f;

constexpr int MAX_MLIST_ITEMS = 30;
constexpr int MIN_MUTATIONS = 2;
constexpr int MAX_MUTATIONS = 10;
constexpr int MUT_LENGTH = 10; //Limit used to swap/mutate consecutive


//LOOKUPS

//Move preference: each pair should be symmetrical
uint32_t MOVE_PREF_LOOKUP[32][4] = 
{
    {D_RIGHT, D_LEFT, D_DOWN, D_UP}, {D_LEFT, D_RIGHT, D_DOWN, D_UP},
    {D_DOWN, D_UP, D_RIGHT, D_LEFT}, {D_DOWN, D_UP, D_LEFT, D_RIGHT},
    {D_DOWN, D_RIGHT, D_LEFT, D_UP}, {D_DOWN, D_LEFT, D_RIGHT, D_UP},
    {D_RIGHT, D_LEFT, D_UP, D_DOWN}, {D_LEFT, D_RIGHT, D_UP, D_DOWN},
    {D_LEFT, D_DOWN, D_UP, D_RIGHT}, {D_RIGHT, D_DOWN, D_UP, D_LEFT},
    {D_LEFT, D_UP, D_RIGHT, D_DOWN}, {D_RIGHT, D_UP, D_LEFT, D_DOWN},
    {D_DOWN, D_RIGHT, D_UP, D_LEFT}, {D_DOWN, D_LEFT, D_UP, D_RIGHT},
    {D_UP, D_LEFT, D_RIGHT, D_DOWN}, {D_UP, D_RIGHT, D_LEFT, D_DOWN},
    {D_LEFT, D_UP, D_DOWN, D_RIGHT}, {D_RIGHT, D_UP, D_DOWN, D_LEFT},
    {D_RIGHT, D_DOWN, D_LEFT, D_UP}, {D_LEFT, D_DOWN, D_RIGHT, D_UP},
    {D_UP, D_LEFT, D_DOWN, D_RIGHT}, {D_UP, D_RIGHT, D_DOWN, D_LEFT},
    {D_UP, D_DOWN, D_LEFT, D_RIGHT}, {D_UP, D_DOWN, D_RIGHT, D_LEFT},
    //Repeated (biased) -> preference to up moves
    {D_UP, D_LEFT, D_DOWN, D_RIGHT}, {D_UP, D_RIGHT, D_DOWN, D_LEFT},
    {D_UP, D_DOWN, D_LEFT, D_RIGHT}, {D_UP, D_DOWN, D_RIGHT, D_LEFT},
    {D_UP, D_LEFT, D_RIGHT, D_DOWN}, {D_UP, D_RIGHT, D_LEFT, D_DOWN},
    {D_UP, D_LEFT, D_RIGHT, D_DOWN}, {D_UP, D_RIGHT, D_LEFT, D_DOWN},
};

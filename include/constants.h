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

constexpr int LIMIT_MOVES = 100; //Maximum simulation moves
constexpr int ROLLING_WINDOW_STEP = 10;
constexpr int TOTAL_RW_STEPS = LIMIT_MOVES/ROLLING_WINDOW_STEP;
constexpr int TOTAL_STATES = MAX_TURNS + 1; //Includes starting position

constexpr float DECAY_TARGET = 0.02f; // The weight at t=rolling window
constexpr float TERMINAL_SCORE = 20; // Weight of terminal score (added to score)


//Mutation
constexpr int MAX_MLIST_ITEMS = 30;
constexpr uint64_t MIN_MUTATIONS = 1;
constexpr uint64_t MAX_MUTATIONS = 10;

constexpr int MUTATE_FIRST_PROB = 5; //Force mutate first index (all snakes)

constexpr int W_MUTATE_TGT_PW   = 40; // Target close power source
constexpr int W_MUTATE_TAIL     = 25; // Target other own snake tail
constexpr int W_MUTATE_DRIFT    =  8; // Shift target
constexpr int W_MUTATE_MARGIN   =  8; // Shift move margin
constexpr int W_MUTATE_INTERP   =  5; // Insert interpolated move
constexpr int W_MUTATE_SN_SOLID =  4; // Flip snake-as-solid bit
constexpr int W_MUTATE_RANDOM   =  2; // Set random move
constexpr int W_MUTATE_PREF     =  2; // Change move preference
constexpr int W_MUTATE_PW_SOLID =  2; // Flip power-as-solid bit
constexpr int W_MUTATE_DELETE   =  2; // Delete move
constexpr int W_MUTATE_INSERT   =  2; // Insert random move

constexpr int CMUT_MAXDRIFT = 2; //Maximum target drift in either direction
constexpr int CMUT_POW_RANGE = 4; //Range to look for power targets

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
    //Repeated
    {D_UP, D_DOWN, D_LEFT, D_RIGHT}, {D_UP, D_DOWN, D_RIGHT, D_LEFT},
    {D_LEFT, D_UP, D_DOWN, D_RIGHT}, {D_RIGHT, D_UP, D_DOWN, D_LEFT},
    {D_LEFT, D_UP, D_RIGHT, D_DOWN}, {D_RIGHT, D_UP, D_LEFT, D_DOWN},
    {D_DOWN, D_RIGHT, D_LEFT, D_UP}, {D_DOWN, D_LEFT, D_RIGHT, D_UP},
};

constexpr array<array<float, LIMIT_MOVES+1>, TOTAL_RW_STEPS> generate_decay_table()
{
    array<array<float, LIMIT_MOVES+1>, TOTAL_RW_STEPS> table{};
    
    const float lnK = logf(DECAY_TARGET); 

    for (int s = 0; s < TOTAL_RW_STEPS; ++s)
    {
        float horizon = static_cast<float>((s + 1) * ROLLING_WINDOW_STEP);
        
        for (int t = 0; t <= LIMIT_MOVES; ++t)
        {
            // Formula: exp( (t / horizon) * ln(K) )
            // Result: When t=0, exp(0) = 1.0
            // Result: When t=horizon, exp(lnK) = K
            table[s][t] = expf((static_cast<float>(t) / horizon) * lnK);
        }
    }
    return table;
}

// Guaranteed to be initialized at compile-time/load-time
constinit const array<array<float, LIMIT_MOVES+1>, TOTAL_RW_STEPS> DECAY_LOOKUP = generate_decay_table();

#pragma once
#include <bits/stdc++.h>

using namespace std;

//TODO remove
// #define constinit constexpr

constexpr int MAX_PLAYER_SNAKES = 4;
constexpr int MAX_WIDTH = 44; //Can go out of bounds though
constexpr int MAX_HEIGHT = 24;
constexpr int MAX_TURNS = 200;

constexpr int X_DISP = 10; //Displace in mask lookup position
constexpr int Y_DISP = 64 - MAX_HEIGHT - 8; //Some margin for down-drops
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

constexpr int INIT_R_WDW_SIZE = 10; //Amount of simulated turns each step
constexpr int INIT_R_WDW_STEPS = 15; //Rolling window steps, with overlap (half)
constexpr int MAX_MLIST_ITEMS = INIT_R_WDW_SIZE/2 + INIT_R_WDW_SIZE*INIT_R_WDW_STEPS/2; //Maximum simulation moves
constexpr int ADV_R_WDW_SIZE = 6; //Amount of simulated turns each step
constexpr int ADV_R_WDW_STEPS = 4; //Rolling window steps, with overlap (half)
constexpr int ADV_LIMIT_MOVES = ADV_R_WDW_SIZE/2 + ADV_R_WDW_SIZE*ADV_R_WDW_STEPS/2; //Maximum simulation moves
constexpr int TOTAL_STATES = MAX_TURNS + 1; //Includes starting position

constexpr float DECAY_TARGET = 0.001f; // The weight at max move
constexpr float IMMEDIATE_TURN_WEIGHT = 3;

constexpr float TERMINAL_SCORE = 100;
constexpr float LOSSES_SCORE = 1.5f; // Weight of piece loss
constexpr float KILLS_SCORE = 6.0f; // Weight of snake killed
constexpr float SNAKE_LENGTH_FACTOR = 0.03f; // Reduction factor of length^2 of snakes
constexpr float MIN_DISPUTE_VALUE = 0.85f;
constexpr float MAX_DISPUTE_VALUE = 2.5f;
constexpr bool RESET_DISPUTES = false;
constexpr float HEIGHT_BIAS = 0.0f;

//Mutation
constexpr uint64_t MIN_MUTS = 1;
constexpr uint64_t MAX_MUTS = 10;

constexpr int MUTATE_FIRST_PROB = 5; //Force mutate first index (all snakes)

constexpr int W_MUTATE_TGT_PW   = 50; // Target close power source
constexpr int W_MUTATE_TAIL     = 15; // Target other own snake tail
constexpr int W_MUTATE_DRIFT    = 12; // Shift target
constexpr int W_MUTATE_DELETE   = 10; // Delete move
constexpr int W_MUTATE_MARGIN   =  6; // Shift move margin
constexpr int W_MUTATE_RANDOM   =  6; // Set random move
constexpr int W_MUTATE_INTERP   =  6; // Insert interpolated move
constexpr int W_MUTATE_SN_SOLID =  5; // Flip snake-as-solid bit
constexpr int W_MUTATE_PREF     =  4; // Change move preference
constexpr int W_MUTATE_PW_SOLID =  4; // Flip power-as-solid bit

constexpr int W_MUTATE_INSERT   =  6; // Insert random move

constexpr int CMUT_MAXDRIFT = 5; //Maximum target drift in either direction
constexpr int CMUT_POW_RANGE = 4; //Range to look for power targets

//LOOKUPS

//Distance masks for power sources
constexpr uint64_t POW_DIST_MASKS[CMUT_POW_RANGE] =
{
    0x0000000814080000,
    0x0000081422140800,
    0x0008142241221408,
    0x0014224100412214,
};
//Heuristic weights added by being close to target sources (<< score from eating)
constexpr float POW_DIST_H_WEIGHT[CMUT_POW_RANGE] = { 0.1f, 0.05f, 0.025f, 0.01f };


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

template<int _LIMIT>
constexpr array<float, _LIMIT> generate_decay_table()
{
    array<float, _LIMIT> table{};
    
    const float lnK = logf(DECAY_TARGET); 

    for (int t = 0; t < _LIMIT; ++t)
    {
        // Formula: exp( (t / horizon) * ln(K) )
        // Result: When t=0, exp(0) = 1.0
        // Result: When t=horizon, exp(lnK) = K
        table[t] = IMMEDIATE_TURN_WEIGHT * expf((static_cast<float>(t) / (_LIMIT-1)) * lnK);
    }
    
    return table;
}

// Guaranteed to be initialized at compile-time/load-time
constinit const array<float, MAX_MLIST_ITEMS> INI_DECAY_LOOKUP = generate_decay_table<MAX_MLIST_ITEMS>();
constinit const array<float, MAX_MLIST_ITEMS> ADV_DECAY_LOOKUP = generate_decay_table<MAX_MLIST_ITEMS>();

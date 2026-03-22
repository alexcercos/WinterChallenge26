#pragma GCC optimize("Ofast","unroll-all-loops","omit-frame-pointer","inline","unsafe-math-optimizations")
#pragma GCC option("arch=native","tune=native","no-zero-upper") //Enable AVX
#pragma GCC target("avx2")
#include <x86intrin.h> //AVX/SSE Extensions
#include <bits/stdc++.h> //All main STD libraries

using namespace std;
using namespace std::chrono;
// #define NDEBUG

#pragma region configuration
//Mutation weights
constexpr int MUTATE_W_TGT_PW = 50;
constexpr int MUTATE_W_TAIL   = 20;
constexpr int MUTATE_W_DRIFT  = 15;
constexpr int MUTATE_W_MARGIN = 10;
constexpr int MUTATE_W_RANDOM =  5;

//Disputes
constexpr bool RESET_DISPUTES = false;

//Smitsimax
constexpr bool TREE_REUSE   = true;
constexpr int  UCB_MOVES    = 3;    //Moves to perform UCB

//Weights for snake score evaluation
constexpr float GLOBAL_SCORE_WEIGHT = 0.6f; 
constexpr float GLOBAL_HEURISTIC_WEIGHT = 0.1f;
constexpr float LOCAL_HEURISTIC_WEIGHT = 1.0f - GLOBAL_SCORE_WEIGHT - GLOBAL_HEURISTIC_WEIGHT;

//Other
constexpr int CMUT_MARGIN_DRIFT = 8; //Max mutable change in margin
constexpr int CMUT_TARGET_DRIFT = 5; //Max mutable change in target drift

#pragma endregion

#pragma region constants
//Non configurable constants

constexpr int TREE_DEPTH = 3;


//Checks
static_assert(UCB_MOVES<=TREE_DEPTH);
static_assert(LOCAL_HEURISTIC_WEIGHT>=0.0f);
#pragma endregion

//Includes (just those that don't need changes)
#include "include/random.h"
#include "include/state.h"

#pragma region lookups

#ifndef NDEBUG
    #define constinit constexpr
#endif


#pragma endregion

#pragma region mutations

constexpr uint32_t MOVETYPE_TARGET = 0;
constexpr uint32_t MOVETYPE_TAIL = 1;

constexpr int SNAKEMUT_MOVES = 4; //To keep it simple; if >4 pick last

struct SnakeMutable
{
    uint32_t moves[SNAKEMUT_MOVES];
    float snk_heuristic, st_heuristic;

    static constexpr uint32_t MASK_TARGET    = 0x3F; // 6 bits
    static constexpr uint32_t MASK_MOVE_TYPE = 0x01; // 1 bit
    static constexpr uint32_t MASK_MARGIN    = 0x3F; // 6 bits
    static constexpr uint32_t MASK_SNAKE_ID  = 0x03; // 2 bits (only own)
    static constexpr uint32_t MASK_PREF      = 0x1F; // 5 bits
    static constexpr uint32_t MASK_PREF_TH   = 0x07; // 3 bits

    //Shift X = 0
    static constexpr uint32_t SHIFT_Y         = 6;
    static constexpr uint32_t SHIFT_MOVE_TYPE = 12;
    static constexpr uint32_t SHIFT_MARGIN    = 13;
    static constexpr uint32_t SHIFT_SNAKE_ID  = 19;
    static constexpr uint32_t SHIFT_PREF      = 21;
    static constexpr uint32_t SHIFT_PREF_TH   = 26;

    inline uint32_t get_target_x(int idx) const     { assert(idx>=0 && idx<SNAKEMUT_MOVES); return moves[idx] & MASK_TARGET; }
    inline uint32_t get_target_y(int idx) const     { assert(idx>=0 && idx<SNAKEMUT_MOVES); return (moves[idx] >> SHIFT_Y) & MASK_TARGET; }
    inline uint32_t get_move_type(int idx) const    { assert(idx>=0 && idx<SNAKEMUT_MOVES); return (moves[idx] >> SHIFT_MOVE_TYPE) & MASK_MOVE_TYPE; }
    inline uint32_t get_margin(int idx) const       { assert(idx>=0 && idx<SNAKEMUT_MOVES); return (moves[idx] >> SHIFT_MARGIN) & MASK_MARGIN; }
    inline uint32_t get_snake_id(int idx) const     { assert(idx>=0 && idx<SNAKEMUT_MOVES); return (moves[idx] >> SHIFT_SNAKE_ID) & MASK_SNAKE_ID; }
    inline uint32_t get_preference(int idx) const   { assert(idx>=0 && idx<SNAKEMUT_MOVES); return (moves[idx] >> SHIFT_PREF) & MASK_PREF; }
    inline uint32_t get_threshold(int idx) const    { assert(idx>=0 && idx<SNAKEMUT_MOVES); return (moves[idx] >> SHIFT_PREF_TH) & MASK_PREF_TH; }

    inline void set_target_x(int idx, uint32_t v)
        { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (moves[idx] & ~(MASK_TARGET)) | (v & MASK_TARGET); }
    inline void set_target_y(int idx, uint32_t v)
        { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (moves[idx] & ~(MASK_TARGET << SHIFT_Y)) | ((v & MASK_TARGET) << SHIFT_Y); }
    inline void set_move_type(int idx, uint32_t v)
        { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (moves[idx] & ~(MASK_MOVE_TYPE << SHIFT_MOVE_TYPE)) | ((v & MASK_MOVE_TYPE) << SHIFT_MOVE_TYPE); }
    inline void set_margin(int idx, uint32_t v)
        { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (moves[idx] & ~(MASK_MARGIN << SHIFT_MARGIN)) | ((v & MASK_MARGIN) << SHIFT_MARGIN); }
    inline void set_snake_id(int idx, uint32_t v)
        { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (moves[idx] & ~(MASK_SNAKE_ID << SHIFT_SNAKE_ID)) | ((v & MASK_SNAKE_ID) << SHIFT_SNAKE_ID); }
    inline void set_preference(int idx, uint32_t v)
        { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (moves[idx] & ~(MASK_PREF << SHIFT_PREF)) | ((v & MASK_PREF) << SHIFT_PREF); }
    inline void set_threshold(int idx, uint32_t v)
        { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (moves[idx] & ~(MASK_PREF_TH << SHIFT_PREF)) | ((v & MASK_PREF_TH) << SHIFT_PREF_TH); }

    inline void set_random(int idx) { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (xorshift32()&0xffffffff); }

    int GetItemFromMoveTick(const int target_tick) const;
};

int SnakeMutable::GetItemFromMoveTick(const int target_tick) const
{
    int first_tick = 0;
    // Find which item corresponds to the target_tick
    for (int i = 0; i < SNAKEMUT_MOVES; i++)
    {
        int duration = get_margin(i) + 1; 
        if (first_tick + duration > target_tick)
            return i; //Item index

        first_tick += duration;
    }
    return SNAKEMUT_MOVES-1; //Return last as fallback
}

constexpr int CWM1_TGT_PW = MUTATE_W_TGT_PW;
constexpr int CWM2_TAIL   = CWM1_TGT_PW + MUTATE_W_TAIL;
constexpr int CWM3_DRIFT  = CWM2_TAIL   + MUTATE_W_DRIFT;
constexpr int CWM4_MARGIN = CWM3_DRIFT  + MUTATE_W_MARGIN;
constexpr int CWM_TOTAL_W = CWM4_MARGIN + MUTATE_W_RANDOM;

void Mutate(SnakeMutable &sm, const State &state, const int snake_id)
{
    //One mutation
    int idx = randMod(SNAKEMUT_MOVES);
    int mut_type = randMod(CWM_TOTAL_W);
    bool is_player = IsPlayerSnake(snake_id);

    if (mut_type < CWM1_TGT_PW)
    {
        sm.set_random(idx); //Randomize params

        //Selection based on previous index target X
        int prev_x;
        if (idx == 0)
            prev_x = state.snakes[snake_id].body.head_x;
        else
            prev_x = sm.get_target_x(idx-1);
        
        //Pick random nearby target
        int min_x = max(prev_x-CMUT_POW_RANGE, X_DISP);
        int max_x = min(prev_x+CMUT_POW_RANGE, X_DISP+WIDTH-1);

        int range = max_x - min_x + 1;
        
        // Create a bitmask with 'range' number of 1s (safe for up to 64 bits)
        uint64_t valid_cols = ((1ULL << range) - 1);
        range--;
        while (range>0)
        {
            // 1. Pick a random available column from the mask
            int bit_idx = select_kth_bit(valid_cols, randMod(range));
            range--;
            
            int pick_x = min_x + bit_idx;
            
            if (state.power_bitmask[pick_x] != 0)
            {
                int pow_count = __builtin_popcountll(state.power_bitmask[pick_x]);
                int pick_y = select_kth_bit(state.power_bitmask[pick_x], randMod(pow_count));
                
                sm.set_target_x(idx, pick_x);
                sm.set_target_y(idx, pick_y);
                return;
            }
            
            clear_bit(valid_cols, bit_idx); 
        }

        //Select random
        auto [x,y] = powers_list[randMod(powers_list.size())];
        sm.set_target_x(idx, x);
        sm.set_target_y(idx, y);
    }
    else if (mut_type < CWM2_TAIL)
    {
        sm.set_random(idx); //Randomize params
        sm.set_move_type(idx, MOVETYPE_TAIL);

        int total_snakes = is_player ? state.snakes_left : state.rival_snakes_left;
        if (total_snakes==1)
        {
            sm.set_snake_id(idx, snake_id); //Only itself left
            return;
        }
        int target_snk = randMod(total_snakes);
        
        for (int i=0; i<SNAKES_PER_PLAYER; i++)
        {
            if (target_snk==0)
            {
                sm.set_snake_id(idx, i + (is_player ? player_diff : rival_diff));
                return;
            }
            target_snk--;
        }
    }
    else if (mut_type < CWM3_DRIFT)
    {
        int tx = sm.get_target_x(idx);
        int ty = sm.get_target_y(idx);
        tx = clamp(tx + int(randMod(CMUT_TARGET_DRIFT*2+1) - CMUT_TARGET_DRIFT), 0, 63);
        ty = clamp(ty + int(randMod(CMUT_TARGET_DRIFT*2+1) - CMUT_TARGET_DRIFT), 0, 63);
        sm.set_target_x(idx, tx);
        sm.set_target_y(idx, ty);
    }
    else if (mut_type < CWM4_MARGIN)
    {
        // Time Shifting (Margin adjust)
        int margin = sm.get_margin(idx);
        int r = randMod(3);
        if (r == 0)
            sm.set_margin(idx, max(0, margin - 1 - (int)randMod(CMUT_MARGIN_DRIFT)));
        else if (r==1) 
            sm.set_margin(idx, min(63, margin + 1 + (int)randMod(CMUT_MARGIN_DRIFT)));
        else
            sm.set_margin(idx, randMod(64));
    }
    else //Random
    {
        sm.set_random(idx);
    }
}

inline bool PositionSolid(const State &state, int px, int py, bool tail_solid)
{
    if (px < 0 || px >= GRID_SIZE || py < 0 || py >= GRID_SIZE) return true;
    if (check_bit(grid_columns[px], py)) return true;
    if (check_bit(state.cache_snakemask[px], py))
    {
        if (tail_solid) return true;

        for (int s=0; s<MAX_PLAYER_SNAKES*2; s++)
        {
            if (!state.IsSnakeAlive(s)) continue;
            if (px==state.snakes[s].body.tail_x && py == state.snakes[s].body.tail_y)
                return false;
        }
        return true;
    }
    return false;
}

void SetMoveFromMutableItem(State &state, const int snake_id, const int item_id, SnakeMutable &sm)
{
    auto& snake = state.snakes[snake_id];
    int16_t curr_x = snake.body.head_x;
    int16_t curr_y = snake.body.head_y;
    //Extract items
    int32_t target_x = int32_t(sm.get_target_x(item_id));
    int32_t target_y = int32_t(sm.get_target_y(item_id));
    uint32_t move_type = sm.get_move_type(item_id);
    uint32_t target_snake = sm.get_snake_id(item_id);
    uint32_t preference = sm.get_preference(item_id);
    uint32_t pref_th = sm.get_threshold(item_id);

    if (move_type == MOVETYPE_TAIL && state.IsSnakeAlive(target_snake))
    {
        target_x = state.snakes[target_snake].body.tail_x;
        target_y = state.snakes[target_snake].body.tail_y;
        //Override target each move
        sm.set_target_x(item_id, target_x);
        sm.set_target_y(item_id, target_y);
    }
    
    int32_t best_move = -1;
    int best_axis_dist = MAX_TURNS;
    for (int i=0; i<4; i++)
    {
        uint32_t next_move = MOVE_PREF_LOOKUP[preference][i];
        if (invalid_move(snake.body.get_last_move(), next_move))
            continue;
        if (PositionSolid(state, curr_x+DX[next_move], curr_y+DY[next_move], true))
        {
            //Go towards tail in any case
            if (move_type==MOVETYPE_TAIL && (curr_x+DX[next_move]==target_x) && (curr_y+DY[next_move]==target_y))
            {
                best_move = next_move;
                break;
            }
            continue;
        }
        
        //Check if goes closer
        if (abs(target_y - curr_y) > abs(target_y - curr_y - DY[next_move]))
        {
            int mov_diff = abs(target_y - curr_y - DY[next_move]);
            if (best_axis_dist - pref_th > mov_diff)
            {
                best_axis_dist = mov_diff;
                best_move = next_move;
            }
            continue;
        }
        if (abs(target_x - curr_x) > abs(target_x - curr_x - DX[next_move]))
        {
            int mov_diff = abs(target_x - curr_x - DX[next_move]);
            if (best_axis_dist - pref_th > mov_diff)
            {
                best_axis_dist = mov_diff;
                best_move = next_move;
            }
            continue;
        }
        if (best_move<0) //Don't collide
        {
            best_move = next_move;
            continue;
        }
    }

    if (best_move >= 0)
    {
        snake.next_move = best_move;
        return;
    }

    //Retry without tails
    for (int i=0; i<4; i++)
    {
        uint32_t next_move = MOVE_PREF_LOOKUP[preference][i];
        if (invalid_move(snake.body.get_last_move(), next_move))
            continue;
        if (PositionSolid(state, curr_x+DX[next_move], curr_y+DY[next_move], false))
            continue;
        
        //Check if goes closer
        if (abs(target_y - curr_y) > abs(target_y - curr_y - DY[next_move]))
        {
            int mov_diff = abs(target_y - curr_y - DY[next_move]);
            if (best_axis_dist - pref_th > mov_diff)
            {
                best_axis_dist = mov_diff;
                best_move = next_move;
            }
            continue;
        }
        if (abs(target_x - curr_x) > abs(target_x - curr_x - DX[next_move]))
        {
            int mov_diff = abs(target_x - curr_x - DX[next_move]);
            if (best_axis_dist - pref_th > mov_diff)
            {
                best_axis_dist = mov_diff;
                best_move = next_move;
            }
            continue;
        }
        if (best_move<0) //Don't collide
        {
            best_move = next_move;
            continue;
        }
    }

    if (best_move >= 0) //Can eat, go there
    {
        snake.next_move = best_move;
        return;
    }
    //No moves
    snake.next_move = snake.body.get_last_move();
}

#pragma endregion

#pragma region disputes


#pragma endregion

#pragma region adv. HC rollout


#pragma endregion

#pragma region smitsimax


#pragma endregion

#pragma region aux funcs

void ToggleRemovedSnakes(uint64_t (&snk_mask)[GRID_SIZE])
{
    for (int i=0; i<GRID_SIZE; i++)
    {
        grid_columns[i] ^= snk_mask[i];
    }
}

void RemoveOpponentSnakes(State &state, bool is_player, uint64_t (&snk_mask)[GRID_SIZE])
{
    memset(snk_mask, 0, sizeof(snk_mask));
    int16_t rev_dff = is_player ? rival_diff : player_diff;

    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        if (!state.IsSnakeAlive(s+rev_dff)) continue;
        //Add to grid
        state.snakes[s+rev_dff].ToggleMaskFromGrid(snk_mask);
        //Remove from state
        state.KillSnake(s+rev_dff);
    }

    #ifndef NDEBUG //Cannot overlap
    for (int i=0; i<GRID_SIZE; i++)
        assert((grid_columns[i]&snk_mask[i])==0);
    #endif

    ToggleRemovedSnakes(snk_mask);
}

void ExecuteActions(State &state)
{
    //Print heuristic values in command?
}

void TurnExecution(State &state)
{

    //Call function (loop) for AHC rollouts

    ExecuteActions(state);
}


#pragma endregion

int main()
{
    int game_turn = 0;
    State actual_state;

    { //Initialization
        ReadGrid(cin);
        ReadSnakeIds(cin);

        State actual_state;
        actual_state.ReadTurnInputs(cin, false, false);
        
        seed = time(NULL);
    }

    { //Optimize for dispute calculation
        uint64_t cache_snakes[GRID_SIZE];
        RemoveOpponentSnakes(actual_state, true, cache_snakes);

        uint32_t iterations = 0;
        uint32_t time_elapsed = 0;
        while (time_elapsed < FIRST_TURN_MCS)
        {
            time_elapsed = T_DURATION(turn_start, T_NOW);
        }
        ToggleRemovedSnakes(cache_snakes);
    }

    TurnExecution(actual_state);

    while (1)
    {
        { //Init next turn
            game_turn++;
            actual_state.ReadTurnInputs(cin, RESET_DISPUTES);
            actual_state.turn = game_turn;
        }
        
        TurnExecution(actual_state);
    }
}
#pragma once
#include <bits/stdc++.h>

using namespace std;

#include "constants.h"
#include "random.h"
#include "state.h"

constexpr uint32_t MOVETYPE_FIXED = 0;
constexpr uint32_t MOVETYPE_TARGET = 1;
constexpr uint32_t MOVETYPE_TAIL = 2;
constexpr uint32_t MOVETYPE_HEAD = 3;

struct MutableList
{
    uint32_t items[MAX_PLAYER_SNAKES][MAX_MLIST_ITEMS];
    float heuristic; //To store best

    static constexpr uint32_t MASK_TARGET    = 0x3F; // 6 bits
    static constexpr uint32_t MASK_MOVE_TYPE = 0x03; // 2 bits
    static constexpr uint32_t MASK_POWER     = 0x01; // 1 bit
    static constexpr uint32_t MASK_SNAKE     = 0x01; // 1 bit
    static constexpr uint32_t MASK_MARGIN    = 0x0F; // 4 bits
    static constexpr uint32_t MASK_SNAKE_ID  = 0x07; // 3 bits
    static constexpr uint32_t MASK_MOVE      = 0x03; // 2 bits
    static constexpr uint32_t MASK_PREF      = 0x1F; // 5 bits

    //Shift X = 0
    static constexpr uint32_t SHIFT_Y         = 6;
    static constexpr uint32_t SHIFT_MOVE_TYPE = 12;
    static constexpr uint32_t SHIFT_POWER     = 14;
    static constexpr uint32_t SHIFT_SNAKE     = 15;
    static constexpr uint32_t SHIFT_MARGIN    = 16;
    static constexpr uint32_t SHIFT_SNAKE_ID  = 20;
    static constexpr uint32_t SHIFT_MOVE      = 23;
    static constexpr uint32_t SHIFT_PREF      = 25;

    inline uint32_t get_target_x(int snk, int idx) const     { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return items[snk][idx] & MASK_TARGET; }
    inline uint32_t get_target_y(int snk, int idx) const     { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_Y) & MASK_TARGET; }
    inline uint32_t get_move_type(int snk, int idx) const    { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_MOVE_TYPE) & MASK_MOVE_TYPE; }
    inline bool     get_power_solid(int snk, int idx) const  { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_POWER) & MASK_POWER; }
    inline bool     get_snake_solid(int snk, int idx) const  { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_SNAKE) & MASK_SNAKE; }
    inline uint32_t get_margin(int snk, int idx) const       { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_MARGIN) & MASK_MARGIN; }
    inline uint32_t get_snake_id(int snk, int idx) const     { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_SNAKE_ID) & MASK_SNAKE_ID; }
    inline uint32_t get_move(int snk, int idx) const         { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_MOVE) & MASK_MOVE; }
    inline uint32_t get_preference(int snk, int idx) const   { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_PREF) & MASK_PREF; }

    inline void set_target_x(int snk, int idx, uint32_t v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_TARGET)) | (v & MASK_TARGET); }
    inline void set_target_y(int snk, int idx, uint32_t v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_TARGET << SHIFT_Y)) | ((v & MASK_TARGET) << SHIFT_Y); }
    inline void set_move_type(int snk, int idx, uint32_t v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_MOVE_TYPE << SHIFT_MOVE_TYPE)) | ((v & MASK_MOVE_TYPE) << SHIFT_MOVE_TYPE); }
    inline void set_power_solid(int snk, int idx, bool v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_POWER << SHIFT_POWER)) | ((static_cast<uint32_t>(v) & MASK_POWER) << SHIFT_POWER); }
    inline void set_snake_solid(int snk, int idx, bool v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_SNAKE << SHIFT_SNAKE)) | ((static_cast<uint32_t>(v) & MASK_SNAKE) << SHIFT_SNAKE); }
    inline void set_margin(int snk, int idx, uint32_t v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_MARGIN << SHIFT_MARGIN)) | ((v & MASK_MARGIN) << SHIFT_MARGIN); }
    inline void set_snake_id(int snk, int idx, uint32_t v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_SNAKE_ID << SHIFT_SNAKE_ID)) | ((v & MASK_SNAKE_ID) << SHIFT_SNAKE_ID); }
    inline void set_move(int snk, int idx, uint32_t v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_MOVE << SHIFT_MOVE)) | ((v & MASK_MOVE) << SHIFT_MOVE); }
    inline void set_preference(int snk, int idx, uint32_t v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_PREF << SHIFT_PREF)) | ((v & MASK_PREF) << SHIFT_PREF); }
    
    inline void set_random(int snk, int idx) { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (xorshift32()&0xffffffff); }

    void RemoveLastMove();
    void InitializeRandom();
    int GetItemFromMoveTick(const int snk, const int target_tick, int &first_tick) const;

    inline void MutateRandom(int snk, int idx);
    inline void MutateDrift(int snk, int idx);
    inline void MutateMargin(int snk, int idx);
    inline void MutatePreference(int snk, int idx);
    inline void MutateSnakeSolid(int snk, int idx);
    inline void MutatePowerSolid(int snk, int idx);
    inline void MutateDelete(int snk, int idx);
    inline void MutateInsert(int snk, int idx);
    inline void MutateInterpolate(int snk, int idx);
    inline void MutateTargetPower(int snk, int idx, bool is_player, const State &state);
    inline void MutateTargetSnakeTail(int snk, int idx, bool is_player, const State &state);
};

void MutableList::RemoveLastMove()
{
    for (int s=0; s<MAX_PLAYER_SNAKES; s++)
    {
        uint32_t margin = get_margin(s, 0);

        if (margin<1) //No moves left, displace list
        {
            for (int i=0; i<MAX_MLIST_ITEMS-1; i++)
                items[s][i] = items[s][i+1];
            set_random(s, MAX_MLIST_ITEMS-1);
        }
        else
        {
            set_margin(s, 0, margin-1);
        }
    }
}

void MutableList::InitializeRandom()
{
    for (int s=0; s<MAX_PLAYER_SNAKES; s++)
    {
        for (int i=0; i<MAX_MLIST_ITEMS; i++)
            set_random(s, i);
    }
}

//Returns item index with move, and first tick of the move item
int MutableList::GetItemFromMoveTick(const int snk, const int target_tick, int &first_tick) const
{
    first_tick = 0;
    // Find which item corresponds to the target_tick
    for (int i = 0; i < MAX_MLIST_ITEMS; i++)
    {
        int duration = get_margin(snk, i) + 1; 
        if (first_tick + duration > target_tick || i == MAX_MLIST_ITEMS - 1)
            return i; //Item index

        first_tick += duration;
    }
    return MAX_MLIST_ITEMS-1; //Return last as fallback
}

void MutableList::MutateRandom(int snk, int idx)
{
    set_random(snk, idx);
}

void MutableList::MutateDrift(int snk, int idx)
{
    int tx = get_target_x(snk, idx);
    int ty = get_target_y(snk, idx);
    tx = clamp(tx + int(randMod(CMUT_MAXDRIFT*2+1) - CMUT_MAXDRIFT), 0, 63);
    ty = clamp(ty + int(randMod(CMUT_MAXDRIFT*2+1) - CMUT_MAXDRIFT), 0, 63);
    set_target_x(snk, idx, tx);
    set_target_y(snk, idx, ty);
}

void MutableList::MutateMargin(int snk, int idx)
{
    // Time Shifting (Margin adjust)
    int margin = get_margin(snk, idx);
    if (margin > 0 && (randMod(2) == 0))
        set_margin(snk, idx, margin - 1);
    else if (margin < 15) 
        set_margin(snk, idx, margin + 1);
    else
        set_margin(snk, idx, randMod(16));
}

void MutableList::MutatePreference(int snk, int idx)
{
    uint32_t pref = randMod(32);
    set_preference(snk, idx, pref);
    //Update move too
    set_move(snk, idx, MOVE_PREF_LOOKUP[pref][0]);
}

void MutableList::MutateSnakeSolid(int snk, int idx)
{
    set_snake_solid(snk, idx, randMod(2));
}

void MutableList::MutatePowerSolid(int snk, int idx)
{
    set_power_solid(snk, idx, randMod(2));
}

void MutableList::MutateDelete(int snk, int idx)
{
    for (int k = idx; k < MAX_MLIST_ITEMS - 1; k++)
    {
        items[snk][k] = items[snk][k+1];
    }
    // Randomize last
    set_random(snk, MAX_MLIST_ITEMS - 1);
}

void MutableList::MutateInsert(int snk, int idx)
{
    if (idx >= MAX_MLIST_ITEMS - 1) 
    {
        //Fallback, cannot insert at end
        set_random(snk, idx);
        return;
    }
    
    //Insert random
    // Shift array to the right
    for (int k = MAX_MLIST_ITEMS - 1; k > idx; k--)
        items[snk][k] = items[snk][k-1];
    
    set_random(snk, idx);
}

void MutableList::MutateInterpolate(int snk, int idx)
{
    if (idx >= MAX_MLIST_ITEMS - 1) 
    {
        //Fallback
        set_random(snk, idx);
        return;
    }

    // Shift array to the right
    for (int k = MAX_MLIST_ITEMS - 1; k > idx; k--)
        items[snk][k] = items[snk][k-1];

    // Split the margin to create a waypoint
    uint32_t next_margin = get_margin(snk, idx + 1);
    if (next_margin > 0)
    {
        uint32_t half = next_margin / 2;
        set_margin(snk, idx + 1, next_margin - half);
        set_margin(snk, idx, half);
        
        // Drift the target of the new inserted waypoint slightly
        int tx = get_target_x(snk, idx);
        int ty = get_target_y(snk, idx);
        set_target_x(snk, idx, clamp(tx + int(randMod(CMUT_MAXDRIFT*2+1) - CMUT_MAXDRIFT), 0, 63));
        set_target_y(snk, idx, clamp(ty + int(randMod(CMUT_MAXDRIFT*2+1) - CMUT_MAXDRIFT), 0, 63));
    }
    else
    {
        set_random(snk, idx); // Fallback if margin was 0
    }
}

void MutableList::MutateTargetPower(int snk, int idx, bool is_player, const State &state)
{
    set_random(snk, idx); //Randomize params
    int real_snake_id = snk + (is_player ? player_diff : rival_diff);

    //Selection based on previous index target X
    int prev_x;
    if (idx == 0)
        prev_x = state.snakes[real_snake_id].body.head_x;
    else
        prev_x = get_target_x(snk, idx-1);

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
            
            set_target_x(snk, idx, pick_x);
            set_target_y(snk, idx, pick_y);
            return;
        }
        
        clear_bit(valid_cols, bit_idx); 
    }

    //Select random
    auto [x,y] = powers_list[randMod(powers_list.size())];
    set_target_x(snk, idx, x);
    set_target_y(snk, idx, y);
}

void MutableList::MutateTargetSnakeTail(int snk, int idx, bool is_player, const State &state)
{
    int real_snake_id = snk + (is_player ? player_diff : rival_diff);

    set_move_type(snk, idx, MOVETYPE_TAIL);
    
    int total_snakes = is_player ? state.snakes_left : state.rival_snakes_left;
    if (total_snakes==1)
    {
        set_snake_id(snk, idx, real_snake_id); //Only itself left
        return;
    }
    int target_snk = randMod(total_snakes);
    
    for (int i=0; i<MAX_PLAYER_SNAKES*2; i++)
    {
        if (IsPlayerSnake(i) != is_player) continue;
        if (target_snk==0)
        {
            set_snake_id(snk, idx, i);
            return;
        }
        target_snk--;
    }
}


//Cummulative mutation weights (for if-else)
constexpr int CWM1_TGT_PW   =               + W_MUTATE_TGT_PW;
constexpr int CWM2_TAIL     = CWM1_TGT_PW   + W_MUTATE_TAIL;
constexpr int CWM3_DRIFT    = CWM2_TAIL     + W_MUTATE_DRIFT;
constexpr int CWM4_MARGIN   = CWM3_DRIFT    + W_MUTATE_MARGIN;
constexpr int CWM5_INTERP   = CWM4_MARGIN   + W_MUTATE_INTERP;
constexpr int CWM6_SN_SOLID = CWM5_INTERP   + W_MUTATE_SN_SOLID;
constexpr int CWM7_RANDOM   = CWM6_SN_SOLID + W_MUTATE_RANDOM;
constexpr int CWM8_PREF     = CWM7_RANDOM   + W_MUTATE_PREF;
constexpr int CWM9_PW_SOLID = CWM8_PREF     + W_MUTATE_PW_SOLID;
constexpr int CWM10_DELETE  = CWM9_PW_SOLID + W_MUTATE_DELETE;
constexpr int CWM_TOTAL_W   = CWM10_DELETE  + W_MUTATE_INSERT;

void PerformMutation(const State &state, bool is_player, MutableList &move_list, int s, int item)
{
    int mut_type = randMod(CWM_TOTAL_W);
    assert(s>=0 && s<MAX_PLAYER_SNAKES);
    assert(item<MAX_MLIST_ITEMS);

    if (mut_type < CWM1_TGT_PW)
        move_list.MutateTargetPower(s, item, is_player, state);
    else if (mut_type < CWM2_TAIL)
        move_list.MutateTargetSnakeTail(s, item, is_player, state);
    else if (mut_type < CWM3_DRIFT)
        move_list.MutateDrift(s, item);
    else if (mut_type < CWM4_MARGIN)
        move_list.MutateMargin(s, item);
    else if (mut_type < CWM5_INTERP)
        move_list.MutateInterpolate(s, item);
    else if (mut_type < CWM6_SN_SOLID)
        move_list.MutateSnakeSolid(s, item);
    else if (mut_type < CWM7_RANDOM)
        move_list.MutateRandom(s, item);
    else if (mut_type < CWM8_PREF)
        move_list.MutatePreference(s, item);
    else if (mut_type < CWM9_PW_SOLID)
        move_list.MutatePowerSolid(s, item);
    else if (mut_type < CWM10_DELETE)
        move_list.MutateDelete(s, item);
    else // INSERT
        move_list.MutateInsert(s, item);
}

//max move inclusive
void Mutate(const State &state, bool is_player, MutableList &move_list, int mut_amount, int max_move, int min_move=0)
{
    if (min_move==0 && randMod(100)<MUTATE_FIRST_PROB)
    {
        for (int i=0; i<SNAKES_PER_PLAYER; i++)
            PerformMutation(state, is_player, move_list, i, 0);
    }

    for (int m = 0; m < mut_amount; m++)
    {
        int s = randMod(SNAKES_PER_PLAYER);
        int target_tick = min_move + randMod(max_move-min_move+1);

        int current_tick = 0;
        int selected_item = move_list.GetItemFromMoveTick(s, target_tick, current_tick);
        PerformMutation(state, is_player, move_list, s, selected_item);
    }
}

void MutateInitialOpt(const State &state, bool is_player, MutableList &move_list, int mut_amount, int max_move, int min_move=0)
{
    for (int m = 0; m < mut_amount; m++)
    {
        int s = randMod(SNAKES_PER_PLAYER);
        int target_tick = min_move + randMod(max_move-min_move+1);

        int current_tick = 0;
        int item = move_list.GetItemFromMoveTick(s, target_tick, current_tick);
        
        int mut_type = randMod(100);
        assert(s>=0 && s<MAX_PLAYER_SNAKES);
        assert(item<MAX_MLIST_ITEMS);

        if (mut_type < 50)
            move_list.MutateTargetPower(s, item, is_player, state);
        else if (mut_type < 75)
            move_list.MutateTargetSnakeTail(s, item, is_player, state);
        else if (mut_type < 85)
            move_list.MutateDrift(s, item);
        else if (mut_type < 88)
            move_list.MutateInterpolate(s, item);
        else if (mut_type < 92)
            move_list.MutateDelete(s, item);
        else if (mut_type < 95)
            move_list.MutateMargin(s, item);
        else
        {
            move_list.MutateRandom(s, item);
            //Force target
            move_list.set_move_type(s, item, MOVETYPE_TARGET);
        }
    }
}

//Invert mutable list left/right moves
MutableList InvertMutableList(const MutableList &move_list)
{
    MutableList inverted = move_list;

    for (int s=0; s<MAX_PLAYER_SNAKES; s++)
    {
        for (int m=0; m<MAX_MLIST_ITEMS; m++)
        {
            //Invert snake ref
            uint32_t snake_id = inverted.get_snake_id(s, m);
            inverted.set_snake_id(s, m, (snake_id+SNAKES_PER_PLAYER)%(SNAKES_PER_PLAYER * 2));
    
            //Invert fixed move
            uint32_t move = inverted.get_move(s, m);
            if (move == D_LEFT)       inverted.set_move(s, m, D_RIGHT);
            else if (move == D_RIGHT) inverted.set_move(s, m, D_LEFT);
    
            //Invert target X
            uint32_t tx = inverted.get_target_x(s, m);
            inverted.set_target_x(s, m, 63 - tx);
    
            //Invert move preference
            uint32_t pref = inverted.get_preference(s, m);
            inverted.set_preference(s, m, pref^1U);
        }
    }

    return inverted;
}

void SplitListAtMove(MutableList &move_list, int m)
{
    for (int s=0; s<MAX_PLAYER_SNAKES; s++)
    {
        int first_tick;
        int item = move_list.GetItemFromMoveTick(s, m, first_tick);

        //Split item
        if(first_tick==m) continue;
        assert(item<MAX_MLIST_ITEMS-1);

        //Displace items
        for (int k = MAX_MLIST_ITEMS - 1; k > item; k--)
            move_list.items[s][k] = move_list.items[s][k-1];

        //Set margins
        uint32_t margin = move_list.get_margin(s, item);
        assert(m-first_tick>0);
        uint32_t new_margin = uint32_t(m-first_tick);
        move_list.set_margin(s, item, new_margin-1);
        move_list.set_margin(s, item+1, margin-new_margin);
    }
}

inline bool PositionSolid(const State &state, int px, int py, bool power_solid, bool snake_solid)
{
    if (px < 0 || px >= GRID_SIZE || py < 0 || py >= GRID_SIZE) return true;
    if (check_bit(grid_columns[px], py)) return true;
    if (power_solid && check_bit(state.power_bitmask[px], py)) return true;
    if (snake_solid && check_bit(state.cache_snakemask[px], py)) return true;
    return false;
}

void SetMoveFromMutableItem(State &state, const int snake_id, const int item_id, MutableList &move_list)
{
    //Override targets for power mutations
    int ms_i = snake_id % SNAKES_PER_PLAYER; //Snake ID of individual player

    //Move margin checked outside
    auto& snake = state.snakes[snake_id];
    int16_t curr_x = snake.body.head_x;
    int16_t curr_y = snake.body.head_y;
    //Extract items
    int32_t target_x = int32_t(move_list.get_target_x(ms_i, item_id));
    int32_t target_y = int32_t(move_list.get_target_y(ms_i, item_id));
    uint32_t move_type = move_list.get_move_type(ms_i, item_id);
    bool     pow_solid = move_list.get_power_solid(ms_i, item_id);
    bool     snk_solid = move_list.get_snake_solid(ms_i, item_id);
    uint32_t target_snake = move_list.get_snake_id(ms_i, item_id);
    uint32_t next_move = move_list.get_move(ms_i, item_id);
    uint32_t preference = move_list.get_preference(ms_i, item_id);

    //Set target
    switch (move_type)
    {
        case MOVETYPE_HEAD:
        {
            if (!state.IsSnakeAlive(target_snake)) break;
            
            target_x = state.snakes[target_snake].body.head_x;
            target_y = state.snakes[target_snake].body.head_y;
            //Override target each move
            move_list.set_target_x(ms_i, item_id, target_x);
            move_list.set_target_y(ms_i, item_id, target_y);
            break;
        }
        case MOVETYPE_TAIL:
        {
            if (!state.IsSnakeAlive(target_snake)) break;

            target_x = state.snakes[target_snake].body.tail_x;
            target_y = state.snakes[target_snake].body.tail_y;
            //Override target each move
            move_list.set_target_x(ms_i, item_id, target_x);
            move_list.set_target_y(ms_i, item_id, target_y);
            break;
        }
        case MOVETYPE_FIXED:
        {
            if (invalid_move(snake.body.get_last_move(), next_move))
            {
                //Force to pick first valid move (all have diff 1)
                target_x = curr_x;
                target_y = curr_y;
                break;
            }
            if (PositionSolid(state, curr_x+DX[next_move], curr_y+DY[next_move], pow_solid, snk_solid))
                break;
            //Valid move, return
            snake.next_move = next_move;
            //Override target each move
            move_list.set_target_x(ms_i, item_id, curr_x+DX[next_move]);
            move_list.set_target_y(ms_i, item_id, curr_y+DY[next_move]);
            return;
        }
    }

    int32_t best_move = -1;
    for (int i=0; i<4; i++)
    {
        next_move = MOVE_PREF_LOOKUP[preference][i];
        if (invalid_move(snake.body.get_last_move(), next_move))
            continue;
        if (PositionSolid(state, curr_x+DX[next_move], curr_y+DY[next_move], pow_solid, snk_solid))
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
            snake.next_move = next_move;
            return;
        }
        if (abs(target_x - curr_x) > abs(target_x - curr_x - DX[next_move]))
        {
            snake.next_move = next_move;
            return;
        }
        if (best_move<0)
            best_move = next_move;
    }

    if (best_move >= 0)
    {
        snake.next_move = best_move;
        return;
    }

    //If no move, retest with power as not solid

    if (!pow_solid)
    {
        snake.next_move = snake.body.get_last_move();
        return; //No moves
    }
    for (int i=0; i<4; i++)
    {
        next_move = MOVE_PREF_LOOKUP[preference][i];
        if (invalid_move(snake.body.get_last_move(), next_move))
            continue;
        if (PositionSolid(state, curr_x+DX[next_move], curr_y+DY[next_move], false, snk_solid))
        {
            //Check if tail
            if (snk_solid && (best_move<0))
            {
                for (int s=0; s<MAX_PLAYER_SNAKES*2; s++)
                {
                    if (!state.IsSnakeAlive(s)) continue;
                    int16_t tx = state.snakes[s].body.tail_x;
                    int16_t ty = state.snakes[s].body.tail_y;
                    if ((tx==curr_x+DX[next_move]) && (ty==curr_y+DY[next_move]))
                        best_move = next_move;
                }
            }
            continue;
        }
        
        //Check if goes closer
        if (abs(target_y - curr_y) > abs(target_y - curr_y - DY[next_move]))
        {
            snake.next_move = next_move;
            return;
        }
        if (abs(target_x - curr_x) > abs(target_x - curr_x - DX[next_move]))
        {
            snake.next_move = next_move;
            return;
        }
        if (best_move<0)
            best_move = next_move;
    }

    if (best_move >= 0) //Can eat, go there
    {
        snake.next_move = best_move;
        return;
    }
    //No moves
    snake.next_move = snake.body.get_last_move();
}

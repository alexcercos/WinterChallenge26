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
    static constexpr uint32_t MASK_GREEDY    = 0x01; // 1 bit
    static constexpr uint32_t MASK_MARGIN    = 0x0F; // 4 bits
    static constexpr uint32_t MASK_SNAKE_ID  = 0x07; // 3 bits
    static constexpr uint32_t MASK_MOVE      = 0x03; // 2 bits
    static constexpr uint32_t MASK_PREF      = 0x1F; // 5 bits

    //Shift X = 0
    static constexpr uint32_t SHIFT_Y         = 6;
    static constexpr uint32_t SHIFT_MOVE_TYPE = 12;
    static constexpr uint32_t SHIFT_POWER     = 14;
    static constexpr uint32_t SHIFT_GREEDY    = 15;
    static constexpr uint32_t SHIFT_MARGIN    = 16;
    static constexpr uint32_t SHIFT_SNAKE_ID  = 20;
    static constexpr uint32_t SHIFT_MOVE      = 23;
    static constexpr uint32_t SHIFT_PREF      = 25;

    inline uint32_t get_target_x(int snk, int idx) const     { return items[snk][idx] & MASK_TARGET; }
    inline uint32_t get_target_y(int snk, int idx) const     { return (items[snk][idx] >> SHIFT_Y) & MASK_TARGET; }
    inline uint32_t get_move_type(int snk, int idx) const    { return (items[snk][idx] >> SHIFT_MOVE_TYPE) & MASK_MOVE_TYPE; }
    inline bool     get_power_solid(int snk, int idx) const  { return (items[snk][idx] >> SHIFT_POWER) & MASK_POWER; }
    inline bool     get_greedy(int snk, int idx) const       { return (items[snk][idx] >> SHIFT_GREEDY) & MASK_GREEDY; }
    inline uint32_t get_margin(int snk, int idx) const       { return (items[snk][idx] >> SHIFT_MARGIN) & MASK_MARGIN; }
    inline uint32_t get_snake_id(int snk, int idx) const     { return (items[snk][idx] >> SHIFT_SNAKE_ID) & MASK_SNAKE_ID; }
    inline uint32_t get_move(int snk, int idx) const         { return (items[snk][idx] >> SHIFT_MOVE) & MASK_MOVE; }
    inline uint32_t get_preference(int snk, int idx) const   { return (items[snk][idx] >> SHIFT_PREF) & MASK_PREF; }

    inline void set_target_x(int snk, int idx, uint32_t v)
        { items[snk][idx] = (items[snk][idx] & ~(MASK_TARGET)) | (v & MASK_TARGET); }
    inline void set_target_y(int snk, int idx, uint32_t v)
        { items[snk][idx] = (items[snk][idx] & ~(MASK_TARGET << SHIFT_Y)) | ((v & MASK_TARGET) << SHIFT_Y); }
    inline void set_move_type(int snk, int idx, uint32_t v)
        { items[snk][idx] = (items[snk][idx] & ~(MASK_MOVE_TYPE << SHIFT_MOVE_TYPE)) | ((v & MASK_MOVE_TYPE) << SHIFT_MOVE_TYPE); }
    inline void set_power_solid(int snk, int idx, bool v)
        { items[snk][idx] = (items[snk][idx] & ~(MASK_POWER << SHIFT_POWER)) | ((static_cast<uint32_t>(v) & MASK_POWER) << SHIFT_POWER); }
    inline void set_greedy(int snk, int idx, bool v)
        { items[snk][idx] = (items[snk][idx] & ~(MASK_GREEDY << SHIFT_GREEDY)) | ((static_cast<uint32_t>(v) & MASK_GREEDY) << SHIFT_GREEDY); }
    inline void set_margin(int snk, int idx, uint32_t v)
        { items[snk][idx] = (items[snk][idx] & ~(MASK_MARGIN << SHIFT_MARGIN)) | ((v & MASK_MARGIN) << SHIFT_MARGIN); }
    inline void set_snake_id(int snk, int idx, uint32_t v)
        { items[snk][idx] = (items[snk][idx] & ~(MASK_SNAKE_ID << SHIFT_SNAKE_ID)) | ((v & MASK_SNAKE_ID) << SHIFT_SNAKE_ID); }
    inline void set_move(int snk, int idx, uint32_t v)
        { items[snk][idx] = (items[snk][idx] & ~(MASK_MOVE << SHIFT_MOVE)) | ((v & MASK_MOVE) << SHIFT_MOVE); }
    inline void set_preference(int snk, int idx, uint32_t v)
        { items[snk][idx] = (items[snk][idx] & ~(MASK_PREF << SHIFT_PREF)) | ((v & MASK_PREF) << SHIFT_PREF); }
    
    inline void set_random(int snk, int idx) { items[snk][idx] = (xorshift32()&0xffffffff); }

    void RemoveLastMove();
    void InitializeRandom();
    int GetItemFromMoveTick(const int snk, const int target_tick, int &first_tick) const;

    inline void MutateRandom(int snk, int idx);
    inline void MutateDrift(int snk, int idx);
    inline void MutateMargin(int snk, int idx);
    inline void MutatePreference(int snk, int idx);
    inline void MutateGreedy(int snk, int idx);
    inline void MutatePowerSolid(int snk, int idx);
    inline void MutateDelete(int snk, int idx);
    inline void MutateInsert(int snk, int idx);
    inline void MutateInterpolate(int snk, int idx);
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
}

void MutableList::MutatePreference(int snk, int idx)
{
    uint32_t pref = randMod(32);
    set_preference(snk, idx, pref);
    //Update move too
    set_move(snk, idx, MOVE_PREF_LOOKUP[pref][0]);
}

void MutableList::MutateGreedy(int snk, int idx)
{
    bool greedy = get_greedy(snk, idx);
    set_greedy(snk, idx, !greedy);
}

void MutableList::MutatePowerSolid(int snk, int idx)
{
    bool pw_solid = get_power_solid(snk, idx);
    set_power_solid(snk, idx, !pw_solid);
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


//Cummulative mutation weights (for if-else)
constexpr int CWM1_RANDOM   =                 W_MUTATE_RANDOM;
constexpr int CWM2_DRIFT    = CWM1_RANDOM   + W_MUTATE_DRIFT;
constexpr int CWM3_MARGIN   = CWM2_DRIFT    + W_MUTATE_MARGIN;
constexpr int CWM4_PREF     = CWM3_MARGIN   + W_MUTATE_PREF;
constexpr int CWM5_GREEDY   = CWM4_PREF     + W_MUTATE_GREEDY;
constexpr int CWM6_PW_SOLID = CWM5_GREEDY   + W_MUTATE_PW_SOLID;
constexpr int CWM7_DELETE   = CWM6_PW_SOLID + W_MUTATE_DELETE;
constexpr int CWM8_INSERT   = CWM7_DELETE   + W_MUTATE_INSERT;
constexpr int CWM_TOTAL_W   = CWM8_INSERT   + W_MUTATE_INTERP;

void PerformMutation(MutableList &move_list, int s, int item)
{
    int mut_type = randMod(CWM_TOTAL_W);

    if (mut_type < CWM1_RANDOM)
        move_list.MutateRandom(s, item);
    else if (mut_type < CWM2_DRIFT)
        move_list.MutateDrift(s, item);
    else if (mut_type < CWM3_MARGIN)
        move_list.MutateMargin(s, item);
    else if (mut_type < CWM4_PREF)
        move_list.MutatePreference(s, item);
    else if (mut_type < CWM5_GREEDY)
        move_list.MutateGreedy(s, item);
    else if (mut_type < CWM6_PW_SOLID)
        move_list.MutatePowerSolid(s, item);
    else if (mut_type < CWM7_DELETE)
        move_list.MutateDelete(s, item);
    else if (mut_type < CWM8_INSERT)
        move_list.MutateInsert(s, item);
    else // INTERP
        move_list.MutateInterpolate(s, item);
}

int Mutate(MutableList &move_list, int mut_amount, int move_limit)
{
    int lowest_real_tick = move_limit;

    if (randMod(100)<MUTATE_FIRST_PROB)
    {
        for (int i=0; i<SNAKES_PER_PLAYER; i++)
            PerformMutation(move_list, i, 0);
        lowest_real_tick = 0;
    }

    for (int m = 0; m < mut_amount; m++)
    {
        int s = randMod(SNAKES_PER_PLAYER);
        int target_tick = randMod(move_limit);

        int current_tick = 0;
        int selected_item = move_list.GetItemFromMoveTick(s, target_tick, current_tick);

        if (current_tick < lowest_real_tick)
            lowest_real_tick = current_tick;

        // Find which item corresponds to the target_tick
        for (int i = 0; i < MAX_MLIST_ITEMS; i++)
        {
            int duration = move_list.get_margin(s, i) + 1; 
            if (current_tick + duration > target_tick || i == MAX_MLIST_ITEMS - 1)
            {
                selected_item = i;
                if (current_tick < lowest_real_tick)
                    lowest_real_tick = current_tick;
                break;
            }
            current_tick += duration;
        }

        PerformMutation(move_list, s, selected_item);
    }

    return lowest_real_tick;
}

//Invert mutable list left/right moves
MutableList InvertMutableList(const MutableList &move_list)
{
    MutableList inverted = move_list;

    for (int s=0; s<MAX_PLAYER_SNAKES; s++)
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

    return inverted;
}

inline bool PositionSolid(const State &state, int px, int py, bool power_solid)
{
    if (px < 0 || px >= 64 || py < 0 || py >= 64) return true;
    uint64_t solid_mask = grid_columns[px] | state.all_snake_bitmask[px];
    if (power_solid) solid_mask |= state.power_bitmask[px];
    
    return (solid_mask >> py) & 1ULL;
}

bool OverrideBounds(Snake &snake, int16_t x, int16_t y)
{
    if (x < BOUND_LIMIT)
    {
        if (!invalid_move(snake.last_direction, D_RIGHT))
            snake.next_direction = D_RIGHT;
        else
        snake.next_direction = (y > 32) ? D_UP : D_DOWN;
        return true;
    }
    if (x >= GRID_COLS - BOUND_LIMIT)
    {
        if (!invalid_move(snake.last_direction, D_LEFT))
            snake.next_direction = D_LEFT;
        else
            snake.next_direction = (y > 32) ? D_UP : D_DOWN;
        return true;
    }
    if (y < BOUND_LIMIT)
    {
        if (!invalid_move(snake.last_direction, D_DOWN))
            snake.next_direction = D_DOWN;
        else
            snake.next_direction = (x > GRID_COLS/2) ? D_LEFT : D_RIGHT;
        return true;
    }
    if (y >= 64 - BOUND_LIMIT)
    {
        if (!invalid_move(snake.last_direction, D_UP))
            snake.next_direction = D_UP;
        else
            snake.next_direction = (x > GRID_COLS/2) ? D_LEFT : D_RIGHT;
        return true;
    }

    return false;
}

void SetMoveFromMutableItem(State &state, const int snake_id, const int item_id, const MutableList &move_list)
{
    //Move margin checked outside
    auto& snake = state.snakes[snake_id];
    int16_t curr_x = snake.body.head_x;
    int16_t curr_y = snake.body.head_y;
    //Extract items
    int32_t target_x = int32_t(move_list.get_target_x(snake_id, item_id));
    int32_t target_y = int32_t(move_list.get_target_y(snake_id, item_id));
    uint32_t move_type = move_list.get_move_type(snake_id, item_id);
    bool     pow_solid = move_list.get_power_solid(snake_id, item_id);
    bool     is_greedy = move_list.get_greedy(snake_id, item_id);
    uint32_t target_snake = move_list.get_snake_id(snake_id, item_id);
    uint32_t next_move = move_list.get_move(snake_id, item_id);
    uint32_t preference = move_list.get_preference(snake_id, item_id);

    //Avoid bounds
    if (OverrideBounds(snake, curr_x, curr_y))
        return;

    //Override
    if (is_greedy) pow_solid = false;

    //Set target
    switch (move_type)
    {
        case MOVETYPE_HEAD:
        {
            if ((state.alive_snake_mask&(1U<<target_snake))==0)
                break; //Dead snake
            target_x = state.snakes[target_snake].body.head_x;
            target_y = state.snakes[target_snake].body.head_y;
            break;
        }
        case MOVETYPE_TAIL:
        {
            if ((state.alive_snake_mask&(1U<<target_snake))==0)
                break; //Dead snake
            target_x = state.snakes[target_snake].body.tail_x;
            target_y = state.snakes[target_snake].body.tail_y;
            break;
        }
        case MOVETYPE_FIXED:
        {
            if (invalid_move(snake.last_direction, next_move))
            {
                //Force to pick first valid move (all have diff 1)
                target_x = curr_x;
                target_y = curr_y;
                break;
            }
            if (PositionSolid(state, curr_x+DX[next_move], curr_y+DY[next_move], pow_solid))
                break;
            //Valid move, return
            snake.next_direction = next_move;
            return;
        }
    }

    int32_t best_move = -1;
    for (int i=0; i<4; i++)
    {
        next_move = MOVE_PREF_LOOKUP[preference][i];
        if (invalid_move(snake.last_direction, next_move))
            continue;
        if (PositionSolid(state, curr_x+DX[next_move], curr_y+DY[next_move], pow_solid))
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
            snake.next_direction = next_move;
            return;
        }
        if (abs(target_x - curr_x) > abs(target_x - curr_x - DX[next_move]))
        {
            snake.next_direction = next_move;
            return;
        }
        if (best_move<0)
            best_move = next_move;
    }

    if (best_move >= 0)
    {
        snake.next_direction = best_move;
        return;
    }

    //If no move, retest with power as not solid

    if (!pow_solid) return; //No moves

    for (int i=0; i<4; i++)
    {
        next_move = MOVE_PREF_LOOKUP[preference][i];
        if (invalid_move(snake.last_direction, next_move))
            continue;
        if (PositionSolid(state, curr_x+DX[next_move], curr_y+DY[next_move], false))
            continue;
        
        //Check if goes closer
        if (abs(target_y - curr_y) > abs(target_y - curr_y - DY[next_move]))
        {
            snake.next_direction = next_move;
            return;
        }
        if (abs(target_x - curr_x) > abs(target_x - curr_x - DX[next_move]))
        {
            snake.next_direction = next_move;
            return;
        }
        if (best_move<0)
            best_move = next_move;
    }

    if (best_move >= 0) //Can eat, go there
    {
        snake.next_direction = best_move;
        return;
    }
    //No moves, don't change
}

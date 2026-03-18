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
};

void MutableList::RemoveLastMove()
{
    for (int s=0; s<MAX_PLAYER_SNAKES; s++)
    {
        //Ignore hardcoded move
        //Margin 0 means 1 move (0 moves would not make sense)
        uint32_t margin = get_margin(s, 1);

        if (margin<1) //No moves left, displace list
        {
            for (int i=1; i<MAX_MLIST_ITEMS-1; i++)
                items[s][i] = items[s][i+1];
            set_random(s, MAX_MLIST_ITEMS-1);
        }
        else
        {
            set_margin(s, 1, margin-1);
        }
    }
}

void MutableList::InitializeRandom()
{
    for (int s=0; s<MAX_PLAYER_SNAKES; s++)
    {
        //First item must be fixed move
        items[s][0] = 0; //Zero initialize (1 UP move)
        for (int i=1; i<MAX_MLIST_ITEMS; i++)
            set_random(s, i);
    }
}

int Mutate(MutableList &move_list, int mut_amount, int move_limit)
{
    uint64_t lowest_index = 0;

    //TODO

    return lowest_index;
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

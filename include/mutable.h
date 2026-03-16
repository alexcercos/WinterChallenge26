#pragma once
#include <bits/stdc++.h>

using namespace std;

//TODO make intermediate representation
//Remove last move -> substract 1 to first or delete (keep first hardcoded move)
//TODO simple interpreter of moves (based on state)

#include "include/random.h"
#include "include/state.h"

constexpr uint64_t FULL_MASK = ~0ULL;
constexpr uint64_t LEFT_RIGHT_MASK =  0xAAAAAAAAAAAAAAAAULL;
constexpr uint64_t INVERT_MASK =      0x5555555555555555ULL;
constexpr uint64_t MOVE_MASK = 0x3ULL; //Only last move (11)

inline uint64_t invert_lr(uint64_t moves)
{
    //Pick left/right bits, displace and XOR (flip)
    return moves ^ ((moves & LEFT_RIGHT_MASK) >> 1);
}

constexpr int MIN_MUTATIONS = 2;
constexpr int MAX_MUTATIONS = 10;
constexpr int MUT_LENGTH = 10; //Limit used to swap/mutate consecutive

struct MutableList
{
    //Can encode
    uint64_t moves[MAX_PLAYER_SNAKES][ML_S];
    float heuristic; //To store best

    void RemoveLastMove();
};

void MutableList::RemoveLastMove()
{
    //Displace list
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        for (int p=1; p<ML_S; p++)
        {
            rival_list.moves[s][p-1]>>=2; //Delete move
            rival_list.moves[s][p-1] |= ((rival_list.moves[s][p]&MOVE_MASK)<<62); //Add last from next list
        }
        rival_list.moves[s][ML_S-1]>>=2; //Delete last move
    }
}

inline uint64_t GetMove(const MutableList &ml, int snake, uint64_t index)
{
    uint64_t ml_id = index >> 5;
    uint64_t mv_id = index & 31ULL;
    uint64_t shift = mv_id * 2ULL;

    return (ml.moves[snake][ml_id] >> shift) & 0x3ULL;
}

inline void SetMove(MutableList &ml, int snake, uint64_t index, uint64_t move)
{
    uint64_t ml_id = index >> 5;
    uint64_t mv_id = index & 31ULL;
    uint64_t shift = mv_id * 2ULL;

    uint64_t mask = 0x3ULL << shift;
    ml.moves[snake][ml_id] &= ~mask;
    ml.moves[snake][ml_id] |= (move << shift);
}

inline void InsertMask(MutableList &ml, int snake, uint64_t index, uint64_t mask, int m_length)
{
    mask &= (FULL_MASK >> (64 - m_length));
    
    uint64_t ml_id = index>>5; //Divide by 32
    uint64_t mv_id = index&0x1fULL; //0-31

    uint64_t bit_off = mv_id * 2;

    // Insert bits
    ml.moves[snake][ml_id] ^= (mask << bit_off);

    // Insert overflow
    if ((ml_id < ML_S-1) && (bit_off + m_length > 64))
    {
        uint64_t spill = bit_off + m_length - 64;
        ml.moves[snake][ml_id+1] ^= (mask >> (m_length - spill));
    }
}

int Mutate(MutableList &move_list, int mut_amount, int move_limit)
{
    uint64_t lowest_index = ML_S*32;

    for (int i=0; i<mut_amount; i++)
    {
        int r = randMod(100);
        int snake = randMod(SNAKES_PER_PLAYER);
        uint64_t index = randMod(move_limit);

        lowest_index = lowest_index > index ? index : lowest_index;

        if (r<50)
        {
            //Swaps
            if (index >= move_limit - 1)
                continue; //Ignore mutation

            uint64_t other = index + 1 + randMod(move_limit - index - 1);

            uint8_t a = GetMove(move_list, snake, index);
            uint8_t b = GetMove(move_list, snake, other);

            SetMove(move_list, snake, index, b);
            SetMove(move_list, snake, other, a);

        }
        else if (r<85)
        {
            // Set random moves
            int rand_length = (1 + randMod(10)) * 2;

            // Generate bits
            uint64_t rand_bits = xorshift32();
            InsertMask(move_list, snake, index, rand_bits, rand_length);
        }
        else
        {
            //Set consecutive move N times
            int mask_length = (1 + randMod(10)) * 2;
            uint64_t move = randMod(4); // 2-bit move
            // Generate bits
            uint64_t pattern = (move * INVERT_MASK); //Invert has 1st bit set

            InsertMask(move_list, snake, index, pattern, mask_length);
        }
    }

    return lowest_index;
}
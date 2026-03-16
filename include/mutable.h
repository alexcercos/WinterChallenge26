#pragma once
#include <bits/stdc++.h>

using namespace std;

//TODO make intermediate representation
//Remove last move -> substract 1 to first or delete (keep first hardcoded move)
//TODO simple interpreter of moves (based on state)

//Targets with limit, margin move priorities, consider power as solid
//Target OWN snake tail
//Target snake head (any)

#include "constants.h"
#include "random.h"
#include "state.h"

//Move mask 2 bits
//Power solid 1 bit
//Margin 4 bits
//Snake ID 3 bits
//Move 2 bits
// target x,y: 6+6 bits (8)

//  -0: target
//  -1: tail (rest of mask = snake id)
//  -2: head (rest of mask = snake id)
//  -3: fixed move (rest of mask = move)
//Margin (4 bits)
struct MutableList
{
    uint32_t items[MAX_MLIST_ITEMS];
    float heuristic; //To store best

    void RemoveLastMove();
    //TODO initialize
};

void MutableList::RemoveLastMove()
{
    //Displace list
}

int Mutate(MutableList &move_list, int mut_amount, int move_limit)
{
    uint64_t lowest_index = 0;


    return lowest_index;
}
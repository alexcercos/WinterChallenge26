#pragma once
#include <bits/stdc++.h>

using namespace std;

#include "state.h"

float PlayerSingleHeuristic(State &st, TurnInfo &info) //This only for player
{
    //Turn score
    float score = info.player_eats - info.player_losses * LOSSES_SCORE - info.player_kills * KILLS_SCORE;

    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        if (!st.IsSnakeAlive(s+player_diff)) continue;
        auto &snake = st.snakes[s+player_diff];

        //Generate close-bitmask (7x7)
        int head_y = snake.body.head_y;
        int head_x = snake.body.head_x;

        uint64_t mask = 0;
        int col = 0;

        for (int x=head_x-3; x<=head_x+3; x++, col++)
        {
            if (x<X_DISP) continue;
            if (x>=X_DISP+MAX_WIDTH) break;
            // Extract 7 bits around head_y
            uint64_t column_bits = (st.power_bitmask[x] >> (head_y - 3)) & 0x7F;

            // Place into mask with 8-bit spacing
            mask |= (column_bits << (col * 8));
        }

        for (int i=0; i<CMUT_POW_RANGE; i++)
        {
            //Add scores by distance
            uint64_t hits = mask & POW_DIST_MASKS[i];
            score += __builtin_popcountll(hits) * POW_DIST_H_WEIGHT[i];
        }
    }

    if (st.IsTerminal()) //Should make it end faster
    {
        if (st.score > st.rival_score) score += TERMINAL_SCORE;
        if (st.score < st.rival_score) score -= TERMINAL_SCORE;
    }
    
    //Score + close targets (add factor)
    return score;
}

//State & to track eaten power sources
void EvaluateMovesSingle(State &eval_state, MutableList &move_list, int first_move, int last_move)
{
    move_list.heuristic = 0;
    int ftick;

    //Init move lookups
    int current_item[SNAKES_PER_PLAYER];
    int ticks_left[SNAKES_PER_PLAYER];
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        current_item[s] = move_list.GetItemFromMoveTick(s, first_move, ftick);
        ticks_left[s] = move_list.get_margin(s, current_item[s]) - first_move + ftick;
    }

    for (int m=first_move; m<last_move; m++)
    {
        for (int s=0; s<SNAKES_PER_PLAYER; s++)
        {
            if (ticks_left[s] < 0) //margin 0 is 1 move
            {
                current_item[s]++;
                ticks_left[s] = move_list.get_margin(s, current_item[s]);
            }
            SetMoveFromMutableItem(eval_state, s+player_diff, current_item[s], move_list);
            ticks_left[s]--;
        }
        TurnInfo info = {};
        eval_state.SimulateTurn<true>(info);
        move_list.heuristic += PlayerSingleHeuristic(eval_state, info) * DECAY_LOOKUP[m]; 
    }
}

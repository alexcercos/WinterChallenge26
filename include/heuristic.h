#pragma once
#include <bits/stdc++.h>

using namespace std;

#include "state.h"

float PlayerSingleHeuristic(const State &st, const TurnInfo &info)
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

        //Add length factor
        score += SNAKE_LENGTH_FACTOR * snake.body.size * snake.body.size;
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
        move_list.heuristic += PlayerSingleHeuristic(eval_state, info) * INI_DECAY_LOOKUP[m]; 
    }
}

float AdversarialHeuristic(const State &st, const TurnInfo &info, const bool is_player)
{
    float score = 0;
    if (is_player)
    {
        score = st.score - st.rival_score
                + info.player_eats - info.rival_eats
                + (info.rival_losses - info.player_losses) * LOSSES_SCORE
                + (info.rival_kills  - info.player_kills)  * KILLS_SCORE;
    }
    else
    {
        score = st.rival_score - st.score
                + info.rival_eats - info.player_eats
                + (info.player_losses - info.rival_losses) * LOSSES_SCORE
                + (info.player_kills  - info.rival_kills)  * KILLS_SCORE;
    }

    int16_t dff = is_player ? player_diff : rival_diff;
    int16_t rev_dff = is_player ? rival_diff : player_diff;

    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        if (!st.IsSnakeAlive(s+dff)) continue;
        auto &snake = st.snakes[s+dff];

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
        score += SNAKE_LENGTH_FACTOR * snake.body.size * snake.body.size;
    }

    //Substract long opposing snakes
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        if (!st.IsSnakeAlive(s+rev_dff)) continue;
        auto &snake = st.snakes[s+rev_dff];
        score -= SNAKE_LENGTH_FACTOR * snake.body.size * snake.body.size;
    }

    if (st.IsTerminal()) //Should make it end faster
    {
        float terminal_val = 0;
        if (st.score > st.rival_score) terminal_val = TERMINAL_SCORE;
        else if (st.score < st.rival_score) terminal_val = -TERMINAL_SCORE;
        
        score += is_player ? terminal_val : -terminal_val;
    }
    
    //Score + close targets (add factor)
    return score;
}

void EvaluateMovesAdversarial(State &eval_state, MutableList &player_list, MutableList &rival_list, int first_move, int last_move)
{
    player_list.heuristic = 0;
    rival_list.heuristic = 0;
    int ftick;

    //Init move lookups
    int current_item[MAX_PLAYER_SNAKES*2];
    int ticks_left[MAX_PLAYER_SNAKES*2];
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        current_item[s+player_diff] = player_list.GetItemFromMoveTick(s, first_move, ftick);
        ticks_left[s+player_diff] = player_list.get_margin(s, current_item[s+player_diff]) - first_move + ftick;

        current_item[s+rival_diff] = rival_list.GetItemFromMoveTick(s, first_move, ftick);
        ticks_left[s+rival_diff] = rival_list.get_margin(s, current_item[s+rival_diff]) - first_move + ftick;
    }

    for (int m=first_move; m<last_move; m++)
    {
        for (int s=0; s<SNAKES_PER_PLAYER; s++)
        {
            if (ticks_left[s+player_diff] < 0) //margin 0 is 1 move
            {
                current_item[s+player_diff]++;
                ticks_left[s+player_diff] = player_list.get_margin(s, current_item[s+player_diff]);
            }
            if (ticks_left[s+rival_diff] < 0) //margin 0 is 1 move
            {
                current_item[s+rival_diff]++;
                ticks_left[s+rival_diff] = rival_list.get_margin(s, current_item[s+rival_diff]);
            }

            SetMoveFromMutableItem(eval_state, s+player_diff, current_item[s+player_diff], player_list);
            SetMoveFromMutableItem(eval_state, s+rival_diff,  current_item[s+rival_diff],  rival_list);

            ticks_left[s+player_diff]--;
            ticks_left[s+rival_diff]--;
        }
        TurnInfo info = {};
        eval_state.SimulateTurn<true>(info);
        player_list.heuristic += AdversarialHeuristic(eval_state, info, true) * ADV_DECAY_LOOKUP[m]; 
        rival_list.heuristic += AdversarialHeuristic(eval_state, info, false) * ADV_DECAY_LOOKUP[m]; 
    }
}
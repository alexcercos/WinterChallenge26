#pragma once
#include <bits/stdc++.h>

using namespace std;

#include "state.h"

inline float PowerDistance(const State &st, const int16_t head_x, const int16_t head_y)
{
    uint64_t mask = 0;
    int col = 0;
    float score = 0;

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
    return score;
}

float TargetHeuristic(const State &st, bool is_player, int16_t tx, int16_t ty)
{
    float score = 0.0f;

    int16_t dff = is_player ? player_diff : rival_diff;

    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        if (!st.IsSnakeAlive(s+dff)) continue;
        auto &snake = st.snakes[s+dff];

        int head_y = snake.body.head_y;
        int head_x = snake.body.head_x;

        score += sqrtf(pow(abs(tx-head_x),2) + pow(abs(ty-head_y),2));
    }

    return score;
}

float PlayerSingleHeuristic(const State &st, const TurnInfo &info, bool is_player)
{
    //Turn score
    float score = 0;
    if (is_player)
    {
        score = info.player_eats - info.player_losses * LOSSES_SCORE - info.player_kills * KILLS_SCORE;
    }
    else
    {
        score = info.rival_eats - info.rival_losses * LOSSES_SCORE - info.rival_kills * KILLS_SCORE;
    }
    int16_t dff = is_player ? player_diff : rival_diff;

    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        if (!st.IsSnakeAlive(s+dff)) continue;
        auto &snake = st.snakes[s+dff];

        //Generate close-bitmask (7x7)
        int head_y = snake.body.head_y;
        int head_x = snake.body.head_x;

        score += PowerDistance(st, head_x, head_y);

        //Add length factor
        score += SNAKE_LENGTH_FACTOR * snake.body.size * snake.body.size;
    }

    if (st.powers_left==0) //Finished
    {
        return score + TERMINAL_SCORE;
    }
    
    //Score + close targets (add factor)
    return score;
}

float AdversarialHeuristic(const State &st, const TurnInfo &info, const bool is_player)
{
    float score = 0;
    if (is_player)
    {
        score = st.score - st.rival_score
                + info.player_eats - info.rival_eats
                + info.rival_losses - info.player_losses * LOSSES_SCORE
                + info.rival_kills  - info.player_kills  * KILLS_SCORE;
    }
    else
    {
        score = st.rival_score - st.score
                + info.rival_eats - info.player_eats
                + info.player_losses - info.rival_losses * LOSSES_SCORE
                + info.player_kills  - info.rival_kills  * KILLS_SCORE;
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

        score += max(HEIGHT - (head_y-Y_DISP), HEIGHT*2/3) * HEIGHT_BIAS;
        score += PowerDistance(st, head_x, head_y);
        score += SNAKE_LENGTH_FACTOR * snake.body.size * snake.body.size;
    }

    //Substract long opposing snakes
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        if (!st.IsSnakeAlive(s+rev_dff)) continue;
        auto &snake = st.snakes[s+rev_dff];
        score -= SNAKE_LENGTH_FACTOR * snake.body.size * snake.body.size;
    }

    if (st.IsTerminal())
    {
        float tsc = 0;

        if (st.score > st.rival_score) tsc = TERMINAL_SCORE;
        //Prevent ties
        if (st.score <= st.rival_score) tsc = -TERMINAL_SCORE;

        return score + (is_player ? tsc : -tsc);
    }
    
    //Score + close targets (add factor)
    return score;
}

int EvaluateMovesTarget(State &eval_state, MutableList &move_list, 
    bool is_player, int first_move, int last_move, int16_t tx, int16_t ty)
{
    int16_t dff = is_player ? player_diff : rival_diff;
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
            SetMoveFromMutableItem(eval_state, s+dff, current_item[s], move_list);
            ticks_left[s]--;
        }
        TurnInfo info = {};
        eval_state.SimulateTurn<false>(info);
        move_list.heuristic += TargetHeuristic(eval_state, is_player, tx, ty) * INI_DECAY_LOOKUP[m]; 
        
        if (!check_bit(eval_state.power_bitmask[tx],ty))
        {
            move_list.heuristic -= 100.0f * INI_DECAY_LOOKUP[m]; 
            return m + 1; //Return moves to reach
        }
    }
    return MAX_TURNS;
}

//State & to track eaten power sources
template<bool mirror>
void EvaluateMovesSingle(State &eval_state, MutableList &move_list, bool is_player, int first_move, int last_move)
{
    int16_t dff = is_player ? player_diff : rival_diff;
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
            SetMoveFromMutableItem(eval_state, s+dff, current_item[s], move_list);
            ticks_left[s]--;
        }
        TurnInfo info = {};
        eval_state.SimulateTurn<mirror>(info);
        move_list.heuristic += PlayerSingleHeuristic(eval_state, info, is_player) * INI_DECAY_LOOKUP[m]; 
        
        if (eval_state.powers_left==0 || eval_state.turn>=MAX_TURNS)
            return; //Don't check terminal, considers rival snakes
    }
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
        player_list.heuristic += AdversarialHeuristic(eval_state, info, true); // * ADV_DECAY_LOOKUP[m]; 
        rival_list.heuristic += AdversarialHeuristic(eval_state, info, false); // * ADV_DECAY_LOOKUP[m];

        if (eval_state.IsTerminal()) return;
    }
}
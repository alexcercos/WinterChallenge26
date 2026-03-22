#pragma once
#include <bits/stdc++.h>

using namespace std;

#include "state.h"
#include "mutable.h"
#include "heuristic.h"

//TODO parametrizar con structs
template<bool mirror>
void OptimizeSinglePlayer(const State &i_state, MutableList &move_list, 
    uint64_t alloc_time, bool is_player, uint32_t &iterations)
{
    uint64_t start_time = T_DURATION(turn_start, T_NOW);

    uint64_t window_duration = alloc_time / INIT_R_WDW_STEPS;

    State current_init_st = i_state;
    float prev_heuristic = 0;
    int16_t dff = is_player ? player_diff : rival_diff;

    State eval_state = current_init_st; //Remove heuristic
    EvaluateMovesSingle<mirror>(eval_state, move_list, is_player, 0, INIT_R_WDW_SIZE);

    for (int rw_i=0; rw_i<INIT_R_WDW_STEPS; rw_i++)
    {
        int start_move = INIT_R_WDW_SIZE * rw_i / 2;
        int last_move = INIT_R_WDW_SIZE + start_move;

        uint64_t win_time_limit = start_time + window_duration*(rw_i+1);
        uint64_t curr_time = T_DURATION(turn_start, T_NOW);
        int current_max_mut = MAX_MUTS;

        while (curr_time < win_time_limit)
        {
            MutableList candidate = move_list;
            int mut_amount = randMod(current_max_mut-MIN_MUTS+1) + MIN_MUTS;
            MutateInitialOpt(current_init_st, is_player, candidate, mut_amount, last_move, start_move);

            eval_state = current_init_st;
            EvaluateMovesSingle<mirror>(eval_state, candidate, is_player, start_move, last_move);
            candidate.heuristic += prev_heuristic;

            //Accept
            if (candidate.heuristic > move_list.heuristic)
                move_list = candidate;
            

            iterations++;
            if ((iterations & 63) == 0) //Check each several
            {
                curr_time = T_DURATION(turn_start, T_NOW);
                uint64_t t_rem = win_time_limit - curr_time;
                current_max_mut = MIN_MUTS + (MAX_MUTS - MIN_MUTS) * t_rem / window_duration;
            }
        }

        //Finish rolling window, advance moves
        SplitListAtMove(move_list, start_move+INIT_R_WDW_SIZE/2);
        for (int m=start_move; m<start_move+INIT_R_WDW_SIZE/2; m++)
        {
            for (int s=0; s<SNAKES_PER_PLAYER; s++)
            {
                if (!current_init_st.IsSnakeAlive(s+dff))
                    continue;
                int ftick;
                int item_i = move_list.GetItemFromMoveTick(s, m, ftick);
                SetMoveFromMutableItem(current_init_st, s+dff, item_i, move_list);
            }
            TurnInfo info = {};
            current_init_st.SimulateTurn<mirror>(info);
            prev_heuristic += PlayerSingleHeuristic(current_init_st, info, is_player) * INI_DECAY_LOOKUP[m]; 
        
            if (current_init_st.powers_left==0 || current_init_st.turn>=MAX_TURNS)
                return; //Don't check terminal, considers rival snakes
        }
    }
}

void AdversarialOptimization(const State &i_state, MutableList &player_list, MutableList &rival_list, 
    uint64_t time_limit, uint32_t &iterations)
{
    uint64_t start_time = T_DURATION(turn_start, T_NOW);
    if (start_time > time_limit)
    {
        cerr<<"Time ended!! "<<start_time<<"/"<<time_limit<<endl;
        return;
    }
    uint64_t window_duration = (time_limit - start_time) / ADV_R_WDW_STEPS;

    State current_init_st = i_state;
    float ply_prev_heur = 0;
    float riv_prev_heur = 0;

    State eval_state = current_init_st; //Remove heuristic
    EvaluateMovesAdversarial(eval_state, player_list, rival_list, 0, ADV_R_WDW_SIZE);

    for (int rw_i=0; rw_i<ADV_R_WDW_STEPS; rw_i++)
    {
        int start_move = ADV_R_WDW_SIZE * rw_i / 2;
        int last_move = ADV_R_WDW_SIZE + start_move;

        uint64_t win_time_limit = start_time + window_duration*(rw_i+1);
        uint64_t curr_time = T_DURATION(turn_start, T_NOW);
        int current_max_mut = MAX_MUTS/2;

        while (curr_time < win_time_limit)
        {
            MutableList own_candidate = player_list;
            MutableList riv_candidate = rival_list;

            int mut_amount = randMod(current_max_mut-MIN_MUTS+1) + MIN_MUTS;
            eval_state = current_init_st;

            bool check_player = player_list.heuristic < rival_list.heuristic;
            if ((iterations&63)==0) check_player = true;
            if ((iterations&63)==31) check_player = false;

            //Eval full sequence
            if (check_player)
            {
                MutateInitialOpt(current_init_st, true, own_candidate, mut_amount, last_move, start_move);
                EvaluateMovesAdversarial(eval_state, own_candidate, riv_candidate, start_move, ADV_R_WDW_SIZE);
                own_candidate.heuristic += ply_prev_heur;
                riv_candidate.heuristic += riv_prev_heur;

                //Accept mutation
                if (own_candidate.heuristic >= player_list.heuristic)
                {
                    player_list = own_candidate;
                    rival_list = riv_candidate;
                }
            }
            else //Rival has less
            {
                MutateInitialOpt(current_init_st, false, riv_candidate, mut_amount, last_move, start_move);
                EvaluateMovesAdversarial(eval_state, own_candidate, riv_candidate, start_move, ADV_R_WDW_SIZE);
                own_candidate.heuristic += ply_prev_heur;
                riv_candidate.heuristic += riv_prev_heur;

                if (riv_candidate.heuristic >= rival_list.heuristic)
                {
                    player_list = own_candidate;
                    rival_list = riv_candidate;
                }
            }

            iterations++;
            if ((iterations & 15) == 0) //Check each several
            {
                curr_time = T_DURATION(turn_start, T_NOW);
                uint64_t t_rem = win_time_limit - curr_time;
                current_max_mut = MIN_MUTS + (MAX_MUTS/2 - MIN_MUTS) * t_rem / window_duration;
            }
        }

        //Finish rolling window, advance moves
        SplitListAtMove(player_list, start_move+ADV_R_WDW_SIZE/2);
        SplitListAtMove(rival_list, start_move+ADV_R_WDW_SIZE/2);
        for (int m=start_move; m<start_move+ADV_R_WDW_SIZE/2; m++)
        {
            int ftick;
            for (int s=0; s<SNAKES_PER_PLAYER; s++)
            {
                if (current_init_st.IsSnakeAlive(s+player_diff))
                {
                    int item_i = player_list.GetItemFromMoveTick(s, m, ftick);
                    SetMoveFromMutableItem(current_init_st, s+player_diff, item_i, player_list);
                }
                if (current_init_st.IsSnakeAlive(s+rival_diff))
                {
                    int item_i = rival_list.GetItemFromMoveTick(s, m, ftick);
                    SetMoveFromMutableItem(current_init_st, s+rival_diff, item_i, rival_list);
                }
            }
            TurnInfo info = {};
            current_init_st.SimulateTurn<true>(info);
            
            ply_prev_heur += AdversarialHeuristic(current_init_st, info, true)  * ADV_DECAY_LOOKUP[m];
            riv_prev_heur += AdversarialHeuristic(current_init_st, info, false) * ADV_DECAY_LOOKUP[m];
        
            if (current_init_st.IsTerminal())
                return;
        }
    }
}
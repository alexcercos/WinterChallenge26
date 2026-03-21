#pragma GCC optimize("Ofast","unroll-all-loops","omit-frame-pointer","inline","unsafe-math-optimizations")
#pragma GCC option("arch=native","tune=native","no-zero-upper") //Enable AVX
#pragma GCC target("avx2")
#include <x86intrin.h> //AVX/SSE Extensions
#include <bits/stdc++.h> //All main STD libraries

using namespace std;
using namespace std::chrono;
// #define NDEBUG

#include "include/constants.h"
#include "include/random.h"
#include "include/time.h"
#include "include/state.h"
#include "include/mutable.h"
#include "include/heuristic.h"

void ToggleRivalSnakes(uint64_t (&snk_mask)[GRID_SIZE])
{
    for (int i=0; i<GRID_SIZE; i++)
    {
        grid_columns[i] ^= snk_mask[i];
    }
}

void RemoveRivalSnakes(State &state, uint64_t (&snk_mask)[GRID_SIZE])
{
    memset(snk_mask, 0, sizeof(snk_mask));

    for (int s=0; s<MAX_PLAYER_SNAKES*2; s++)
    {
        if (!state.IsSnakeAlive(s)) continue;
        if (IsPlayerSnake(s)) continue;
        //Add to grid
        state.snakes[s].ToggleMaskFromGrid(snk_mask);
        //Remove from state
        state.KillSnake(s);
    }

    #ifndef NDEBUG //Cannot overlap
    for (int i=0; i<GRID_SIZE; i++)
        assert((grid_columns[i]&snk_mask[i])==0);
    #endif

    ToggleRivalSnakes(snk_mask);
}

void OptimizeSinglePlayer(const State &i_state, MutableList &move_list, 
    uint64_t time_limit, uint32_t &iterations)
{
    uint64_t start_time = T_DURATION(turn_start, T_NOW);
    uint64_t window_duration = (time_limit - start_time) / INIT_R_WDW_STEPS;

    State current_init_st = i_state;
    float prev_heuristic = 0;

    State eval_state = current_init_st; //Remove heuristic
    EvaluateMovesSingle(eval_state, move_list, 0, INIT_R_WDW_SIZE);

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
            Mutate(current_init_st, true, candidate, mut_amount, last_move, start_move);

            eval_state = current_init_st;
            EvaluateMovesSingle(eval_state, candidate, start_move, last_move);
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
                if (!current_init_st.IsSnakeAlive(s+player_diff))
                    continue;
                int ftick;
                int item_i = move_list.GetItemFromMoveTick(s, m, ftick);
                SetMoveFromMutableItem(current_init_st, s+player_diff, item_i, move_list);
            }
            TurnInfo info = {};
            current_init_st.SimulateTurn<true>(info);
            prev_heuristic += PlayerSingleHeuristic(current_init_st, info) * INI_DECAY_LOOKUP[m]; 
        
            if (current_init_st.powers_left==0 || current_init_st.turn>=MAX_TURNS)
            {
                cerr<<"Pows left: "<<current_init_st.powers_left<<"/"<<i_state.powers_left<<endl;
                return; //Don't check terminal, considers rival snakes
            }
        }
    }
}

void AdversarialOptimization(const State &i_state, MutableList &player_list, MutableList &rival_list, 
    uint64_t time_limit, uint32_t &iterations)
{
    uint64_t start_time = T_DURATION(turn_start, T_NOW);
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
        int current_max_mut = MAX_MUTS;

        while (curr_time < win_time_limit)
        {
            MutableList own_candidate = player_list;
            MutableList riv_candidate = rival_list;

            int mut_amount = randMod(current_max_mut-MIN_MUTS+1) + MIN_MUTS;
            eval_state = current_init_st;

            if (player_list.heuristic < rival_list.heuristic)
            {
                Mutate(current_init_st, true, own_candidate, mut_amount, last_move, start_move);
                EvaluateMovesAdversarial(eval_state, own_candidate, riv_candidate, start_move, last_move);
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
                Mutate(current_init_st, false, riv_candidate, mut_amount, last_move, start_move);
                EvaluateMovesAdversarial(eval_state, own_candidate, riv_candidate, start_move, last_move);
                own_candidate.heuristic += ply_prev_heur;
                riv_candidate.heuristic += riv_prev_heur;

                if (riv_candidate.heuristic >= rival_list.heuristic)
                {
                    player_list = own_candidate;
                    rival_list = riv_candidate;
                }
            }

            iterations++;
            if ((iterations & 63) == 0) //Check each several
            {
                curr_time = T_DURATION(turn_start, T_NOW);
                uint64_t t_rem = win_time_limit - curr_time;
                current_max_mut = MIN_MUTS + (MAX_MUTS - MIN_MUTS) * t_rem / window_duration;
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

void ExecuteActions(State &current_state, MutableList &move_list)
{
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        if (!current_state.IsSnakeAlive(s+player_diff))
            continue;
        int ftick;
        int item_i = move_list.GetItemFromMoveTick(s, 0, ftick);
        SetMoveFromMutableItem(current_state, s+player_diff, item_i, move_list);
    }

    string command_str;
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        if (!current_state.IsSnakeAlive(s+player_diff))
            continue;
        command_str += to_string(s+player_diff);
        command_str += " " + string(DNAME[current_state.snakes[s+player_diff].next_move]) + ";";
    }
    cout<<command_str<<endl;
}

int main()
{
    int game_turn = 0;

    ReadGrid(cin);
    ReadSnakeIds(cin);

    State actual_state;
    actual_state.ReadTurnInputs(cin, false);
    
    seed = time(NULL);

    MutableList player_moves, rival_moves;
    player_moves.InitializeRandom();
    
    uint64_t cache_snakes[GRID_SIZE];
    State single_state = actual_state;
    RemoveRivalSnakes(single_state, cache_snakes);

    uint32_t iterations = 0;
    OptimizeSinglePlayer(single_state, player_moves, INITIAL_SINGLE_MCS, iterations);
    ostringstream oss_st;
    oss_st << "[PDATA]["<<game_turn<<"] s_heuristic = "<<fixed<<setprecision(3)<<player_moves.heuristic<<endl;
    oss_st << "[PDATA]["<<game_turn<<"] s_iterations = "<<iterations<<endl;
    oss_st << "[PDATA]["<<game_turn<<"] s_time = "<<T_DURATION(turn_start, T_NOW)<<endl;


    iterations = 0;
    rival_moves = InvertMutableList(player_moves);
    AdversarialOptimization(actual_state, player_moves, rival_moves, FIRST_TURN_MCS, iterations);

    oss_st << "[PDATA]["<<game_turn<<"] ply_heur = "<<fixed<<setprecision(3)<<player_moves.heuristic<<endl;
    oss_st << "[PDATA]["<<game_turn<<"] riv_heur = "<<fixed<<setprecision(3)<<rival_moves.heuristic<<endl;
    oss_st << "[PDATA]["<<game_turn<<"] a_iterations = "<<iterations<<endl;
    oss_st << "[PDATA]["<<game_turn<<"] a_time = "<<T_DURATION(turn_start, T_NOW);
    cerr<<oss_st.str()<<endl;

    ExecuteActions(actual_state, player_moves);

    while (1)
    {
        game_turn++;
        actual_state.ReadTurnInputs(cin);
        actual_state.turn = game_turn;
        
        player_moves.RemoveLastMove();
        rival_moves.RemoveLastMove();

        iterations = 0;
        AdversarialOptimization(actual_state, player_moves, rival_moves, LIMIT_TURN_MCS, iterations);
        ostringstream oss;
        oss << "[PDATA]["<<game_turn<<"] ply_heur = "<<fixed<<setprecision(3)<<player_moves.heuristic<<endl;
        oss << "[PDATA]["<<game_turn<<"] riv_heur = "<<fixed<<setprecision(3)<<rival_moves.heuristic<<endl;
        oss << "[PDATA]["<<game_turn<<"] a_iterations = "<<iterations<<endl;
        oss << "[PDATA]["<<game_turn<<"] a_time = "<<T_DURATION(turn_start, T_NOW);
        cerr<<oss.str()<<endl;

        ExecuteActions(actual_state, player_moves);
    }
}

//TODO Two passes: find optimal route, then bias towards symmetrical (controled by rival)?

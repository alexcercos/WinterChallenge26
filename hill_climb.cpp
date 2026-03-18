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

//Variables

MutableList player_list;
MutableList rival_list;
int game_turn = 0;

State state_list[TOTAL_STATES]; //Current and cached (all turns)
//To avoid recalculations from state lists
float cache_heuristic[TOTAL_STATES];

inline float CalculateScoreDiff(State &st)
{
    float score = st.score - st.rival_score;
    if (score==0)
    {
        if (st.losses>st.rival_losses) score--;
        if (st.losses<st.rival_losses) score++;
    }
    if (st.IsTerminal())
    {
        if (score<0) score -= TERMINAL_SCORE;
        if (score>0) score += TERMINAL_SCORE;
    }
    return score;
}

void ExecuteActions(const State &current_state, MutableList &best_action)
{
    string command_str;
    bool printed = false;
    for (int s=0; s<SNAKES_PER_PLAYER*2; s++)
    {
        if (!IsPlayerSnake(s)) continue;
        if ((current_state.alive_snake_mask&(1U<<s))==0)
            continue;
        
        if (printed) command_str += ";";
        printed = true;
        command_str += ";" + to_string(s);
        command_str += " " + string(DNAME[current_state.snakes[s].next_direction]);
    }
    cout<<command_str<<endl;
}

void InitStateCache()
{
    float sc_diff = CalculateScoreDiff(state_list[game_turn]);
    cache_heuristic[game_turn] = sc_diff;
}

void EvaluateCandidates(MutableList &own_moves, MutableList &rival_moves, const int first_index, const int rolling_window, const int rw_i)
{
    float eval_score = cache_heuristic[game_turn + first_index];

    for (int m=game_turn + first_index + 1; m<game_turn + rolling_window; m++)
    {
        //Set ALWAYS move in previous state cache (but simulate in next)
        for (int s=0; s<SNAKES_PER_PLAYER; s++)
        {
            //Set player snakes
            int snk_index = s + PLAYER_ID*SNAKES_PER_PLAYER;
            assert(IsPlayerSnake(snk_index));

            if ((state_list[m-1].alive_snake_mask&(1U<<snk_index))==0)
                continue;
            int first_tick;
            int item_i = own_moves.GetItemFromMoveTick(s, m-game_turn, first_tick);
            SetMoveFromMutableItem(state_list[m-1], snk_index, item_i, own_moves);
        }
        for (int s=0; s<SNAKES_PER_PLAYER; s++)
        {
            //Set rival snakes
            int snk_index = s + (1-PLAYER_ID)*SNAKES_PER_PLAYER;
            assert(!IsPlayerSnake(snk_index));

            if ((state_list[m-1].alive_snake_mask&(1U<<snk_index))==0)
                continue;
            int first_tick;
            int item_i = rival_moves.GetItemFromMoveTick(s, m-game_turn, first_tick);
            SetMoveFromMutableItem(state_list[m-1], snk_index, item_i, rival_moves);
        }

        if (m>=TOTAL_STATES) break;

        state_list[m] = state_list[m-1];
        state_list[m].SimulateTurn<false>();
        
        eval_score += DECAY_LOOKUP[rw_i][m] * CalculateScoreDiff(state_list[m]);
        cache_heuristic[m] = eval_score; //Cummulative heuristic
        
        //Break if terminal state
        if (state_list[m].IsTerminal()) break;
    }

    own_moves.heuristic = eval_score;
    rival_moves.heuristic = -eval_score;
}

void AdversarialHillClimbing(uint64_t time_limit_mcs)
{
    uint32_t iterations = 0;
    uint64_t start_time = T_DURATION(turn_start, T_NOW);

    //Initialize
    EvaluateCandidates(player_list, rival_list, 0, LIMIT_MOVES, 0);

    for (int rw_i=0; rw_i<TOTAL_RW_STEPS; rw_i++)
    {
        int rolling_window = (rw_i+1) * ROLLING_WINDOW_STEP;
        uint64_t step_limit = start_time + (rw_i+1) * (time_limit_mcs-start_time) / TOTAL_RW_STEPS;
        uint64_t curr_time = T_DURATION(turn_start, T_NOW);
        
        uint64_t window_start_time = curr_time;
        uint64_t window_duration = step_limit - window_start_time;

        while (curr_time < step_limit)
        {
            MutableList own_candidate = player_list;
            MutableList riv_candidate = rival_list;

            uint64_t time_remaining = step_limit - curr_time;
            int current_max_mut = MIN_MUTATIONS + (MAX_MUTATIONS - MIN_MUTATIONS) * time_remaining / window_duration;

            int mut_amount = randMod(current_max_mut-MIN_MUTATIONS+1) + MIN_MUTATIONS;
            int min_index;
    
            //Mutate one of them
            if ((iterations&1)==0)
                min_index = Mutate(own_candidate, mut_amount, rolling_window);
            else
                min_index = Mutate(riv_candidate, mut_amount, rolling_window);
    
            EvaluateCandidates(own_candidate, riv_candidate, min_index, rolling_window, rw_i);
            
            if ((iterations&1)==0)
            {
                //Accept mutation
                if (own_candidate.heuristic >= player_list.heuristic)
                {
                    player_list = own_candidate;
                    rival_list.heuristic = riv_candidate.heuristic; //Did not change list
                }
            }
            else
            {
                //Accept mutation
                if (riv_candidate.heuristic >= rival_list.heuristic)
                {
                    rival_list = riv_candidate;
                    player_list.heuristic = own_candidate.heuristic; //Did not change list
                }
            }
            
            iterations++;
            if ((iterations & 31) == 0) // Only check time every 32 loops
                curr_time = T_DURATION(turn_start, T_NOW);
        }
    }


    ostringstream oss;
    oss << "[PDATA]["<<game_turn<<"] own_h = "<<fixed<<setprecision(3)<<player_list.heuristic<<endl;
    oss << "[PDATA]["<<game_turn<<"] riv_h = "<<fixed<<setprecision(3)<<rival_list.heuristic<<endl;
    oss << "[PDATA]["<<game_turn<<"] iterations_hc = "<<iterations;
    cerr<<oss.str()<<endl;
}

void InitializeMoveList(MutableList &move_list, uint64_t time_limit_mcs)
{
    uint32_t iterations = 0;
    uint64_t start_time = T_DURATION(turn_start, T_NOW);

    MutableList empty_rival = {}; //Zero init, fixed UP move
    move_list.InitializeRandom();
    
    EvaluateCandidates(player_list, empty_rival, 0, LIMIT_MOVES, 0);

    for (int rw_i=0; rw_i<TOTAL_RW_STEPS; rw_i++)
    {
        int rolling_window = (rw_i+1) * ROLLING_WINDOW_STEP;
        uint64_t step_limit = start_time + (rw_i+1) * (time_limit_mcs-start_time) / TOTAL_RW_STEPS;
        uint64_t curr_time = T_DURATION(turn_start, T_NOW);

        uint64_t window_start_time = curr_time;
        uint64_t window_duration = step_limit - window_start_time;

        while (curr_time < step_limit)
        {
            MutableList own_candidate = player_list;

            uint64_t time_remaining = step_limit - curr_time;
            int current_max_mut = MIN_MUTATIONS + (MAX_MUTATIONS - MIN_MUTATIONS) * time_remaining / window_duration;

            int mut_amount = randMod(current_max_mut-MIN_MUTATIONS+1) + MIN_MUTATIONS;
            int min_index = Mutate(own_candidate, mut_amount, rolling_window);
    
            EvaluateCandidates(own_candidate, empty_rival, min_index, rolling_window, rw_i);
            
            //Accept mutation
            if (own_candidate.heuristic >= player_list.heuristic)
                player_list = own_candidate;
            
            iterations++;
            if ((iterations & 31) == 0) // Only check time every 32 loops
                curr_time = T_DURATION(turn_start, T_NOW);
        }
    }

    ostringstream oss;
    oss << "[PDATA]["<<game_turn<<"] init_score = "<<fixed<<setprecision(3)<<player_list.heuristic<<endl;
    oss << "[PDATA]["<<game_turn<<"] iterations_init = "<<iterations;
    cerr<<oss.str()<<endl;
}

void InitializeTurn()
{
    rival_list.RemoveLastMove();
    player_list.RemoveLastMove();
}

int main()
{
    ReadGrid(); //timer start
    ReadSnakeIds();
    state_list[game_turn].ReadTurnInputs(false);

    seed = time(NULL);

    // - first phase -> find highest value in least turns
    InitStateCache();
    InitializeMoveList(player_list, INITIALIZE_TIME_MCS);
    rival_list = InvertMutableList(player_list);
    // - second phase -> start symmetric, store best combinations found for each counter-move (to reuse)
    AdversarialHillClimbing(FIRST_TURN_MCS);

    ExecuteActions(state_list[game_turn], player_list);

    while (1)
    {
        game_turn++;
        State next_state = state_list[game_turn];
        next_state.ReadTurnInputs();
        DeduceNextState(state_list[game_turn], next_state);
        InitializeTurn();
        
        ostringstream ns_oss; ns_oss << "[PDATA]["<<game_turn<<"] deduce_mcs = "<<T_DURATION(turn_start, T_NOW);
        cerr<<ns_oss.str()<<endl;

        InitStateCache();
        AdversarialHillClimbing(LIMIT_TURN_MCS);

        ExecuteActions(state_list[game_turn], player_list);
    }
}

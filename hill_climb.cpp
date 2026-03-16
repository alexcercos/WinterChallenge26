#pragma GCC optimize("Ofast","unroll-all-loops","omit-frame-pointer","inline","unsafe-math-optimizations")
#pragma GCC option("arch=native","tune=native","no-zero-upper") //Enable AVX
#pragma GCC target("avx2")
#include <x86intrin.h> //AVX/SSE Extensions
#include <bits/stdc++.h> //All main STD libraries

using namespace std;
using namespace std::chrono;
// #define NDEBUG

constexpr uint64_t INITIALIZE_TIME_MCS = 200'000; //Time to initialize mutable lists
constexpr int LIMIT_MOVES = 100; //Maximum simulation moves
constexpr int ROLLING_WINDOW_STEP = 10;
constexpr int TOTAL_RW_STEPS = LIMIT_MOVES/ROLLING_WINDOW_STEP;

//Exponents in score decay (could test e^-hx instead of 1/x^h?)
constexpr float HEURISTIC_MAX_EXP = 1.5f;
constexpr float HEURISTIC_MIN_EXP = 0.5f;

//TODO lookup exponent tables (limit moves*steps)

#include "include/random.h"
#include "include/time.h"
#include "include/state.h"
#include "include/mutable.h"

//Variables

State current_state;
MutableList player_list;
MutableList rival_list;
int game_turn;

State cache_states[LIMIT_MOVES];
//To avoid recalculations from state caches
float cumm_own_heuristic[LIMIT_MOVES];
float cumm_riv_heuristic[LIMIT_MOVES];

void ExecuteActions(const State &current_state, MutableList &best_action)
{
    //TODO keep initial hardcoded action in mutate list, use directly
    cout<<"WAIT"<<endl;
}

void InitStateCache()
{
    cache_states[0] = current_state;
    //TODO set score diff
    cumm_own_heuristic[0] = 0;
    cumm_riv_heuristic[0] = -0;
}

void EvaluateCandidates(MutableList &own_moves, MutableList &rival_moves, const int first_index, const int rolling_window)
{
    float own_eval = cumm_own_heuristic[first_index];
    float riv_eval = cumm_riv_heuristic[first_index];
    
    //TODO index in mutable list? (in class? Or outside?)

    for (int i=first_index; i<rolling_window; i++)
    {
        //TODO perform moves
        //TODO set cummulative heuristic
    }

    own_moves.heuristic = own_eval;
    rival_moves.heuristic = riv_eval;
}

void AdversarialHillClimbing(uint64_t time_limit_mcs)
{
    uint32_t iterations = 0;
    uint64_t start_time = T_DURATION(turn_start, T_NOW);

    //Initialize
    cache_states[0] = current_state;
    EvaluateCandidates(player_list, rival_list, 0, LIMIT_MOVES);

    for (int rw_i=0; rw_i<TOTAL_RW_STEPS; rw_i++)
    {
        int rolling_window = (rw_i+1) * ROLLING_WINDOW_STEP;
        uint64_t step_limit = start_time + (rw_i+1) * (time_limit_mcs-start_time) / TOTAL_RW_STEPS;

        while (T_DURATION(turn_start, T_NOW) < step_limit)
        {
            MutableList own_candidate = player_list;
            MutableList riv_candidate = rival_list;
            int mut_amount = randMod(MAX_MUTATIONS-MIN_MUTATIONS+1) + MIN_MUTATIONS;
            int min_index;
    
            //Mutate one of them
            if (iterations&1==0)
                min_index = Mutate(own_candidate, mut_amount, rolling_window);
            else
                min_index = Mutate(own_candidate, mut_amount, rolling_window);
    
            EvaluateCandidates(own_candidate, riv_candidate, min_index, rolling_window);
            
            if (iterations&1==0)
            {
                //Accept mutation
                if (own_candidate.heuristic > player_list.heuristic)
                {
                    player_list = own_candidate;
                    rival_list.heuristic = riv_candidate.heuristic; //Did not change
                }
            }
            else
            {
                //Accept mutation
                if (riv_candidate.heuristic > rival_list.heuristic)
                {
                    rival_list = riv_candidate;
                    player_list.heuristic = own_candidate.heuristic; //Did not change
                }
            }
            
            iterations++;
        }
    }


    ostringstream oss;
    oss << "[PDATA]["<<game_turn<<"] iterations_hc = "<<iterations;
    oss << "[PDATA]["<<game_turn<<"] own_h = "<<fixed<<setprecision(3)<<player_list.heuristic<<endl;
    oss << "[PDATA]["<<game_turn<<"] riv_h = "<<fixed<<setprecision(3)<<rival_list.heuristic<<endl;
    cerr<<oss.str()<<endl;
}

void InitializeMoveList(MutableList &move_list, uint64_t time_limit_mcs)
{
    uint32_t iterations = 0;
    uint64_t start_time = T_DURATION(turn_start, T_NOW);

    MutableList empty_rival; //TODO initialize if needed, only UP moves
    //TODO random initialize own candidate (all moves)
    //Initialize state cache
    InitStateCache();
    EvaluateCandidates(player_list, empty_rival, 0, LIMIT_MOVES);

    for (int rw_i=0; rw_i<TOTAL_RW_STEPS; rw_i++)
    {
        int rolling_window = (rw_i+1) * ROLLING_WINDOW_STEP;
        uint64_t step_limit = start_time + (rw_i+1) * (time_limit_mcs-start_time) / TOTAL_RW_STEPS;

        while (T_DURATION(turn_start, T_NOW) < step_limit)
        {
            MutableList own_candidate = player_list;
            int mut_amount = randMod(MAX_MUTATIONS-MIN_MUTATIONS+1) + MIN_MUTATIONS;
            int min_index = Mutate(own_candidate, mut_amount, rolling_window);
    
            EvaluateCandidates(own_candidate, empty_rival, min_index, rolling_window);
            
            //Accept mutation
            if (own_candidate.heuristic > player_list.heuristic)
                player_list = own_candidate;
            
            iterations++;
        }
    }

    ostringstream oss;
    oss << "[PDATA]["<<game_turn<<"] init_score = "<<fixed<<setprecision(3)<<player_list.heuristic<<endl;
    oss << "[PDATA]["<<game_turn<<"] iterations_init = "<<iterations;
    cerr<<oss.str()<<endl;
}

//Invert mutable list left/right moves
MutableList InvertMutableList(const MutableList &move_list)
{
    MutableList inverted = move_list;

    //TODO see how to invert moves involving snakes (can invert index?)
    //TODO remake with new mutations
    // for (int s=0; s<MAX_PLAYER_SNAKES; s++)
    // for (int m=0; m<ML_S; m++)
    //     inverted.moves[s][m] = invert_lr(inverted.moves[s][m]);

    return inverted;
}

void InitializeTurn(const State &current_state)
{
    //Assume rival list is valid (even if did not move as expected)
    rival_list.RemoveLastMove();
    player_list.RemoveLastMove();
}

int main()
{
    ReadGrid(); //timer start
    ReadSnakeIds();
    current_state.ReadTurnInputs(false);

    seed = time(NULL);

    // - first phase -> find highest value in least turns
    InitializeMoveList(player_list, INITIALIZE_TIME_MCS);
    rival_list = InvertMutableList(player_list);
    // - second phase -> start symmetric, store best combinations found for each counter-move (to reuse)
    AdversarialHillClimbing(FIRST_TURN_MCS);

    ExecuteActions(current_state, player_list);

    while (1)
    {
        game_turn++;
        State next_state = current_state;
        next_state.ReadTurnInputs();
        DeduceNextState(current_state, next_state);
        InitializeTurn(current_state);
        
        ostringstream ns_oss; ns_oss << "[PDATA]["<<game_turn<<"] deduce_mcs = "<<T_DURATION(turn_start, T_NOW);
        cerr<<ns_oss.str()<<endl;

        AdversarialHillClimbing(LIMIT_TURN_MCS);

        ExecuteActions(current_state, player_list);
    }
}

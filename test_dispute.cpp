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

uint64_t LOCAL_INIT_TIME_MCS = 50'000; //Is slower in local


void RemoveOpponentSnakes(State &state, bool is_player)
{
    int16_t rev_dff = is_player ? rival_diff : player_diff;

    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        if (!state.IsSnakeAlive(s+rev_dff)) continue;
        //Remove from state
        state.KillSnake(s+rev_dff);
    }
}

int ComputeSingleDispute(const State &init_state, bool is_player, uint64_t alloc_time, int &iterations, int16_t x, int16_t y)
{
    MutableList move_list;
    int min_turns = MAX_TURNS;
    int16_t dff = is_player ? player_diff : rival_diff;

    uint64_t start_time = T_DURATION(turn_start, T_NOW);
    uint64_t window_duration = (alloc_time - start_time) / INIT_R_WDW_STEPS;

    State current_init_st = init_state;
    float prev_heuristic = 0;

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
            Mutate(current_init_st, is_player, candidate, mut_amount, last_move, start_move);

            State eval_state = current_init_st;
            int turns = EvaluateMovesTarget(eval_state, candidate, is_player, start_move, last_move, x, y);
            candidate.heuristic += prev_heuristic;

            //Accept
            if (candidate.heuristic > move_list.heuristic)
                move_list = candidate;
            if (turns < min_turns)
                min_turns = turns;

            iterations++;
            if ((iterations & 15) == 0) //Check each several
            {
                curr_time = T_DURATION(turn_start, T_NOW);
                uint64_t t_rem = win_time_limit - curr_time;
                current_max_mut = MIN_MUTS + (MAX_MUTS - MIN_MUTS) * t_rem / window_duration;
            }
        }

        //Perform moves for next RW
        SplitListAtMove(move_list, start_move+INIT_R_WDW_SIZE/2);
        for (int m=start_move; m<start_move+INIT_R_WDW_SIZE/2; m++)
        {
            for (int s=0; s<SNAKES_PER_PLAYER; s++)
            {
                int ftick;
                int item_i = move_list.GetItemFromMoveTick(s, m, ftick);
                SetMoveFromMutableItem(current_init_st, s+dff, item_i, move_list);
            }
            TurnInfo info = {};
            current_init_st.SimulateTurn<false>(info);
            prev_heuristic += TargetHeuristic(current_init_st, is_player, x, y) * INI_DECAY_LOOKUP[m]; 
            
            if (current_init_st.IsTerminal())
                return min_turns;
        }
    }
    return min_turns;
}

vector<int> ComputeDisputes(const State &init_state, bool is_player, uint64_t time_limit_mcs, int &iterations)
{
    uint64_t allocated_time = time_limit_mcs / powers_list.size();

    vector<int> results;

    for (auto [x,y] : powers_list)
    {
        results.push_back(ComputeSingleDispute(init_state, true, allocated_time, iterations, x, y));
    }
    return results;
}

struct PowStats {
    int pl_min = 9999;
    int pl_max = -1;
    int rv_min = 9999;
    int rv_max = -1;
};


int main(int argc, char *argv[])
{
    bool continuous_optimize = false;
    int test_case = 0;
    int test_limit = 0;

    if (argc>1) LOCAL_INIT_TIME_MCS = atoi(argv[1])*1000;
    if (argc>2) test_case = atoi(argv[2]);
    if (argc>3) test_limit = atoi(argv[3]);


    
    time_point<CLOCK_USED> abs_start = T_NOW;
    time_point<CLOCK_USED> last_print = T_NOW;
    
    int tests_run = 0;
    int total_iterations = 0;

    vector<PowStats> aggregate_stats;

    while ((test_limit==0) || (tests_run<test_limit))
    {
        State init_state = {};
        ifstream file("example/"+to_string(test_case)+".txt");
        ReadGrid(file);
        ReadSnakeIds(file);
        init_state.ReadTurnInputs(file, false);
        file.close();

        if (tests_run == 0) {
            aggregate_stats.resize(powers_list.size());
        }

        int iterations = 0;
        State eval_state = init_state;
        RemoveOpponentSnakes(eval_state, true);
        vector<int> pl_res = ComputeDisputes(eval_state, true, LOCAL_INIT_TIME_MCS, iterations);
        eval_state = init_state;
        RemoveOpponentSnakes(eval_state, false);
        vector<int> rv_res = ComputeDisputes(eval_state, true, LOCAL_INIT_TIME_MCS, iterations);

        total_iterations += iterations;
        
        for (size_t i = 0; i < powers_list.size(); i++)
        {
            if (pl_res[i] < aggregate_stats[i].pl_min) aggregate_stats[i].pl_min = pl_res[i];
            if (pl_res[i] > aggregate_stats[i].pl_max && pl_res[i] != MAX_TURNS) aggregate_stats[i].pl_max = pl_res[i];
            
            if (rv_res[i] < aggregate_stats[i].rv_min) aggregate_stats[i].rv_min = rv_res[i];
            if (rv_res[i] > aggregate_stats[i].rv_max && rv_res[i] != MAX_TURNS) aggregate_stats[i].rv_max = rv_res[i];
        }
        tests_run++;

        // Print Stats (Max 1 per second)
        if (T_DURATION(last_print, T_NOW) > 1'000'000)
        {
            last_print = T_NOW;
            system("cls"); // Use "clear" if on Linux/Mac
            
            cerr << "Disputed Targets Analysis - Test " << test_case << " (" << tests_run << " runs)\n";
            cerr << string(68, '-') << endl;
            cerr << setw(10) << "Power Pos" 
                 << " | " << setw(8) << "Pl Min" << " | " << setw(8) << "Pl Max" 
                 << " | " << setw(8) << "Rv Min" << " | " << setw(8) << "Rv Max" 
                 << " | " << setw(9) << "Advantage" << endl;
            cerr << string(68, '-') << endl;

            for (size_t i = 0; i < powers_list.size(); i++)
            {
                auto [px, py] = powers_list[i];
                string pos_str = to_string(px) + "," + to_string(py);
                
                string advantage = "Tie";
                if (aggregate_stats[i].pl_min < aggregate_stats[i].rv_min) advantage = "Player";
                else if (aggregate_stats[i].rv_min < aggregate_stats[i].pl_min) advantage = "Rival";

                cerr << setw(10) << pos_str 
                     << " | " << setw(8) << (aggregate_stats[i].pl_min == 9999 ? -1 : aggregate_stats[i].pl_min)
                     << " | " << setw(8) << aggregate_stats[i].pl_max
                     << " | " << setw(8) << (aggregate_stats[i].rv_min == 9999 ? -1 : aggregate_stats[i].rv_min)
                     << " | " << setw(8) << aggregate_stats[i].rv_max
                     << " | " << setw(9) << advantage << endl;
            }
            cerr << endl;

            uint64_t elapsed_sec = T_DURATION(abs_start, T_NOW) / 1'000'000;
            if (elapsed_sec > 0)
                cerr << "Iterations per second: " << total_iterations / elapsed_sec << endl;
        }
    }
}

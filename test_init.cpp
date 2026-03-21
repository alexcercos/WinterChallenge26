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
#include "include/optimizers.h"

uint64_t LOCAL_INIT_TIME_MCS = 50'000; //Is slower in local
constexpr int TEST_CASES = 10;

int total_pows[TEST_CASES];
int most_found[TEST_CASES];
float highest_heuristic[TEST_CASES];
float average_heuristic[TEST_CASES];
float lowest_heuristic[TEST_CASES];
MutableList player_moves[TEST_CASES];

int total_iterations = 0;

void OptimizeInitial(const State &init_state, MutableList &move_list, uint64_t time_limit,
                    uint32_t &iterations, int &less_pw_left)
{
    uint64_t start_time = T_DURATION(turn_start, T_NOW);
    if (start_time > time_limit)
    {
        cerr<<"Time ended!! "<<start_time<<"/"<<time_limit<<endl;
        return;
    }
    uint64_t window_duration = (time_limit - start_time) / INIT_R_WDW_STEPS;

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
            MutateInitialOpt(current_init_st, true, candidate, mut_amount, last_move, start_move);

            State eval_state = current_init_st;
            EvaluateMovesSingle<false>(eval_state, candidate, true, start_move, last_move);
            candidate.heuristic += prev_heuristic;

            //Accept
            if (candidate.heuristic > move_list.heuristic)
                move_list = candidate;
            if (eval_state.powers_left < less_pw_left)
                less_pw_left = eval_state.powers_left;

            iterations++;
            if ((iterations & 63) == 0) //Check each several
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
                SetMoveFromMutableItem(current_init_st, s+player_diff, item_i, move_list);
            }
            TurnInfo info = {};
            current_init_st.SimulateTurn<false>(info);
            prev_heuristic += PlayerSingleHeuristic(current_init_st, info, true) * INI_DECAY_LOOKUP[m]; 
            
            if (current_init_st.powers_left==0 || current_init_st.turn>=MAX_TURNS)
                return; //Don't check terminal, considers rival snakes
        }
    }
}

int main(int argc, char *argv[])
{
    bool continuous_optimize = false;
    int test_limit = 0;

    if (argc>1) LOCAL_INIT_TIME_MCS = atoi(argv[1])*1000;
    if (argc>2) continuous_optimize = atoi(argv[2])>0;
    if (argc>3) test_limit = atoi(argv[3]);

    for (int t=0; t<TEST_CASES; t++)
        player_moves[t].InitializeRandom();

    time_point<CLOCK_USED> abs_start = T_NOW;
    time_point<CLOCK_USED> last_print = T_NOW;

    int tests_run = 0;
    while ((test_limit==0) || (tests_run<test_limit))
    {
        for (int t=0; t<TEST_CASES; t++)
        {
            State init_state = {};
            ifstream file("example/"+to_string(t)+".txt");
            ReadGrid(file);
            ReadSnakeIds(file);
            init_state.ReadTurnInputs(file, false);
            file.close();
            
            total_pows[t] = init_state.powers_left;
            uint32_t iterations = 0;
            int less_remaining = total_pows[t];
            
            player_moves[t].heuristic = 0;
            if (!continuous_optimize)
                player_moves[t].InitializeRandom();
            
            for (int s=0; s<MAX_PLAYER_SNAKES*2; s++)
            {
                if (!init_state.IsSnakeAlive(s)) continue;
                if (IsPlayerSnake(s)) continue;
                //Add to grid
                init_state.snakes[s].ToggleMaskFromGrid(grid_columns);
                //Remove from state
                init_state.KillSnake(s);
            }

            // OptimizeInitial(init_state, player_moves[t], LOCAL_INIT_TIME_MCS, iterations, less_remaining);
            OptimizeSinglePlayer<false>(init_state, player_moves[t], LOCAL_INIT_TIME_MCS, true, iterations);

            total_iterations += iterations;
            if (total_pows[t] - less_remaining > most_found[t])
                most_found[t] = total_pows[t] - less_remaining;
            if (player_moves[t].heuristic > highest_heuristic[t])
                highest_heuristic[t] = player_moves[t].heuristic;
            if ((player_moves[t].heuristic < lowest_heuristic[t]) || (lowest_heuristic[t]<=0))
                lowest_heuristic[t] = player_moves[t].heuristic;
            average_heuristic[t] = (average_heuristic[t]*tests_run+player_moves[t].heuristic)/(tests_run+1);
            // cerr << fixed << setprecision(3)<<"Completed "<<t<<": "<<player_moves[t].heuristic
            //     <<" "<<(total_pows[t]-less_remaining)<<"/"<<total_pows[t]<<" -> "<<iterations<<" it."<<endl;
        }
        
        tests_run++;

        //Print stats
        if (T_DURATION(last_print, T_NOW) > 1'000'000)
        {
            last_print = T_NOW;
            system("cls");
            cerr << fixed << setprecision(3);
    
            // Header
            cerr << setw(6)  << "Test"
                // << setw(12) << "Least"
                << setw(12) << "Highest"
                << setw(12) << "Average"
                << setw(12) << "Lowest"
                << endl;
            cerr << string(54, '-') << endl;
            for (int i = 0; i < TEST_CASES; i++)
            {
                ostringstream oss;
                // oss << most_found[i] << "/" << total_pows[i];
    
                cerr << setw(6)  << i
                    // << setw(12) << oss.str()
                    << setw(12) << highest_heuristic[i]
                    << setw(12) << average_heuristic[i]
                    << setw(12) << lowest_heuristic[i]
                    << endl;
            }
            if (T_DURATION(abs_start, T_NOW)/1'000'000>0)
                cerr<<"Iterations per second: "<<total_iterations/(T_DURATION(abs_start, T_NOW)/1'000'000)<<" ("<<tests_run<<" tests)"<<endl<<endl;
            //Print stats (add aggregate optim % later)
        }
    }
}

//TODO symmetrical deletions

//TODO set ndebug if no fails
//TODO profile code (gprof)
//TODO should use more time in lower rolling windows? Or 2 passes one uniform other with decreasing time

//TODO for game:
// - generate initial move, keep it as "game plan", improve iteratively
// - in turn last 10ms, generate interleaved moves for immediate turns (adversarial)
//      - heuristic: score + deviation from plan (target diff by move 10)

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

constexpr uint64_t LOCAL_INIT_TIME_MCS = 2'000'000; //Is slower in local
constexpr int TEST_CASES = 10;

int total_pows[TEST_CASES];
int most_found[TEST_CASES];
float highest_heuristic[TEST_CASES];
float average_heuristic[TEST_CASES];
float lowest_heuristic[TEST_CASES];
MutableList player_moves[TEST_CASES];

int total_iterations = 0;

float PlayerSingleHeuristic(State &st) //This only for player
{
    float score = st.score;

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
    
    //Score + close targets (add factor)
    return score;
}

//State & to track eaten power sources
void EvaluateMoves(State &eval_state, MutableList &move_list, int first_move, int last_move)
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

        eval_state.SimulateTurn();
        move_list.heuristic += PlayerSingleHeuristic(eval_state) * DECAY_LOOKUP[m]; 
    }
}

void OptimizeInitial(const State &init_state, MutableList &move_list, uint64_t time_limit_mcs,
                    int &iterations, int &less_pw_left)
{
    uint64_t start_time = T_DURATION(turn_start, T_NOW);
    uint64_t window_duration = (time_limit_mcs - start_time) / INIT_R_WDW_STEPS;

    State current_init_st = init_state;
    float prev_heuristic = 0;


    for (int rw_i=0; rw_i<INIT_R_WDW_STEPS; rw_i++)
    {
        int start_move = INIT_R_WDW_SIZE * rw_i / 2;
        int last_move = INIT_R_WDW_SIZE + start_move;

        uint64_t win_time_limit = start_time + window_duration*(rw_i+1);
        uint64_t curr_time = T_DURATION(turn_start, T_NOW);

        while (curr_time < win_time_limit)
        {
            MutableList candidate = move_list;
            uint64_t t_rem = win_time_limit - curr_time;
            int current_max_mut = MIN_MUTS + (MAX_MUTS - MIN_MUTS) * t_rem / window_duration;

            int mut_amount = randMod(current_max_mut-MIN_MUTS+1) + MIN_MUTS;
            Mutate(current_init_st, true, candidate, mut_amount, last_move, start_move);

            State eval_state = current_init_st;
            EvaluateMoves(eval_state, candidate, start_move, last_move);
            candidate.heuristic += prev_heuristic;

            //Accept
            if (candidate.heuristic > move_list.heuristic)
                move_list = candidate;
            if (eval_state.powers_left < less_pw_left)
                less_pw_left = eval_state.powers_left;

            iterations++;
            if ((iterations & 63) == 0)
                curr_time = T_DURATION(turn_start, T_NOW);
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
            current_init_st.SimulateTurn();
            prev_heuristic += PlayerSingleHeuristic(current_init_st) * DECAY_LOOKUP[m]; 
        }
    }
}

int main(int argc, char *argv[])
{
    bool continuous_optimize = false;
    int test_limit = 0;

    if (argc>1) continuous_optimize = atoi(argv[1])>0;
    if (argc>2) test_limit = atoi(argv[2]);

    for (int t=0; t<TEST_CASES; t++)
        player_moves[t].InitializeRandom();

    time_point<CLOCK_USED> abs_start = T_NOW;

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
            int iterations = 0;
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

            OptimizeInitial(init_state, player_moves[t], LOCAL_INIT_TIME_MCS, iterations, less_remaining);

            total_iterations += iterations;
            if (total_pows[t] - less_remaining > most_found[t])
                most_found[t] = total_pows[t] - less_remaining;
            if (player_moves[t].heuristic > highest_heuristic[t])
                highest_heuristic[t] = player_moves[t].heuristic;
            if ((player_moves[t].heuristic < lowest_heuristic[t]) || (lowest_heuristic[t]<=0))
                lowest_heuristic[t] = player_moves[t].heuristic;
            average_heuristic[t] = (average_heuristic[t]*tests_run+player_moves[t].heuristic)/(tests_run+1);
            cerr << fixed << setprecision(3)<<"Completed "<<t<<": "<<player_moves[t].heuristic
                <<" "<<(total_pows[t]-less_remaining)<<"/"<<total_pows[t]<<" -> "<<iterations<<" it."<<endl;
        }
        
        tests_run++;

        //Print stats
        system("cls");
        cerr << fixed << setprecision(3);

        // Header
        cerr << setw(6)  << "Test"
            << setw(12) << "Most"
            << setw(12) << "Highest"
            << setw(12) << "Average"
            << setw(12) << "Lowest"
            << endl;
        cerr << string(54, '-') << endl;
        for (int i = 0; i < TEST_CASES; i++)
        {
            ostringstream oss;
            oss << most_found[i] << "/" << total_pows[i];

            cerr << setw(6)  << i
                << setw(12) << oss.str()
                << setw(12) << highest_heuristic[i]
                << setw(12) << average_heuristic[i]
                << setw(12) << lowest_heuristic[i]
                << endl;
        }
        cerr<<"Iterations per second: "<<total_iterations/(T_DURATION(abs_start, T_NOW)/1'000'000)<<" ("<<tests_run<<" tests)"<<endl<<endl;
        //Print stats (add aggregate optim % later)
    }
}

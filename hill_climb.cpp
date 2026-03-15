#pragma GCC optimize("Ofast","unroll-all-loops","omit-frame-pointer","inline","unsafe-math-optimizations")
#pragma GCC option("arch=native","tune=native","no-zero-upper") //Enable AVX
#pragma GCC target("avx2")
#include <x86intrin.h> //AVX/SSE Extensions
#include <bits/stdc++.h> //All main STD libraries

using namespace std;
using namespace std::chrono;
// #define NDEBUG

constexpr uint64_t INITIALIZE_TIME = 200'000; //Time to initialize mutable lists
constexpr int ML_S = 3; //Mutable list size*32
constexpr float HEURISTIC_DECAY = 0.995f; //Score decay of best solution in Hill Climb

#include "include/random.h"
#include "include/time.h"
#include "include/state.h"
#include "include/mutable.h"

//Variables

State current_state;
MutableList player_list;
MutableList rival_list;
int game_turn;

MutableList rival_cache[4][4][4][4]; //One index for each snake movement
State cache_states[ML_S*32];

void ExecuteActions(const State &current_state, MutableList &best_action)
{
    //TODO verify legal actions with state (if not, choose with same cryteria)
    cout<<"WAIT"<<endl;
}

void EvaluateCandidates(MutableList &own_moves, MutableList &rival_moves, const int first_index)
{
    //Evaluate moves (filter invalids), set heuristics in objects
    //-score diff
    //-"closeness" of snake heads to other own snake tails (for collaboration)

    //TODO collision avoidance chance (small) -> go back to previous turn

    //TODO store rival matrix (and avoid indexing >=Snakes per player in it)
}

void AdversarialHillClimbing(uint64_t time_limit_mcs)
{
    uint32_t iterations = 0;
    int rolling_window = 10;

    //TODO rolling window and mutation amounts

    while (T_DURATION(turn_start, T_NOW) < time_limit_mcs)
    {
        MutableList own_candidate = player_list;
        int mut_own = randMod(MAX_MUTATIONS-MIN_MUTATIONS) + MIN_MUTATIONS;
        int min_ix_own = Mutate(own_candidate, mut_own, rolling_window);
        
        MutableList riv_candidate = rival_list;
        int mut_riv = randMod(MAX_MUTATIONS-MIN_MUTATIONS) + MIN_MUTATIONS;
        int min_ix_riv = Mutate(riv_candidate, mut_riv, rolling_window);

        EvaluateCandidates(own_candidate, riv_candidate, (min_ix_own < min_ix_riv ? min_ix_own : min_ix_riv));
        
        //Matrix of best for each rival move combination
        
        iterations++;
    }

    ostringstream oss;
    oss << "[PDATA]["<<game_turn<<"] iterations_hc = "<<iterations;
    //TODO rival/player evals prints
    cerr<<oss.str()<<endl;
}

void InitializeMoveList(MutableList &move_list, uint64_t time_limit_mcs)
{
    uint32_t iterations = 0;

    while (T_DURATION(turn_start, T_NOW) < time_limit_mcs)
    {
        //TODO always prevent collisions

        iterations++;
    }

    ostringstream oss;
    oss << "[PDATA]["<<game_turn<<"] init_score = "<<0.0f<<endl; //TODO set heuristic
    oss << "[PDATA]["<<game_turn<<"] iterations_init = "<<iterations;
    cerr<<oss.str()<<endl;
}

//Invert mutable list left/right moves
MutableList InvertMutableList(const MutableList &move_list)
{
    MutableList inverted = move_list;

    for (int s=0; s<MAX_PLAYER_SNAKES; s++)
    for (int m=0; m<ML_S; m++)
        inverted.moves[s][m] = invert_lr(inverted.moves[s][m]);

    return inverted;
}

void InitializeTurn(const State &current_state)
{
    int sm[MAX_PLAYER_SNAKES] = {};

    for (int i=0; i<SNAKES_PER_PLAYER; i++)
    {
        //Pick actual move by rival
        sm[i] = current_state.snakes[i + (1-PLAYER_ID)*SNAKES_PER_PLAYER].last_direction;
    }

    MutableList potential = rival_cache[sm[0]][sm[1]][sm[2]][sm[3]];
    if (potential.heuristic!=0) //Not initialized
        rival_list = potential;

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
    InitializeMoveList(player_list, INITIALIZE_TIME);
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

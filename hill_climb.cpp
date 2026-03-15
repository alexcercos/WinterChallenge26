#pragma GCC optimize("Ofast","unroll-all-loops","omit-frame-pointer","inline","unsafe-math-optimizations")
#pragma GCC option("arch=native","tune=native","no-zero-upper") //Enable AVX
#pragma GCC target("avx2")
#include <x86intrin.h> //AVX/SSE Extensions
#include <bits/stdc++.h> //All main STD libraries

using namespace std;
using namespace std::chrono;
// #define NDEBUG


#include "include/random.h"
#include "include/time.h"
#include "include/state.h"

State current_state;

struct MutableList
{
    //Can encode
    uint64_t moves[MAX_PLAYER_SNAKES][3];
    float heuristic; //To store best
};

void ExecuteActions(MutableList &best_action)
{
    //TODO
    cout<<"WAIT"<<endl;
}

void EvaluateCandidates(MutableList &own_moves, MutableList &rival_moves)
{
    //Evaluate moves (filter invalids), set heuristics in objects
    //-score diff
    //-"closeness" of snake heads to other own snake tails (for collaboration)
}

void AdversarialHillClimbing(uint64_t time_limit_mcs)
{
    //Substract used turn time
    //TODO
    //Use stack variables for speed? Or global?

    //Keep set of states for faster evaluation (track first mutated index)

    //Matrix of best for each rival move combination
}

int main()
{
    ReadGrid(); //timer start
    ReadSnakeIds();
    current_state.ReadTurnInputs(false);

    seed = time(NULL);

    //TODO add timers/iterations debug in cgarena format

    //TODO first turn

    //TODO initial HC
    // - first phase -> find highest value in least turns
    // - second phase -> start symmetric, store best combinations found for each counter-move (to reuse)
    AdversarialHillClimbing(FIRST_TURN_MCS); //TODO allocate time in 1st phase

    // ExecuteActions(); //TODO

    while (1)
    {
        State next_state = current_state;
        next_state.ReadTurnInputs();
        if (DeduceNextState(current_state, next_state))
        {

        }

        AdversarialHillClimbing(LIMIT_TURN_MCS);

        // ExecuteActions(); //TODO
    }
}

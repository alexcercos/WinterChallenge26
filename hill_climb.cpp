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

void ExecuteActions()
{
    //TODO
    cout<<"WAIT"<<endl;
}

int main()
{
    ReadGrid(); //timer start
    ReadSnakeIds();
    current_state.ReadTurnInputs(false);

    //TODO first turn

    //TODO initial HC
    // - first phase -> find highest value in least turns
    // - second phase -> start symmetric, store best combinations found for each counter-move (to reuse)

    ExecuteActions();

    while (1)
    {
        State next_state = current_state;
        next_state.ReadTurnInputs();
        if (DeduceNextState(current_state, next_state))
        {

        }

        //TODO second+ turn

        ExecuteActions();
    }
}

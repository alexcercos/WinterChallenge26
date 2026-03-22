#pragma GCC optimize("Ofast","unroll-all-loops","omit-frame-pointer","inline","unsafe-math-optimizations")
#pragma GCC option("arch=native","tune=native","no-zero-upper") //Enable AVX
#pragma GCC target("avx2")
#include <x86intrin.h> //AVX/SSE Extensions
#include <bits/stdc++.h> //All main STD libraries

using namespace std;
using namespace std::chrono;
// #define NDEBUG

#pragma region constants


#pragma endregion
//Includes (just those that don't need changes)
#include "include/random.h"
#include "include/state.h"

#pragma region mutations


#pragma endregion
#pragma region heuristic


#pragma endregion
#pragma region optimizer


#pragma endregion
#pragma region smitsimax


#pragma endregion
#pragma region aux funcs

void ToggleRemovedSnakes(uint64_t (&snk_mask)[GRID_SIZE])
{
    for (int i=0; i<GRID_SIZE; i++)
    {
        grid_columns[i] ^= snk_mask[i];
    }
}

void RemoveOpponentSnakes(State &state, bool is_player, uint64_t (&snk_mask)[GRID_SIZE])
{
    memset(snk_mask, 0, sizeof(snk_mask));
    int16_t rev_dff = is_player ? rival_diff : player_diff;

    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        if (!state.IsSnakeAlive(s+rev_dff)) continue;
        //Add to grid
        state.snakes[s+rev_dff].ToggleMaskFromGrid(snk_mask);
        //Remove from state
        state.KillSnake(s+rev_dff);
    }

    #ifndef NDEBUG //Cannot overlap
    for (int i=0; i<GRID_SIZE; i++)
        assert((grid_columns[i]&snk_mask[i])==0);
    #endif

    ToggleRemovedSnakes(snk_mask);
}

void ExecuteActions(State &state)
{
    //Print heuristic values in command?
}

void TurnExecution(State &state)
{

    //Call function (loop) for AHC rollouts

    ExecuteActions(state);
}


#pragma endregion

int main()
{
    int game_turn = 0;
    State actual_state;

    { //Initialization
        ReadGrid(cin);
        ReadSnakeIds(cin);

        State actual_state;
        actual_state.ReadTurnInputs(cin, false);
        
        seed = time(NULL);
    }

    { //TODO Optimize for disputes
    }

    TurnExecution(actual_state);

    while (1)
    {
        { //Init next turn
            game_turn++;
            actual_state.ReadTurnInputs(cin);
            actual_state.turn = game_turn;
        }
        
        TurnExecution(actual_state);
    }
}
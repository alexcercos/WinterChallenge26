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
    ostringstream oss;

    MutableList player_moves, rival_moves;
    player_moves.InitializeRandom();
    
    uint64_t cache_snakes[GRID_SIZE];
    State single_state = actual_state;
    RemoveOpponentSnakes(single_state, true, cache_snakes);

    //TODO optimize each power source, find "disputed", use difference in arrival times to bias heuristic

    uint32_t iterations = 0;
    OptimizeSinglePlayer<true>(single_state, player_moves, INITIAL_SINGLE_MCS, true, iterations);
    oss << "[PDATA]["<<game_turn<<"] sp_heuristic = "<<fixed<<setprecision(3)<<player_moves.heuristic<<endl;
    oss << "[PDATA]["<<game_turn<<"] sp_iterations = "<<iterations<<endl;
    oss << "[PDATA]["<<game_turn<<"] sp_time = "<<T_DURATION(turn_start, T_NOW)<<endl;
    cerr<<oss.str()<<endl;
    ToggleRemovedSnakes(cache_snakes);

    iterations = 0;
    rival_moves = InvertMutableList(player_moves);
    AdversarialOptimization(actual_state, player_moves, rival_moves, FIRST_TURN_MCS, iterations);
    oss.str("");
    oss << "[PDATA]["<<game_turn<<"] ply_heur = "<<fixed<<setprecision(3)<<player_moves.heuristic<<endl;
    oss << "[PDATA]["<<game_turn<<"] riv_heur = "<<fixed<<setprecision(3)<<rival_moves.heuristic<<endl;
    oss << "[PDATA]["<<game_turn<<"] a_iterations = "<<iterations<<endl;
    oss << "[PDATA]["<<game_turn<<"] a_time = "<<T_DURATION(turn_start, T_NOW);
    cerr<<oss.str()<<endl;

    ExecuteActions(actual_state, player_moves);

    while (1)
    {
        game_turn++;
        actual_state.ReadTurnInputs(cin);
        actual_state.turn = game_turn;
        
        player_moves.RemoveLastMove();
        rival_moves.RemoveLastMove();

        // Search optimal for player
        single_state = actual_state;
        RemoveOpponentSnakes(single_state, true, cache_snakes);
        iterations = 0;
        OptimizeSinglePlayer<false>(single_state, player_moves, NEXT_SINGLE_MCS, true, iterations);
        oss.str("");
        oss << "[PDATA]["<<game_turn<<"] sp_heuristic = "<<fixed<<setprecision(3)<<player_moves.heuristic<<endl;
        oss << "[PDATA]["<<game_turn<<"] sp_iterations = "<<iterations<<endl;
        oss << "[PDATA]["<<game_turn<<"] sp_time = "<<T_DURATION(turn_start, T_NOW)<<endl;
        cerr<<oss.str()<<endl;
        ToggleRemovedSnakes(cache_snakes);
        
        // Search optimal for rival
        single_state = actual_state;
        RemoveOpponentSnakes(single_state, false, cache_snakes);
        iterations = 0;
        OptimizeSinglePlayer<false>(single_state, rival_moves, NEXT_SINGLE_MCS*2, false, iterations);
        oss.str("");
        oss << "[PDATA]["<<game_turn<<"] sr_heuristic = "<<fixed<<setprecision(3)<<rival_moves.heuristic<<endl;
        oss << "[PDATA]["<<game_turn<<"] sr_iterations = "<<iterations<<endl;
        oss << "[PDATA]["<<game_turn<<"] sr_time = "<<T_DURATION(turn_start, T_NOW)<<endl;
        cerr<<oss.str()<<endl;
        ToggleRemovedSnakes(cache_snakes);

        iterations = 0;
        AdversarialOptimization(actual_state, player_moves, rival_moves, LIMIT_TURN_MCS, iterations);
        oss.str("");
        oss << "[PDATA]["<<game_turn<<"] ply_heur = "<<fixed<<setprecision(3)<<player_moves.heuristic<<endl;
        oss << "[PDATA]["<<game_turn<<"] riv_heur = "<<fixed<<setprecision(3)<<rival_moves.heuristic<<endl;
        oss << "[PDATA]["<<game_turn<<"] a_iterations = "<<iterations<<endl;
        oss << "[PDATA]["<<game_turn<<"] a_time = "<<T_DURATION(turn_start, T_NOW);
        cerr<<oss.str()<<endl;

        ExecuteActions(actual_state, player_moves);
    }
}

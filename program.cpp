#pragma GCC optimize("Ofast","unroll-all-loops","omit-frame-pointer","inline","unsafe-math-optimizations")
#pragma GCC option("arch=native","tune=native","no-zero-upper") //Enable AVX
#pragma GCC target("avx2")
#include <x86intrin.h> //AVX/SSE Extensions
#include <bits/stdc++.h> //All main STD libraries

using namespace std;
using namespace std::chrono;
// #define NDEBUG

constexpr int TOTAL_NODES = 50'000'000;

constexpr float UCB_exp = 2.0f;
constexpr float RandomRollout_Weight = 0.5f;

#include "include/lookup.h"
#include "include/random.h"
#include "include/time.h"
#include "include/state.h"

struct Node
{
    float score; //Score diff, map control?
    uint32_t first_child; //Always 4 child
    uint32_t visits;
    //Move encoded implicitly by index
};

State current_state;
int root_nodes[MAX_PLAYER_SNAKES*2];
uint32_t node_index;

void ExecuteActions()
{
    uint16_t snk_to_move = own_snakebots_mask;
    string command_str = "WAIT";
    while (snk_to_move>0) //Iterate
    {
        int s_i = __builtin_ctz(snk_to_move);
        snk_to_move &= (snk_to_move-1);
        
        if (current_state.snakes[s_i].body.size()==0)
            continue; //Killed snake
        //TODO Append best move
        //TODO change current_state (to keep at least own "losses" if hash fails)
        // command_str +=";"
    }
    current_state.SimulateTurn();
    cout << command_str << endl;
}

void UpdateNode(int node, float score)
{

}

float RandomRollout(State &st)
{
    float score = 0.0f;

    //TODO

    return score;
}

float RecursiveRollout(State &st, vector<pair<int,int>> &nodes)
{
    float score = 0.0f;
    vector<pair<int,int>> next_nodes;

    //TODO check st.turn <= MAX_TURNS
    //Check own or rival snake for score

    //TODO average score and random rollout score -> RandomRollout_Weight

    return score;
}

void SmitsimaxRollout(State st)
{
    //Selecting randomly -> could use next states map

    //TODO pass in internal function vector of {snake_id, node} (delete killed)
    //TODO consider only valid moves for next
    // UCB = avg_score + ex * sqrt(ln(visits_parent)) * (1 / sqrt(visits))
}

void GenerateNextStates(State &st, map<uint32_t,State> &next_states)
{
    next_states.clear();

    //Recursive? (iterate all snakes options)
}

int main()
{
    ReadGrid(); //timer start
    ReadSnakeIds();
    current_state.ReadTurnInputs(false);

    seed = time(NULL);
    map<uint32_t,State> next_states;
    GenerateNextStates(current_state, next_states);

    //Set symmetrical roots
    for (int i=0; i<SNAKES_PER_PLAYER; i++)
    {
        root_nodes[i] = i;
        root_nodes[SNAKES_PER_PLAYER + i] = i;
    }
    node_index = SNAKES_PER_PLAYER;
    for (int i=SNAKES_PER_PLAYER*2; i<MAX_PLAYER_SNAKES*2; i++)
        root_nodes[i] = -1; //Mark unused

    //Could use half time to decide and other half to compute with selected moves only?
    while (T_DURATION(turn_start, T_NOW) < FIRST_TURN_MCS)
    {
        SmitsimaxRollout(current_state);
    }

    ExecuteActions();

    while (1) 
    {
        current_state.ReadTurnInputs();
        uint32_t cs_hash = current_state.HashState();
        if (next_states.find(cs_hash)!=next_states.end())
            current_state = next_states[cs_hash];
        else
            cerr<<"Hash error!"<<endl;

        GenerateNextStates(current_state, next_states);

        while (T_DURATION(turn_start, T_NOW) < LIMIT_TURN_MCS)
        {
            SmitsimaxRollout(current_state);
        }

        ExecuteActions();
    }
}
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
constexpr int RandomRollout_Turns = 10;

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

Node sm_nodes[TOTAL_NODES];
uint32_t node_index;

State current_state;
int root_nodes[MAX_PLAYER_SNAKES*2];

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
        
        //Append best move
        uint32_t first_node = sm_nodes[root_nodes[snk_to_move]].first_child;
        float best_score = -FLT_MAX;
        int16_t best_move = 0;
        for (int m=0; m<3; m++)
        {
            int16_t curr_m = ALLOWED_MOVES[current_state.snakes[s_i].last_direction][m];
            float curr_sc = sm_nodes[first_node + curr_m].score;

            if (curr_sc > best_score)
            {
                best_score = curr_sc;
                best_move = curr_m;
            }
        }
        current_state.snakes[s_i].direction = best_move;
        command_str += ";" + to_string(s_i);
        command_str += " " + DNAME[best_move];
        //TODO add message here (score)
    }
    current_state.SimulateTurn();
    cout << command_str << endl;
}

void UpdateNode(int node, float score)
{
    sm_nodes[node].score = (sm_nodes[node].score * sm_nodes[node].visits + score) / float(sm_nodes[node].visits + 1);
    sm_nodes[node].visits++;
}

//Returns selected move (0-3)
uint32_t UCBSelect(int last_move, Node &parent)
{
    uint32_t best_move = ALLOWED_MOVES[last_move][0];
    float best_ucb = 0.0f;

    for (int m=0; m<3; m++)
    {
        int node = parent.first_child + ALLOWED_MOVES[last_move][m];

        if (sm_nodes[node].visits == 0)
            return ALLOWED_MOVES[last_move][m]; //Unvisited

        float sq_ln_p = parent.visits<=TOTAL_LOOKUP ? SQRT_LN_LOOKUP[parent.visits-1] : sqrtf(logf(parent.visits));
        float inv_sq_v = sm_nodes[node].visits<=TOTAL_LOOKUP ? INV_SQRT_LOOKUP[sm_nodes[node].visits-1] : 1.0f / sqrtf(sm_nodes[node].visits);

        float curr_ucb = sm_nodes[node].score + UCB_exp * sq_ln_p * inv_sq_v;

        if (curr_ucb > best_ucb)
        {
            best_ucb = curr_ucb;
            best_move = ALLOWED_MOVES[last_move][m];
        }
    }

    return best_move;
}

int16_t CalculateScoreDiff(State &st)
{
    int16_t score = st.score - st.rival_score;
    if (score==0)
    {
        if (st.losses>st.rival_losses) score--;
        if (st.losses<st.rival_losses) score++;
    }
    return score;
}

float RandomRollout(State &st)
{
    for (int t=0; t<RandomRollout_Turns; t++)
    {
        for (int s_i=0; s_i < SNAKES_PER_PLAYER*2; s_i++)
        {
            if (!st.snakes[s_i].alive) continue;

            int16_t move = ALLOWED_MOVES[st.snakes[s_i].direction][randMod(3)];
            st.snakes[s_i].direction = move;
        }

        st.SimulateTurn();
        if (st.IsTerminal()) break;
    }

    return CalculateScoreDiff(st);
}

//vector of {snake_id, node}
float RecursiveRollout(State &st, const vector<pair<int,int>> &nodes)
{
    float score = 0.0f;
    vector<pair<int,int>> next_nodes;

    bool expanded = false;

    for (auto[snake_i, node_i] : nodes)
    {
        if (!st.snakes[snake_i].alive) continue; //Snake killed, don't insert more nodes

        if (sm_nodes[node_i].first_child == 0)
        {
            sm_nodes[node_i].first_child = node_index;
            node_index+=4;
            expanded = true;
        }
        uint32_t move = UCBSelect(st.snakes[snake_i].direction, sm_nodes[node_i]);
        uint32_t next_i = sm_nodes[node_i].first_child + move;

        st.snakes[snake_i].direction = int16_t(move);
        next_nodes.push_back({snake_i, next_i});
    }

    //Play moves
    st.SimulateTurn();
    float curr_score = CalculateScoreDiff(st);

    if (st.IsTerminal()) score = curr_score;
    else if (expanded)
    {
        score = RandomRollout(st)* RandomRollout_Weight;
        score += curr_score * (1.0f - RandomRollout_Weight);
    }
    else score = RecursiveRollout(st, next_nodes);
    
    //Check own or rival snake for score
    for (auto[snake_i, node_i] : nodes)
    {
        bool own_snake = (own_snakebots_mask&(1U<<snake_i))>0;
        UpdateNode(node_i, own_snake ? score : -score);
    }

    return score;
}

void SmitsimaxRollout(State st)
{
    vector<pair<int,int>> nodes;

    //Add roots
    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        if (!st.snakes[i].alive) continue;
        nodes.push_back({i, root_nodes[i]});
    }

    RecursiveRollout(st, nodes);
}

void RecursiveGenerate(State &st, int select_snake, map<uint32_t,State> &next_states)
{
    if (select_snake==SNAKES_PER_PLAYER*2)
    {
        State new_st = st;
        new_st.SimulateTurn();
        uint32_t st_hash = new_st.HashState();
        
        if (next_states.find(st_hash)!=next_states.end()) return; //Repeated
        next_states[st_hash] = new_st;
        return;
    }

    if (!st.snakes[select_snake].alive)
    {
        RecursiveGenerate(st, select_snake+1, next_states);
        return;
    }

    for (int m=0; m<3; m++)
    {
        st.snakes[select_snake].direction = ALLOWED_MOVES[st.snakes[select_snake].last_direction][m];
        RecursiveGenerate(st, select_snake+1, next_states);
    }
}

void GenerateNextStates(const State &st, map<uint32_t,State> &next_states)
{
    next_states.clear();

    State new_sts = st;
    RecursiveGenerate(new_sts, 0, next_states);
}

void ResetRoots() //Should not occur
{
    memset(sm_nodes, 0, sizeof(Node) * node_index);
    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
        root_nodes[i] = i;
    
    node_index = SNAKES_PER_PLAYER*2;
    for (int i=SNAKES_PER_PLAYER*2; i<MAX_PLAYER_SNAKES*2; i++)
        root_nodes[i] = -1; //Mark unused
}

int main()
{
    ReadGrid(); //timer start
    ReadSnakeIds();
    current_state.ReadTurnInputs(false);

    seed = time(NULL);
    map<uint32_t,State> next_states;
    GenerateNextStates(current_state, next_states);
    cerr<<"Next states: "<<next_states.size()<<endl;

    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
        root_nodes[i] = i;
    
    node_index = SNAKES_PER_PLAYER*2;
    for (int i=SNAKES_PER_PLAYER*2; i<MAX_PLAYER_SNAKES*2; i++)
        root_nodes[i] = -1; //Mark unused

    //Could use half time to decide and other half to compute with selected moves only?
    int32_t iterations = 0;
    while (T_DURATION(turn_start, T_NOW) < FIRST_TURN_MCS)
    {
        SmitsimaxRollout(current_state);
        iterations++;

        // if (node_index>=TOTAL_NODES-10) break; //Prevent error (implement reuse nodes)
    }

    ExecuteActions();
    cerr<<"It.: "<<iterations<<" "<<T_DURATION(turn_start, T_NOW)<<" mcs Nodes: "<<node_index<<endl;

    while (1) 
    {
        current_state.ReadTurnInputs();
        uint32_t cs_hash = current_state.HashState();
        if (next_states.find(cs_hash)!=next_states.end())
        {
            current_state = next_states[cs_hash];
            ResetRoots(); //TODO set new roots -> reuse from tree
        }
        else
        {
            ResetRoots();
            cerr<<"Hash error!"<<endl;
        }


        GenerateNextStates(current_state, next_states);
        cerr<<"Next states: "<<next_states.size()<<endl;

        iterations = 0;
        while (T_DURATION(turn_start, T_NOW) < LIMIT_TURN_MCS)
        {
            SmitsimaxRollout(current_state);
            iterations++;
            // if (node_index>=TOTAL_NODES-10) break; //Prevent error (implement reuse nodes)
        }
        cerr<<"It.: "<<iterations<<" "<<T_DURATION(turn_start, T_NOW)<<" mcs Nodes: "<<node_index<<endl;

        ExecuteActions();
    }
}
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
constexpr float RandomRollout_Weight = 0.3f;
constexpr int RandomRollout_Turns = 10;

constexpr int NOISY_ROLLOUT_PCT = 10;
constexpr int NOISY_UCB_CHANCE = 5;
constexpr float TERMINAL_SCORE = 100.0;
constexpr float SNAKE_SCORE_WEIGHT = 0.6f;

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
uint32_t root_nodes[MAX_PLAYER_SNAKES*2];

void ExecuteActions()
{
    uint16_t snk_to_move = own_snakebots_mask;
    string command_str = "WAIT";

    cerr<<"Roots: ";
    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        cerr<<root_nodes[i]<<", ";
    }
    cerr<<endl;
    cerr<<"Rival snakes: "<<endl;
    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        if ((own_snakebots_mask&(1U<<i))>0) continue;
        if (!current_state.snakes[i].alive)
        {
            cerr<<"Snake "<<i<<" killed"<<endl;
            continue;
        }

        uint32_t first_node = sm_nodes[root_nodes[i]].first_child;
        float best_score = -FLT_MAX;
        int16_t best_move = 0;
        cerr<<"Snake "<<i<<":"<<endl;
        for (int m=0; m<3; m++)
        {
            int16_t curr_m = ALLOWED_MOVES[current_state.snakes[i].last_direction][m];
            float curr_sc = sm_nodes[first_node + curr_m].score;

            cerr<<" - "<<DNAME[curr_m]<<fixed<<setprecision(3)<<": "<<curr_sc<<endl;

            if (curr_sc > best_score)
            {
                best_score = curr_sc;
                best_move = curr_m;
            }
        }
    }
    cerr<<"Own snakes:"<<endl;
    while (snk_to_move>0) //Iterate
    {
        int s_i = __builtin_ctz(snk_to_move);
        snk_to_move &= (snk_to_move-1);
        
        if (!current_state.snakes[s_i].alive)
        {
            cerr<<"Snake "<<s_i<<" killed"<<endl;
            continue; //Killed snake
        }
        
        //Append best move
        uint32_t first_node = sm_nodes[root_nodes[s_i]].first_child;
        float best_score = -FLT_MAX;
        int16_t best_move = 0;
        cerr<<"Snake "<<s_i<<":"<<endl;
        for (int m=0; m<3; m++)
        {
            int16_t curr_m = ALLOWED_MOVES[current_state.snakes[s_i].last_direction][m];
            float curr_sc = sm_nodes[first_node + curr_m].score;

            cerr<<" - "<<DNAME[curr_m]<<fixed<<setprecision(3)<<": "<<curr_sc<<endl;

            if (curr_sc > best_score)
            {
                best_score = curr_sc;
                best_move = curr_m;
            }
        }
        current_state.snakes[s_i].direction = best_move;
        ostringstream oss;
        oss << fixed << setprecision(3) << best_score;

        command_str += ";" + std::to_string(s_i);
        command_str += " " + std::string(DNAME[best_move]);
        command_str += " " + oss.str(); //Extra Message
    }
    cout << command_str << endl;
}

void UpdateNode(int node, float score)
{
    //Limited to account for more recent updates
    sm_nodes[node].score = (sm_nodes[node].score * sm_nodes[node].visits + score) / float(sm_nodes[node].visits + 1);
    sm_nodes[node].visits++;
}

//Returns selected move (0-3)
uint32_t UCBSelect(int last_move, Node &parent)
{
    uint32_t best_move = ALLOWED_MOVES[last_move][0];
    float best_ucb = -FLT_MAX;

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

uint32_t NoisyUCBSelect(int last_move, Node &parent)
{
    // Occasional random move to "uncouple" and explore
    if (randMod(100)<NOISY_UCB_CHANCE)
    {
        return ALLOWED_MOVES[last_move][randMod(3)];
    }
    
    // Otherwise, do standard UCB
    return UCBSelect(last_move, parent);
}

float CalculateScoreDiff(State &st)
{
    //TODO more heuristics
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

            int16_t move = ALLOWED_MOVES[st.snakes[s_i].last_direction][randMod(3)];
            st.snakes[s_i].direction = move;
        }

        st.SimulateTurn<false>();
        if (st.IsTerminal()) break;
    }

    return CalculateScoreDiff(st);
}

//vector of {snake_id, node}
template<bool noisy_ucb>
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
        uint32_t move;
        if (noisy_ucb) move = NoisyUCBSelect(st.snakes[snake_i].direction, sm_nodes[node_i]);
        else move = UCBSelect(st.snakes[snake_i].direction, sm_nodes[node_i]);
        uint32_t next_i = sm_nodes[node_i].first_child + move;

        st.snakes[snake_i].direction = int16_t(move);
        next_nodes.push_back({snake_i, next_i});
    }

    //Play moves
    st.SimulateTurn<false>();
    float curr_score = CalculateScoreDiff(st);

    if (st.IsTerminal())
    {
        if (curr_score>0) score = TERMINAL_SCORE;
        else if (curr_score<0) score = -TERMINAL_SCORE;

        //Update next nodes
        for (auto[snake_i, node_i] : next_nodes)
        {
            bool own_snake = (own_snakebots_mask&(1U<<snake_i))>0;
            UpdateNode(node_i, own_snake ? curr_score : -curr_score);
        }
    }
    else if (expanded)
    {
        score = RandomRollout(st)* RandomRollout_Weight;
        score += curr_score * (1.0f - RandomRollout_Weight);
    }
    else score = RecursiveRollout<noisy_ucb>(st, next_nodes);
    
    //Check own or rival snake for score
    for (auto[snake_i, node_i] : nodes)
    {
        float agg_score = st.snake_scores[snake_i] * SNAKE_SCORE_WEIGHT + score * (1.0f - SNAKE_SCORE_WEIGHT);
        bool own_snake = (own_snakebots_mask&(1U<<snake_i))>0;
        UpdateNode(node_i, own_snake ? agg_score : -agg_score);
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

    if (randMod(100)<10) //Noisy rollout (decouple)
        RecursiveRollout<true>(st, nodes);
    else //Standard rollout
        RecursiveRollout<false>(st, nodes);
    
}


bool FindOpponentMoves(State &st, int snake_idx, uint64_t target_hash)
{
    // Base case: all opponent snakes have been assigned a move
    if (snake_idx == SNAKES_PER_PLAYER * 2)
    {
        State test_st = st;
        test_st.SimulateTurn<false>();
        return test_st.HashState() == target_hash;
    }

    if (!st.snakes[snake_idx].alive)
        return FindOpponentMoves(st, snake_idx + 1, target_hash);

    // Try all 3 valid moves for this opponent snake
    for (int m = 0; m < 3; m++)
    {
        st.snakes[snake_idx].direction = ALLOWED_MOVES[st.snakes[snake_idx].last_direction][m];
        
        if (FindOpponentMoves(st, snake_idx + 1, target_hash))
            return true; 
    }

    return false;
}

bool DeduceNextState(State &st, const State &new_state)
{
    uint64_t t_hash = new_state.HashState();

    State test_st = st;
    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        if (!new_state.snakes[i].alive) continue;
        auto [x1,y1] = new_state.snakes[i].body[1];
        auto [xh,yh] = new_state.snakes[i].body[0];

        if (x1<xh) test_st.snakes[i].direction = D_RIGHT;
        else if (x1>xh) test_st.snakes[i].direction = D_LEFT;
        else if (y1<yh) test_st.snakes[i].direction = D_DOWN;
        else test_st.snakes[i].direction = D_UP;
    }
    test_st.SimulateTurn<false>();

    uint64_t new_hash = test_st.HashState();

    if (t_hash == new_hash)
    {
        st = test_st;
        return true;
    }
    else
    {
        cerr<<"Non equal:"<<endl;
        //Print states
        for (int x=X_DISP; x<X_DISP+WIDTH; x++)
        {
            if (test_st.power_bitmask[x] != new_state.power_bitmask[x])
            {
                cerr<<"Power at "<<(x-X_DISP)<<hex<<": "<<test_st.power_bitmask[x]
                    << "!="<< new_state.power_bitmask[x]<<dec<<endl;
            }
        }
        cerr<<"Snakes: "<<endl;
        for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
        {
            if (test_st.snakes[i].alive)
            {
                cerr<<"T ID "<<i<<": ";
                for (auto &[x, y] : test_st.snakes[i].body)
                    cerr<<"("<<x-X_DISP<<","<<y-Y_DISP<<") ";
                cerr<<endl;
            }
            if (new_state.snakes[i].alive)
            {
                cerr<<"N ID "<<i<<": ";
                for (auto &[x, y] : new_state.snakes[i].body)
                    cerr<<"("<<x-X_DISP<<","<<y-Y_DISP<<") ";
                cerr<<endl;
            }
        }
    }

    // Start recursion from the first opponent snake
    if (FindOpponentMoves(st, SNAKES_PER_PLAYER, t_hash))
    {
        st.SimulateTurn<false>();
        return true;
    }

    cerr << "WARN: State deduction failed!" << endl;
    st = new_state;
    return false;
}

void ResetRoots() //Should not occur
{
    // memset(sm_nodes, 0, sizeof(Node) * node_index);
    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        root_nodes[i] = node_index;
        node_index++;
    }
}

void SetNewRoots(const State &st)
{
    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        if (!st.snakes[i].alive) continue;

        uint32_t old_root = root_nodes[i];
        uint32_t move = st.snakes[i].last_direction;

        root_nodes[i] = sm_nodes[old_root].first_child + move;
    }
}

int main()
{
    ReadGrid(); //timer start
    ReadSnakeIds();
    current_state.ReadTurnInputs(false);

    // seed = time(NULL);

    for (uint32_t i=0; i<SNAKES_PER_PLAYER*2; i++)
        root_nodes[i] = i;
    node_index = SNAKES_PER_PLAYER*2;

    //Could use half time to decide and other half to compute with selected moves only?
    int32_t iterations = 0;
    while (T_DURATION(turn_start, T_NOW) < FIRST_TURN_MCS)
    {
        SmitsimaxRollout(current_state);
        iterations++;
    }

    ExecuteActions();
    cerr<<"It.: "<<iterations<<" "<<T_DURATION(turn_start, T_NOW)<<" mcs Nodes: "<<node_index<<endl;

    while (1) 
    {
        State next_state = current_state;
        next_state.ReadTurnInputs();
        if (DeduceNextState(current_state, next_state))
        {
            // SetNewRoots(current_state);
            ResetRoots();
        }
        else
        {
            ResetRoots();
            cerr<<"Hash error!"<<endl;
        }

        iterations = 0;
        current_state.ResetSnakeScores();
        while (T_DURATION(turn_start, T_NOW) < LIMIT_TURN_MCS)
        {
            SmitsimaxRollout(current_state);
            iterations++;
        }
        cerr<<"It.: "<<iterations<<" "<<T_DURATION(turn_start, T_NOW)<<" mcs Nodes: "<<node_index<<endl;

        ExecuteActions();
    }
}
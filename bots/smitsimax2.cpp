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
constexpr float SNAKE_SCORE_WEIGHT = 0.2f;

constexpr size_t TOTAL_LOOKUP = 100000;

constexpr array<float, TOTAL_LOOKUP> make_sqrt_ln_lookup()
{
    array<float, TOTAL_LOOKUP> arr{};

    for (size_t i = 0; i < TOTAL_LOOKUP; i++)
        arr[i] = sqrtf(logf(i+1));

    return arr;
}

constexpr array<float, TOTAL_LOOKUP> make_inv_sqrt_lookup()
{
    array<float, TOTAL_LOOKUP> arr{};

    for (size_t i = 0; i < TOTAL_LOOKUP; ++i)
        arr[i] = 1.0 / sqrtf(i+1);
    
    return arr;
}

//Works live
constinit array<float, TOTAL_LOOKUP> SQRT_LN_LOOKUP = make_sqrt_ln_lookup();
constinit array<float, TOTAL_LOOKUP> INV_SQRT_LOOKUP = make_inv_sqrt_lookup();
uint64_t seed = 0x12345678;

inline uint64_t xorshift32()
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

inline float fast_random()
{
    uint32_t x = uint32_t(xorshift32());
    x = (x >> 9) | 0x3f800000;   // IEEE 754 trick
    float f;
    memcpy(&f, &x, sizeof(float)); // avoid strict-aliasing UB
    return f - 1.0f;
}

inline uint64_t randMod(uint64_t n)
{
    uint64_t x = xorshift32() >> 32;
    uint64_t m = x * n;
    return m >> 32;
}

inline float randFloat()
{
    return float(randMod(65536))/65535.0f;
}

constexpr uint64_t FIRST_TURN_MCS = 970'000;
constexpr uint64_t LIMIT_TURN_MCS = 45'000;

#define TIME_UNIT microseconds
#define CLOCK_USED system_clock
time_point<CLOCK_USED> turn_start;

#define T_NOW (CLOCK_USED::now())
#define T_DURATION(start,end) (duration_cast<TIME_UNIT>((end) - (start)).count())

#include "time.h" //Turn initialization

constexpr int MAX_PLAYER_SNAKES = 4;
constexpr int MAX_WIDTH = 45; //Can go out of bounds though
constexpr int MAX_HEIGHT = 30;
constexpr int MAX_TURNS = 200;

constexpr int X_DISP = 10; //Displace in mask lookup position
constexpr int Y_DISP = 64 - MAX_HEIGHT;
constexpr int GRID_COLS = MAX_WIDTH + X_DISP*2;

int WIDTH;
int HEIGHT;
int SNAKES_PER_PLAYER;
uint16_t own_snakebots_mask = 0; //To store player snake ids

//Grid, ignore too high in cells or out of bounds greater than X_DISP
//Constant for all game, in cols for fall computations
uint64_t grid_columns[GRID_COLS];

constexpr int D_UP = 0;
constexpr int D_DOWN = 1;
constexpr int D_LEFT = 2;
constexpr int D_RIGHT = 3;
constexpr int ALLOWED_MOVES[4][3] = {
    {0, 2, 3}, //Up
    {1, 2, 3}, //Down
    {0, 1, 2}, //Left
    {0, 1, 3}, //Right
};

constexpr int DX[] = {0, 0, -1, 1};
constexpr int DY[] = {-1, 1, 0, 0};
const string DNAME[] = {"UP","DOWN","LEFT","RIGHT"};

void ReadGrid()
{
    int my_id;
    cin >> my_id >> WIDTH >> HEIGHT; cin.ignore();
    turn_start = T_NOW;

    for (int i = 0; i < HEIGHT; i++)
    {
        string row;
        getline(cin, row);

        for (int j = 0; j < WIDTH; j++)
        {
            if (row[j] == '#')
                grid_columns[X_DISP + j] |= (1ULL << (i+Y_DISP));
        }
    }
}

void ReadSnakeIds()
{
    cin >> SNAKES_PER_PLAYER; cin.ignore();

    for (int i = 0; i < SNAKES_PER_PLAYER; i++)
    {
        int id;
        cin >> id; cin.ignore();
        own_snakebots_mask |= (1U<<id);
    }
    
    for (int i = 0; i < SNAKES_PER_PLAYER; i++)
    {
        //Don't care
        int opp_snakebot_id;
        cin >> opp_snakebot_id; cin.ignore();
    }
}

struct Snake
{
    int16_t direction; //Up by default (0)
    int16_t last_direction;

    int16_t min_w, max_w; //Bounds (for bitmask calculation)
    deque<uint64_t> masks; //Deque to remove left or right (if 0)
    bool alive = true;
    //Snake body, could be empty
    deque<pair<int16_t,int16_t>> body;

    void ClearSnake();
    void ProcessInputs(string body_str);
    
    void DropByOne(); //Drop snake body 1 cell
    void CheckEmptyMask(int16_t tx);

    void RemoveTail();
    void AddHead(int16_t x, int16_t y);
    void RemoveHead();
    bool CheckKilled(); //Reset if less than 3
};

void Snake::ClearSnake()
{
    body.clear();
    masks.clear();
    max_w = -1;
    min_w = GRID_COLS;
    alive = false;
}

void Snake::ProcessInputs(string body_str)
{
    //Should be empty
    assert(!alive);
    assert(body.empty());
    assert(masks.empty());
    alive = true; //Set alive
    
    vector<pair<int16_t,int16_t>> parts;
    stringstream ss(body_str);
    string segment;

    // Split
    while (getline(ss, segment, ':'))
    {
        int x, y;
        sscanf(segment.c_str(), "%d,%d", &x, &y);
        parts.emplace_back(X_DISP + x, Y_DISP + y);
        min_w = (min_w > X_DISP+x) ? X_DISP + x : min_w;
        max_w = (max_w < X_DISP+x) ? X_DISP + x : max_w;
    }
    // AVOID CHECKING BORDER (has clamped values)
    min_w = max(min_w, int16_t(1));
    max_w = min(max_w, int16_t(GRID_COLS-2));

    //Initialize masks
    for (int c=min_w; c<=max_w; c++)
    {
        masks.push_back(0U);
    }

    for (auto [x,y] : parts)
    {
        //Clamp values OOB
        body.push_back({clamp(x, int16_t(0), int16_t(GRID_COLS-1)),y}); //Head->Tail
        if (x>=1 && x<GRID_COLS-1)
            masks[x-min_w] |= (1ULL << y);
    }
}

void Snake::DropByOne()
{
    //Drop mask
    for (uint64_t &m : masks)
        m <<= 1;
    
    //Drop body segments
    for (auto &seg : body)
    {
        seg.second++; // y+=1
    }
}

void Snake::CheckEmptyMask(int16_t tx)
{
    //Remove empty mask
    if (masks[tx-min_w] == 0)
    {
        if (tx==min_w)
        {
            masks.pop_front();
            min_w++;
        }
        else
        {
            assert(tx==max_w); //Should not be in middle
            masks.pop_back();
            max_w--;
        }
    }
}

void Snake::RemoveTail()
{
    auto [tx,ty] = body.back();
    body.pop_back();
    if (tx>=1 && tx<GRID_COLS-1)
    {
        masks[tx-min_w] &= (~(1ULL<<ty));
        CheckEmptyMask(tx);
    }
}

void Snake::AddHead(int16_t x, int16_t y)
{
    body.push_front({x,y});
    if (x<min_w && x>=1)
    {
        min_w = x;
        masks.push_front(0U);
    }
    if (x>max_w && x<GRID_COLS-1)
    {
        max_w = x;
        masks.push_back(0U);
    }
    if (x>=1 && x<GRID_COLS-1)
    {
        masks[x-min_w] |= (1ULL<<y);
    }
}

bool Snake::CheckKilled()
{
    if (body.size()<3)
    {
        ClearSnake();
        return true;
    }
    return false;
}

void Snake::RemoveHead()
{
    auto [hx,hy] = body.front();
    body.pop_front();
    direction = last_direction; //Keep last facing dir

    if (hx>=1 && hx<GRID_COLS-1)
    {
        masks[hx-min_w] &= (~(1ULL<<hy));
        CheckEmptyMask(hx);
    }
}

struct State
{
    uint64_t power_bitmask[GRID_COLS];
    int16_t powers_left;

    int16_t turn;
    
    int16_t score, rival_score;
    int16_t losses, rival_losses;
    int16_t snakes_left, rival_snakes_left;
    
    Snake snakes[MAX_PLAYER_SNAKES*2];
    float snake_scores[MAX_PLAYER_SNAKES*2];

    void ResetSnakeScores();

    void RemoveSnake(int snake_id);
    void UpdateScore(int snake_id, int16_t score_diff);
    void UpdateScoreDropSnake(int snake_id);

    template<bool dbg> void SimulateTurn();
    void ReadTurnInputs(bool set_time=true);
    uint64_t HashState() const; //For next turn identification (or simulation errors?)

    bool IsTerminal();
};

void State::ResetSnakeScores()
{
    for (int i=0; i<MAX_PLAYER_SNAKES*2; i++)
        snake_scores[i] = 0;
}

void State::RemoveSnake(int snake_id)
{
    if ((own_snakebots_mask&(1U<<snake_id))>0)
    {
        snakes_left--;
        assert(snakes_left>=0);
    }
    else
    {
        rival_snakes_left--;
        assert(rival_snakes_left>=0);
    }
}

void State::UpdateScore(int snake_id, int16_t score_diff)
{
    if ((own_snakebots_mask&(1U<<snake_id))>0)
    {
        score += score_diff;
        if (score_diff<0) losses -= score_diff;
        assert(score>=0);
        assert(losses>=0);
    }
    else //Rival
    {
        rival_score += score_diff;
        if (score_diff<0) rival_losses -= score_diff;
        assert(rival_score>=0);
        assert(rival_losses>=0);
    }
    snake_scores[snake_id] += score_diff;
}

void State::UpdateScoreDropSnake(int snake_id)
{
    int total_lost = snakes[snake_id].body.size();
    if ((own_snakebots_mask&(1U<<snake_id))>0)
    {
        score -= total_lost;
        assert(score>=0);
    }
    else //Rival
    {
        rival_score -= total_lost;
        assert(rival_score>=0);
    }
    snake_scores[snake_id] -= total_lost;
}

template<bool dbg>
void State::SimulateTurn()
{
    turn++;

    if (dbg) cerr<<"Simulate turn "<<turn<<endl;
    //Moves SHOULD be set on snakes directions

    //Do moves
    pair<int16_t,int16_t> next_heads[SNAKES_PER_PLAYER*2];
    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        if (!snakes[i].alive)
        {
            if (dbg) cerr<<"M: Snake "<<i<<" dead"<<endl;
            assert(snakes[i].body.size()==0);
            continue;
        }
        auto [x,y] = snakes[i].body.front();
        x+=DX[snakes[i].direction];
        y+=DY[snakes[i].direction];
        next_heads[i] = {clamp(x, int16_t(0), int16_t(GRID_COLS-1)),y};
        if (dbg) cerr<<"M: Snake "<<i<<" "<<DNAME[snakes[i].direction]<<" next head (wo/clamp): "<<x-X_DISP<<","<<y-Y_DISP<<endl;
    }

    //Do eats
    set<pair<int16_t,int16_t>> eaten;
    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        if (!snakes[i].alive) continue;

        auto [x,y] = next_heads[i];
        if (((power_bitmask[x]>>y)&1ULL)==0)
        {
            snakes[i].RemoveTail();
        }
        else
        {
            if (dbg) cerr<<"E: Snake "<<i<<" eats "<<x-X_DISP<<","<<y-Y_DISP<<endl;
            eaten.insert({x,y});
            UpdateScore(i, 1);
        }
    }
    //Update power masks
    for (auto [x,y] : eaten)
    {
        power_bitmask[x] &= (~(1ULL<<y));
        powers_left--;
    }

    uint64_t solid_parts[GRID_COLS];
    memcpy(solid_parts, grid_columns, sizeof(grid_columns));

    //Add snake bodies (tail already removed)
    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        if (!snakes[i].alive) continue;

        int16_t min_w = snakes[i].min_w;
        for (int wx=snakes[i].min_w; wx<=snakes[i].max_w; wx++)
        {
            solid_parts[wx] |= snakes[i].masks[wx - min_w];
        }
    }

    //Do beheadings
    uint32_t collided_snakes = 0;

    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        if (!snakes[i].alive) continue;

        auto [x,y] = next_heads[i];
        if (((solid_parts[x]>>y)&1ULL)==0)
        {
            snakes[i].AddHead(x,y);
        }
        else //Remove head (check if >=3 after tail removed)
        {
            collided_snakes |= (1U << i); //Wall collision
            snakes[i].direction = snakes[i].last_direction; //Keep same facing

            if (snakes[i].CheckKilled())
            {
                if (dbg) cerr<<"B1: Snake "<<i<<" killed!"<<endl;
                UpdateScore(i, -3);
            }
            else
            {
                if (dbg) cerr<<"B1: Snake "<<i<<" collided"<<endl;
                UpdateScore(i, -1);
            }
        }
    }
    //Check head-head collisions
    for (int i = 0; i < SNAKES_PER_PLAYER*2-1; i++)
    {
        if (!snakes[i].alive) continue;

        for (int j = i+1; j < SNAKES_PER_PLAYER*2; j++)
        {
            if (!snakes[j].alive) continue;

            //Loops this way to avoid 3-way collision errors (double deletion)
            if (next_heads[i] == next_heads[j])
            {
                if (dbg) cerr<<"B2: Head-head collision "<<i<<"-"<<j<<endl;
                if ((collided_snakes&(1U << i))==0)
                {
                    snakes[i].RemoveHead();
                    if (snakes[i].CheckKilled())
                    {
                        if (dbg) cerr<<"B2: Snake "<<i<<" killed!"<<endl;
                        UpdateScore(i, -3);
                    }
                    else
                    {
                        if (dbg) cerr<<"B2: Snake "<<i<<" collided"<<endl;
                        UpdateScore(i, -1);
                    }
                }
                if ((collided_snakes&(1U << j))==0)
                {
                    snakes[j].RemoveHead();
                    if (snakes[j].CheckKilled())
                    {
                        if (dbg) cerr<<"B2: Snake "<<j<<" killed!"<<endl;
                        UpdateScore(j, -3);
                    }
                    else
                    {
                        if (dbg) cerr<<"B2: Snake "<<j<<" collided"<<endl;
                        UpdateScore(j, -1);
                    }
                }

                collided_snakes |= (1U << i);
                collided_snakes |= (1U << j);
            }
        }
    }
    //Set new direction
    for (int i = 0; i < SNAKES_PER_PLAYER*2; i++)
        snakes[i].last_direction = snakes[i].direction;
    
    //Add power as solid objects (and remove snakes)
    for (int x=0; x<GRID_COLS; x++)
    {
        solid_parts[x] = grid_columns[x] | power_bitmask[x];
    }

    //Do falls
    uint16_t remaining_snakes = 0;
    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        if (!snakes[i].alive) continue;
        remaining_snakes |= (1U<<i);
    }
    int current_fall = 1; //1 for no fall

    while (remaining_snakes>0 && current_fall<HEIGHT)
    {
        bool found_support = false;
        uint16_t check = remaining_snakes;
        while (check>0) //Iterate
        {
            int s_i = __builtin_ctz(check);
            check &= (check-1); // e.g. 1100 & 1011

            int16_t min_w = snakes[s_i].min_w;
            for (int w=min_w; w<=snakes[s_i].max_w; w++)
            {
                uint64_t supports = solid_parts[w] & (snakes[s_i].masks[w - min_w]<<1); //One extra for overlaps
                if (supports>0)
                {
                    found_support = true;
                    if (dbg) cerr<<"F: Snake "<<s_i<<" found support ("<<(current_fall-1)<<")"<<endl;
                    // Add snake masks
                    for (int m=min_w; m<=snakes[s_i].max_w; m++)
                    {
                        solid_parts[m] |= snakes[s_i].masks[m - min_w];
                    }
                    remaining_snakes &= (~(1U<<s_i));
                    break;
                }
            }
        }
        if (!found_support)
        {
            current_fall++;
            //Drop snakes
            uint16_t check = remaining_snakes;
            while (check>0) //Iterate
            {
                int s_i = __builtin_ctz(check);
                check &= (check-1);
                snakes[s_i].DropByOne();
            }
        }
    }
    //Remove out of bounds snakes (remaining)
    while (remaining_snakes>0) //Iterate
    {
        int s_i = __builtin_ctz(remaining_snakes);
        remaining_snakes &= (remaining_snakes-1);
        if (dbg) cerr<<"F: Snake "<<s_i<<" Out of bounds"<<endl;
        UpdateScoreDropSnake(s_i);
        snakes[s_i].ClearSnake();
    }

    if (dbg) cerr<<"Score: "<<score<<" ("<<losses<<") - "<<rival_score<<" ("<<rival_losses<<")"<<endl;
}

bool State::IsTerminal()
{
    return rival_snakes_left==0 || snakes_left==0 || powers_left==0 || turn >= MAX_TURNS;
}

void State::ReadTurnInputs(bool set_time /*=true*/)
{
    cin >> powers_left; cin.ignore();
    turn_start = T_NOW;
    
    memset(power_bitmask, 0, sizeof(power_bitmask));
    
    for (int i = 0; i < powers_left; i++)
    {
        int x, y;
        cin >> x >> y; cin.ignore();
        power_bitmask[X_DISP + x] |= (1ULL << (y + Y_DISP));
    }
    int snakebot_count;
    cin >> snakebot_count; cin.ignore();

    score = 0;
    rival_score = 0;

    //Clear snakes just in case
    for (int i = 0; i < MAX_PLAYER_SNAKES*2; i++)
    {
        snakes[i].ClearSnake();
    }

    snakes_left = 0;
    rival_snakes_left = 0;

    for (int i = 0; i < snakebot_count; i++)
    {
        int s_i;
        string body;
        cin >> s_i >> body; cin.ignore();

        if ((own_snakebots_mask&(1U<<s_i))>0)
            snakes_left++;
        else
            rival_snakes_left++;

        snakes[s_i].ProcessInputs(body);

        //Add scores
        UpdateScore(s_i, snakes[s_i].body.size());
    }
}

uint64_t State::HashState() const
{
    const uint64_t FNV_PRIME = 0x100000001b3ULL;
    uint64_t hash = 0xcbf29ce484222325ULL;
    
    // Power masks
    for (int x=X_DISP; x<X_DISP+WIDTH; x++)
    {
        hash ^= power_bitmask[x];
        hash *= FNV_PRIME;
    }

    //Snakes
    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        hash ^= uint64_t(i); //Snake ID (in case of empty)
        hash *= FNV_PRIME;

        if (!snakes[i].alive) continue;
        
        //Add all snake parts in order
        for (auto &[x, y] : snakes[i].body)
        {
            hash ^= uint64_t(x);
            hash *= FNV_PRIME;
            hash ^= uint64_t(y);
            hash *= FNV_PRIME;
        }
    }

    return hash;
}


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
        if (curr_score>0) score += TERMINAL_SCORE;
        else if (curr_score<0) score -= TERMINAL_SCORE;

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
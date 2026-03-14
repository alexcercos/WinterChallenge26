#pragma once
#include <bits/stdc++.h>

using namespace std;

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

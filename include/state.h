#pragma once
#include <bits/stdc++.h>

using namespace std;

#include "bitwise.h"
#include "time.h"
#include "deque.h"

constexpr int MAX_PLAYER_SNAKES = 4;
constexpr int MAX_WIDTH = 44; //Can go out of bounds though
constexpr int MAX_HEIGHT = 24;
constexpr int MAX_TURNS = 200;

constexpr int X_DISP = 10; //Displace in mask lookup position
constexpr int Y_DISP = 64 - MAX_HEIGHT - 8; //Some margin for down-drops
constexpr int GRID_SIZE = 64; //For simmetry purposes

constexpr uint32_t D_UP = 0;     // 00
constexpr uint32_t D_DOWN = 1;   // 01
constexpr uint32_t D_LEFT = 2;   // 10
constexpr uint32_t D_RIGHT = 3;  // 11

constexpr int16_t DX[] = {0, 0, -1, 1};
constexpr int16_t DY[] = {-1, 1, 0, 0};
const string DNAME[] = {"UP","DOWN","LEFT","RIGHT"};

inline uint64_t calc_move(int dx, int dy)
{
    assert(dx!=dy);
    assert(dx<=1);
    assert(dx>=-1);
    assert(dy<=1);
    assert(dy>=-1);
    if (dx < 0) return D_LEFT;
    if (dx > 0) return D_RIGHT;
    if (dy < 0) return D_UP;
    return D_DOWN;
}

inline bool invalid_move(uint32_t prev_move, uint32_t move) { return (prev_move ^ move) == 1U; }
inline bool out_of_bounds(int16_t x, int16_t y) { return (x<0 || x>=GRID_SIZE || y<0 || y>=GRID_SIZE); }

int WIDTH, HEIGHT;
int SNAKES_PER_PLAYER;
int PLAYER_ID;
int player_diff, rival_diff; //Offsets for ID

inline bool IsPlayerSnake(int id) { return (id>=SNAKES_PER_PLAYER) == PLAYER_ID; }
inline int16_t MirrorX(int16_t x) { return (WIDTH - 1 - (x-X_DISP)) + X_DISP; }

uint64_t grid_columns[GRID_SIZE];

pair<int16_t,int16_t> dispute_matrix[GRID_SIZE][GRID_SIZE];
vector<pair<int16_t,int16_t>> powers_list;

int dispute_insertions = 0;
int dispute_player = 0;
int dispute_rival = 0;

//Return advantage over rival
inline int16_t InsertDispute(int16_t x, int16_t y, int16_t turn, bool is_player)
{
    auto [pl,rv] = dispute_matrix[x][y];
    if (is_player)
    {
        if ((pl==0) || (turn < pl))
        {
            if ((pl==0) || (pl==MAX_TURNS)) dispute_player++;
            pl = turn;
            dispute_insertions++;
        }
        if (rv==0) rv = MAX_TURNS;
    }
    else
    {
        if ((rv==0) || (turn < rv))
        {
            if ((rv==0) || (rv==MAX_TURNS)) dispute_rival++;
            rv = turn;
            dispute_insertions++;
        }
        if (pl==0) pl = MAX_TURNS;
    }
    
    dispute_matrix[x][y] = make_pair(pl,rv);

    return is_player ? (turn-rv) : (turn-pl);
}

#pragma region Snake

struct Snake
{
    uint64_t mask[GRID_SIZE];
    SnakeDeque body;

    uint16_t next_move; //Up by default (0) move to perform in simulate

    int16_t min_w, max_w; //Bounds (for bitmask calculation)
    int16_t max_h; 

    void ClearSnake();
    bool ProcessInputs(string body_str); //Return false if OOB (kill)
    
    void DropSnake(int fall);
    void CheckEmptyMask(int16_t tx);
    void CheckMaxHeight(int16_t y);

    void RemoveTail();
    void AddHead(int16_t x, int16_t y);
    void RemoveHead();
    bool IsKilled() { return body.size<3; }

    void ToggleMaskFromGrid(uint64_t (&cols)[GRID_SIZE]);
};

void Snake::ClearSnake()
{
    memset(&body, 0, sizeof(body));
    memset(mask, 0, sizeof(mask));
    max_h = 0;
    max_w = 0;
    min_w = GRID_SIZE-1;
}

void Snake::DropSnake(int fall)
{
    if (fall==0) return;

    //Drop mask
    for (int i=min_w; i<=max_w; i++)
        mask[i] <<= fall;
    
    max_h += fall;
    body.apply_fall(fall);
}

void Snake::CheckEmptyMask(int16_t tx)
{
    if (mask[tx]>0) return;

    if (tx==min_w) 
        min_w++;
    else
    {
        assert(tx==max_w);
        max_w--;
    }
}

void Snake::CheckMaxHeight(int16_t y)
{
    if (y!=max_h) return;

    uint64_t combined = 0;
    for (int x = min_w; x <=max_w; x++)
        combined |= mask[x];

    max_h = (combined == 0) ? 0 : 63 - __builtin_clzll(combined);
}

void Snake::RemoveTail()
{
    int16_t tx = body.tail_x;
    int16_t ty = body.tail_y;
    body.pop_back();
    assert(check_bit(mask[tx], ty));
    toggle_bit(mask[tx], ty);
    CheckEmptyMask(tx);
    CheckMaxHeight(ty);
}

void Snake::AddHead(int16_t x, int16_t y)
{
    body.push_front(x,y);

    min_w = x < min_w ? x : min_w;
    max_w = x > max_w ? x : max_w;
    max_h = y > max_h ? y : max_h;
    assert(!check_bit(mask[x], y));
    toggle_bit(mask[x], y);
}

void Snake::RemoveHead()
{
    int16_t hx = body.head_x;
    int16_t hy = body.head_y;
    body.pop_front();
    assert(check_bit(mask[hx], hy));
    toggle_bit(mask[hx], hy);
    CheckEmptyMask(hx);
    CheckMaxHeight(hy);
}

void Snake::ToggleMaskFromGrid(uint64_t (&cols)[GRID_SIZE])
{
    for (int x=min_w; x<=max_w; x++)
        cols[x] ^= mask[x];
}

#pragma endregion
#pragma region State

struct TurnInfo //For heuristics
{
    //Eats weighted with dispute matrix
    float player_eats, rival_eats;
    int16_t player_losses, rival_losses;
    int16_t player_kills, rival_kills;
};

struct alignas(32) State
{
    Snake snakes[MAX_PLAYER_SNAKES*2];

    uint64_t cache_snakemask[GRID_SIZE]; //For mutations
    uint64_t power_bitmask[GRID_SIZE]; //Save bits
    int16_t powers_left;

    int16_t score, rival_score;
    int16_t snakes_left, rival_snakes_left;
    //Don't consider losses for simplification
    
    uint16_t alive_snake_mask;
    int16_t turn;

    inline bool HasPower(int16_t x, int16_t y) { return check_bit(power_bitmask[x],y); }

    inline bool IsSnakeAlive(int s) const { return check_bit(alive_snake_mask, s); }

    inline void KillSnake(int s);
    inline void CollideSnake(int s, TurnInfo &info);

    void UpdateScore(int snake_id, int16_t score_diff);

    template<bool mirror>
    void SimulateTurn(TurnInfo &info);
    template<typename ST>
    void ReadTurnInputs(ST &stream, bool reset_disp, bool set_time=true);

    inline bool IsTerminal() const { return rival_snakes_left==0 || snakes_left==0 || powers_left==0 || turn >= MAX_TURNS; }
};

void State::KillSnake(int s)
{
    assert(IsSnakeAlive(s));

    toggle_bit(alive_snake_mask, s);
    if (IsPlayerSnake(s))
        snakes_left--;
    else
        rival_snakes_left--;
    
    UpdateScore(s, -snakes[s].body.size);
    snakes[s].ClearSnake();
}

void State::CollideSnake(int s, TurnInfo &info)
{
    assert(IsSnakeAlive(s));

    if (snakes[s].IsKilled())
    {
        if (IsPlayerSnake(s)) info.player_kills++;
        else info.rival_kills++;
        KillSnake(s);
    }
    else
    {
        if (IsPlayerSnake(s)) info.player_losses++;
        else info.rival_losses++;
        UpdateScore(s, -1);
    }
}

void State::UpdateScore(int snake_id, int16_t score_diff)
{
    if (IsPlayerSnake(snake_id))
    {
        score += score_diff;
        assert(score>=0);
    }
    else //Rival
    {
        rival_score += score_diff;
        assert(rival_score>=0);
    }
}

#pragma region simulate state

template<bool mirror> //In single play, use always player 0
void State::SimulateTurn(TurnInfo &info)
{
    turn++;

    memset(cache_snakemask, 0, sizeof(cache_snakemask));
    info = {};

    // ---------Do moves---------

    pair<int16_t,int16_t> next_heads[MAX_PLAYER_SNAKES*2];
    for (int s = 0; s < MAX_PLAYER_SNAKES * 2; s++)
    {
        if (!IsSnakeAlive(s)) continue;

        auto& snake = snakes[s];
        assert(!invalid_move(snake.body.get_last_move(), snake.next_move));
        
        int16_t x = snake.body.head_x + DX[snake.next_move];
        int16_t y = snake.body.head_y + DY[snake.next_move];
        next_heads[s] = make_pair(x, y);

        if (out_of_bounds(x,y))
        {
            KillSnake(s);
            if (IsPlayerSnake(s)) info.player_kills++;
            else info.rival_kills++;
        }
    }

    // ---------Do eats---------
    pair<int16_t,int16_t> eaten[MAX_PLAYER_SNAKES*2] = {}; //0,0 is always empty

    for (int s = 0; s < MAX_PLAYER_SNAKES * 2; s++)
    {
        if (!IsSnakeAlive(s)) continue;

        auto [x,y] = next_heads[s];

        if (HasPower(x, y))
        {
            UpdateScore(s, 1);

            //Insert new item
            eaten[s] = make_pair(x,y);

            //Insert to matrix
            bool is_player = IsPlayerSnake(s);
            int16_t advantage = InsertDispute(x, y, turn, is_player);
            if (mirror)
            {
                InsertDispute(MirrorX(x), y, turn, !is_player);
            }

            //CAPPED (lower score with more advantage)
            float adv_factor = max(MIN_DISPUTE_VALUE, min(expf(-advantage/5.0f), MAX_DISPUTE_VALUE));

            if (IsPlayerSnake(s)) info.player_eats+=adv_factor;
            else info.rival_eats+=adv_factor;
        }
        else //Remove tail
        {
            int16_t tx = snakes[s].body.tail_x;
            int16_t ty = snakes[s].body.tail_y;
            snakes[s].RemoveTail();
        }
    }

    for (int e=0; e<MAX_PLAYER_SNAKES * 2; e++)
    {
        auto [x,y] = eaten[e];
        if (check_bit(power_bitmask[x],y))
        {
            powers_left--;
            if (mirror) //Remove mirror power source
            {
                int16_t mx = MirrorX(x);
                if (check_bit(power_bitmask[mx],y)) //Could be in dispute (pick by 2 snakes)
                    powers_left--;
                clear_bit(power_bitmask[mx], y);
            }
        }
        clear_bit(power_bitmask[x], y);
    }

    // ---------Do beheadings---------

    uint64_t solid_parts[GRID_SIZE] = {};
    for (int s = 0; s < MAX_PLAYER_SNAKES * 2; s++)
    {
        if (!IsSnakeAlive(s)) continue;
        snakes[s].ToggleMaskFromGrid(solid_parts);
    }

    uint32_t collided_snakes = 0;

    for (int s = 0; s < MAX_PLAYER_SNAKES * 2; s++)
    {
        if (!IsSnakeAlive(s)) continue;

        auto [x,y] = next_heads[s];

        if (check_bit(grid_columns[x]|solid_parts[x], y))
        {
            //Remove head (check if >=3 after tail removed)
            set_bit(collided_snakes, s);
            CollideSnake(s, info);
        }
        else
        {
            snakes[s].AddHead(x,y);
        }
    }
    //Check head-head collisions
    for (int i = 0; i < MAX_PLAYER_SNAKES*2-1; i++)
    {
        if (!IsSnakeAlive(i)) continue;
        for (int j = i+1; j < MAX_PLAYER_SNAKES*2; j++)
        {
            if (!IsSnakeAlive(j)) continue;
            if (next_heads[i] == next_heads[j])
            {
                //Don't toggle, head not added yet
                if (!check_bit(collided_snakes, i))
                {
                    snakes[i].RemoveHead();
                    CollideSnake(i, info);
                }
                if (!check_bit(collided_snakes, j))
                {
                    snakes[j].RemoveHead();
                    CollideSnake(j, info);
                }
                set_bit(collided_snakes, i);
                set_bit(collided_snakes, j);
            }
        }
    }
    
    for (int x=0; x<GRID_SIZE; x++)
    {
        solid_parts[x] = grid_columns[x] | power_bitmask[x];
    }

    // ---------Do falls---------
    uint16_t remaining_snakes = alive_snake_mask;
    int current_fall = 0;

    while (remaining_snakes>0 && current_fall<GRID_SIZE)
    {
        bool found_support = false;
        uint16_t check = remaining_snakes;
        while (check>0)
        {
            int s_i = __builtin_ctz(check);
            remove_lowest_set_bit(check);
            auto &snake = snakes[s_i];

            int snake_fall = current_fall + snake.max_h;
            if (snake_fall >= GRID_SIZE)
            {
                //Excedes bounds, kill
                KillSnake(s_i);
                if (IsPlayerSnake(s_i)) info.player_kills++;
                else info.rival_kills++;
                clear_bit(remaining_snakes, s_i);
                continue;
            }
            int16_t min_w = snake.min_w;
            int16_t max_w = snake.max_w;
            for (int w=min_w; w <= max_w; w++)
            {
                uint64_t supports = solid_parts[w] & (snakes[s_i].mask[w]<<(current_fall+1));
                if (supports>0)
                {
                    snake.DropSnake(current_fall);
                    snake.ToggleMaskFromGrid(solid_parts);
                    clear_bit(remaining_snakes, s_i);
                    found_support = true;
                    break;
                }
            }
        }
        if (!found_support) current_fall++;
    }

    for (int s = 0; s < MAX_PLAYER_SNAKES * 2; s++)
    {
        if (!IsSnakeAlive(s)) continue;
        snakes[s].ToggleMaskFromGrid(cache_snakemask);
    }
}

#pragma endregion //Simulate state
#pragma endregion //State
#pragma region inputs

template<typename ST>
void ReadGrid(ST &stream)
{
    memset(grid_columns, 0, sizeof(grid_columns));
    stream >> PLAYER_ID >> WIDTH >> HEIGHT; stream.ignore();
    turn_start = T_NOW;

    for (int i = 0; i < HEIGHT; i++)
    {
        string row;
        getline(stream, row);

        for (int j = 0; j < WIDTH; j++)
        {
            if (row[j] == '#')
                grid_columns[X_DISP + j] |= (1ULL << (i+Y_DISP));
        }
    }
}

template<typename ST>
void ReadSnakeIds(ST &stream)
{
    stream >> SNAKES_PER_PLAYER; stream.ignore();
    player_diff = SNAKES_PER_PLAYER*PLAYER_ID;
    rival_diff = SNAKES_PER_PLAYER*(1-PLAYER_ID);

    //Only for the assertions (but required)
    for (int i = 0; i < SNAKES_PER_PLAYER; i++)
    {
        int id;
        stream >> id; stream.ignore();
        assert(IsPlayerSnake(id));
    }
    
    for (int i = 0; i < SNAKES_PER_PLAYER; i++)
    {
        int opp_id;
        stream >> opp_id; stream.ignore();
        assert(!IsPlayerSnake(opp_id));
    }
}

bool Snake::ProcessInputs(string body_str)
{
    //Snake should be empty
    assert(body.size==0);
    
    stringstream ss(body_str);
    string segment;

    // Split
    while (getline(ss, segment, ':'))
    {
        int x, y;
        sscanf(segment.c_str(), "%d,%d", &x, &y);

        x+=X_DISP;
        y+=Y_DISP;
        if (x<0 || x>=GRID_SIZE || y<0 || y>=GRID_SIZE)
        {
            cerr<<"WARNING: snake out of bounds!!"<<endl;
            ClearSnake();
            return false; //Kill snake
        }

        body.push_back(int16_t(x), int16_t(y));
        
        min_w = (min_w > x) ?  x : min_w;
        max_w = (max_w < x) ?  x : max_w;
        max_h = (max_h < y) ?  y : max_h;
        assert(!check_bit(mask[x], y));
        set_bit(mask[x], y);
    }
    return true;
}

template<typename ST>
void State::ReadTurnInputs(ST &stream, bool reset_disp, bool set_time /*=true*/)
{
    memset(this, 0, sizeof(*this));

    stream >> powers_left; stream.ignore();
    turn_start = T_NOW;
    
    // memset(power_bitmask, 0, sizeof(power_bitmask));
    // memset(cache_snakemask, 0, sizeof(cache_snakemask));
    powers_list.clear();
    for (int i = 0; i < powers_left; i++)
    {
        int x, y;
        stream >> x >> y; stream.ignore();
        power_bitmask[X_DISP + x] |= (1ULL << (y + Y_DISP));
        powers_list.push_back({X_DISP + x, y + Y_DISP});
        if (reset_disp)
        {
            dispute_matrix[X_DISP+x][y+Y_DISP] = make_pair(0,0);
            dispute_insertions = 0;
            dispute_player = 0;
            dispute_rival = 0;
        }
    }
    int snakebot_count;
    stream >> snakebot_count; stream.ignore();

    score = 0;
    rival_score = 0;

    //Clear snakes just in case
    for (int i = 0; i < MAX_PLAYER_SNAKES*2; i++)
    {
        snakes[i].ClearSnake();
    }

    snakes_left = 0;
    rival_snakes_left = 0;
    alive_snake_mask = 0;

    for (int i = 0; i < snakebot_count; i++)
    {
        int s_i;
        string body;
        stream >> s_i >> body; stream.ignore();
        assert(!IsSnakeAlive(s_i));

        if (!snakes[s_i].ProcessInputs(body))
            continue; //Out of bounds

        snakes[s_i].ToggleMaskFromGrid(cache_snakemask);
        toggle_bit(alive_snake_mask, s_i);

        if (IsPlayerSnake(s_i))
            snakes_left++;
        else
            rival_snakes_left++;

        //Add scores
        UpdateScore(s_i, snakes[s_i].body.size);
    }
}

#pragma endregion

#pragma once
#include <bits/stdc++.h>

using namespace std;

#include "bitwise.h"
#include "constants.h"
#include "time.h"
#include "deque.h"

int WIDTH, HEIGHT;
int SNAKES_PER_PLAYER;
int PLAYER_ID;

inline bool IsPlayerSnake(int id) { return (id>=SNAKES_PER_PLAYER) == PLAYER_ID; }

uint64_t grid_columns[GRID_SIZE];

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
    void CheckMaxHeigth(int16_t y);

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

void Snake::CheckMaxHeigth(int16_t y)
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
    CheckMaxHeigth(ty);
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
    CheckMaxHeigth(hy);
}

void Snake::ToggleMaskFromGrid(uint64_t (&cols)[GRID_SIZE])
{
    for (int x=min_w; x<=max_w; x++)
        cols[x] ^= mask[x];
}

#pragma endregion
#pragma region State

struct State
{
    Snake snakes[MAX_PLAYER_SNAKES*2];

    uint64_t power_bitmask[MAX_WIDTH]; //Save bits
    int16_t powers_left;

    int16_t score, rival_score;
    int16_t snakes_left, rival_snakes_left;
    //Don't consider losses for simplification
    
    uint16_t alive_snake_mask;

    inline bool HasPower(int16_t x, int16_t y) { return check_bit(power_bitmask[x],y); }

    inline bool IsSnakeAlive(int s) const { return check_bit(alive_snake_mask, s); }
    inline void ToggleSnake(int s) { toggle_bit(alive_snake_mask, s); }

    inline void KillSnake(int s);
    inline void CollideSnake(int s);

    void UpdateScore(int snake_id, int16_t score_diff);

    void SimulateTurn();
    void ReadTurnInputs(bool set_time=true);
    uint64_t HashState() const;

    inline bool IsTerminal() const { return rival_snakes_left==0 || snakes_left==0 || powers_left==0; }
};

void State::KillSnake(int s)
{
    assert(IsSnakeAlive(s));

    ToggleSnake(s);
    if (IsPlayerSnake(s))
        snakes_left--;
    else
        rival_snakes_left--;
    
    UpdateScore(s, -snakes[s].body.size);
    snakes[s].ClearSnake();
}

void State::CollideSnake(int s)
{
    assert(IsSnakeAlive(s));

    if (snakes[s].IsKilled())
        KillSnake(s);
    else
        UpdateScore(s, -1);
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

void State::SimulateTurn()
{
    uint64_t solid_parts[GRID_SIZE] = {};

    // ---------Do moves---------

    pair<int16_t,int16_t> next_heads[SNAKES_PER_PLAYER*2];
    for (int s = 0; s < SNAKES_PER_PLAYER * 2; s++)
    {
        if (!IsSnakeAlive(s)) continue;

        auto& snake = snakes[s];
        assert(!invalid_move(snake.body.get_last_move(), snake.next_move));
        
        int16_t x = snake.body.head_x + DX[snake.next_move];
        int16_t y = snake.body.head_y + DY[snake.next_move];
        next_heads[s] = make_pair(x, y);

        if (out_of_bounds(x,y))
            KillSnake(s);
        else
            snake.ToggleMaskFromGrid(solid_parts);
    }

    // ---------Do eats---------

    int16_t total_eats = 0;
    pair<int16_t,int16_t> eaten[MAX_PLAYER_SNAKES*2];

    for (int s = 0; s < SNAKES_PER_PLAYER * 2; s++)
    {
        if (!IsSnakeAlive(s)) continue;

        auto [x,y] = next_heads[s];

        if (HasPower(x, y))
        {
            UpdateScore(s, 1);

            //Insert new item
            eaten[total_eats] = make_pair(x,y); 
            total_eats++;

            for (int e=0; e<total_eats-1; e++)
            {
                auto [ex,ey] = eaten[e];
                if (ex==x && ey==y) //Already eaten, ignore item
                {
                    total_eats--;
                    break;
                }
            }
        }
        else //Remove tail
        {
            int16_t tx = snakes[s].body.tail_x;
            int16_t ty = snakes[s].body.tail_y;
            snakes[s].RemoveTail();
            //Remove tail
            assert(check_bit(solid_parts[tx], ty));
            clear_bit(solid_parts[tx], ty);
        }
    }

    for (int e=0; e<total_eats; e++)
    {
        auto [x,y] = eaten[e];
        clear_bit(power_bitmask[x], y);
        powers_left--;
    }

    // ---------Do beheadings---------

    uint32_t collided_snakes = 0;

    for (int s = 0; s < SNAKES_PER_PLAYER * 2; s++)
    {
        if (!IsSnakeAlive(s)) continue;

        auto [x,y] = next_heads[s];

        if (check_bit(grid_columns[x]|solid_parts[x], y))
        {
            //Remove head (check if >=3 after tail removed)
            set_bit(collided_snakes, s);
            CollideSnake(s);
        }
        else
        {
            //Don't add bit to avoid early collisions
            snakes[s].AddHead(x,y);
        }
    }
    //Check head-head collisions
    for (int i = 0; i < SNAKES_PER_PLAYER*2-1; i++)
    {
        if (!IsSnakeAlive(i)) continue;
        for (int j = i+1; j < SNAKES_PER_PLAYER*2; j++)
        {
            if (!IsSnakeAlive(j)) continue;
            if (next_heads[i] == next_heads[j])
            {
                //Don't toggle, head not added yet
                if (!check_bit(collided_snakes, i))
                {
                    snakes[i].RemoveHead();
                    CollideSnake(i);
                }
                if (!check_bit(collided_snakes, j))
                {
                    snakes[j].RemoveHead();
                    CollideSnake(j);
                }
                set_bit(collided_snakes, i);
                set_bit(collided_snakes, j);
            }
        }
    }
    //Add snake heads to mask
    for (int i = 0; i < SNAKES_PER_PLAYER*2; i++)
    {
        if (check_bit(collided_snakes, i)) continue; //Could not move
        int16_t x = snakes[i].body.head_x;
        int16_t y = snakes[i].body.head_y;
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
            int s_i = lowest_set_bit(check);
            remove_lowest_set_bit(check);
            auto &snake = snakes[s_i];

            if (current_fall > GRID_SIZE - snake.max_h)
            {
                //Excedes bounds, kill
                KillSnake(s_i);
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
                    snake.ToggleMaskFromGrid(solid_parts);
                    snake.DropSnake(current_fall);
                    clear_bit(remaining_snakes, s_i);
                    found_support = true;
                }
            }
        }
        if (!found_support) current_fall++;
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

        if (!IsSnakeAlive(i)) continue;
        
        //Add all snake parts in order
        hash ^= uint64_t(snakes[i].body.tail_x);
        hash *= FNV_PRIME;
        hash ^= uint64_t(snakes[i].body.tail_y);
        hash *= FNV_PRIME;
        for (int x=snakes[i].min_w; x <= snakes[i].max_w; x++)
        {
            hash ^= uint64_t(snakes[i].mask[x]);
            hash *= FNV_PRIME;
        }
        hash ^= uint64_t(snakes[i].body.head_x);
        hash *= FNV_PRIME;
        hash ^= uint64_t(snakes[i].body.head_y);
        hash *= FNV_PRIME;
    }

    return hash;
}

#pragma endregion
#pragma region inputs

void ReadGrid()
{
    cin >> PLAYER_ID >> WIDTH >> HEIGHT; cin.ignore();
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

    //Only for the assertions (but required)
    for (int i = 0; i < SNAKES_PER_PLAYER; i++)
    {
        int id;
        cin >> id; cin.ignore();
        assert(IsPlayerSnake(id));
    }
    
    for (int i = 0; i < SNAKES_PER_PLAYER; i++)
    {
        int opp_id;
        cin >> opp_id; cin.ignore();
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
        mask[x] ^= (1ULL << y);
    }
    return true;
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
        //TODO list? calculate heuristics?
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
    alive_snake_mask = 0;

    for (int i = 0; i < snakebot_count; i++)
    {
        int s_i;
        string body;
        cin >> s_i >> body; cin.ignore();
        assert(!IsSnakeAlive(s_i));

        if (!snakes[s_i].ProcessInputs(body))
            continue; //Out of bounds

        ToggleSnake(s_i);

        if (IsPlayerSnake(s_i))
            snakes_left++;
        else
            rival_snakes_left++;

        //Add scores
        UpdateScore(s_i, snakes[s_i].body.size);
    }
}

#pragma endregion
#pragma region Deduce State

bool FindOpponentMoves(State &st, int snake_idx, uint64_t target_hash)
{
    // Base case: all opponent snakes have been assigned a move
    if (snake_idx == SNAKES_PER_PLAYER * 2)
    {
        State test_st = st;
        test_st.SimulateTurn();
        return test_st.HashState() == target_hash;
    }

    if ((st.alive_snake_mask&(1U<<snake_idx))==0)
        return FindOpponentMoves(st, snake_idx + 1, target_hash);

    for (int m = 0; m < 4; m++)
    {
        if (invalid_move(st.snakes[snake_idx].body.get_last_move(), m))
            continue;
        st.snakes[snake_idx].next_move = m;
        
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
        if ((new_state.alive_snake_mask&(1U<<i))==0)
            continue;
        
        test_st.snakes[i].next_move = new_state.snakes[i].body.get_last_move();
    }
    test_st.SimulateTurn();

    uint64_t new_hash = test_st.HashState();

    if (t_hash == new_hash)
    {
        st = test_st;
        cerr<<"Deduced state"<<endl;
        return true;
    }
    else
    {
        cerr<<"Non equal"<<endl;
    }

    // Start recursion from the first opponent snake
    if (FindOpponentMoves(st, SNAKES_PER_PLAYER, t_hash))
    {
        st.SimulateTurn();
        return true;
    }

    cerr << "WARN: State deduction failed!" << endl;
    st = new_state;
    return false;
}

#pragma endregion

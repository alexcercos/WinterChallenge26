#pragma once
#include <bits/stdc++.h>

using namespace std;

#include "time.h" //Turn initialization

constexpr int MAX_PLAYER_SNAKES = 4;
constexpr int MAX_WIDTH = 45; //Can go out of bounds though
constexpr int MAX_HEIGHT = 30;
constexpr int MAX_TURNS = 200;

constexpr int X_DISP = 10; //Displace in mask lookup position
constexpr int Y_DISP = 64 - MAX_HEIGHT + 10; //Some margin for down-drops
constexpr int GRID_COLS = 64; //For simmetry purposes

int WIDTH;
int HEIGHT;
int SNAKES_PER_PLAYER;
int PLAYER_ID;

//Grid, ignore too high in cells or out of bounds greater than X_DISP
//Constant for all game, in cols for fall computations
uint64_t grid_columns[GRID_COLS];
uint64_t grid_checksum;

uint64_t gridColumnsChecksum()
{
    const uint64_t FNV_PRIME = 0x100000001b3ULL;
    uint64_t hash = 0xcbf29ce484222325ULL;

    for (int i=0; i<GRID_COLS; i++)
    {
        hash ^= grid_columns[i];
        hash *= FNV_PRIME;
    }

    return hash;
}

constexpr int D_UP = 0;     // 00
constexpr int D_DOWN = 1;   // 01
constexpr int D_LEFT = 2;   // 10
constexpr int D_RIGHT = 3;  // 11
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

    //Set checksum, must stay the same
    grid_checksum = gridColumnsChecksum();
}

void ReadSnakeIds()
{
    cin >> SNAKES_PER_PLAYER; cin.ignore();

    //Only for the assertions
    for (int i = 0; i < SNAKES_PER_PLAYER; i++)
    {
        int id;
        cin >> id; cin.ignore();
        assert(id>=(SNAKES_PER_PLAYER*PLAYER_ID));
        assert(id<(SNAKES_PER_PLAYER*(PLAYER_ID+1)));
    }
    
    for (int i = 0; i < SNAKES_PER_PLAYER; i++)
    {
        int opp_id;
        cin >> opp_id; cin.ignore();
        assert(opp_id>=(SNAKES_PER_PLAYER*(1-PLAYER_ID)));
        assert(opp_id<(SNAKES_PER_PLAYER*PLAYER_ID));
    }
}

inline bool IsPlayerSnake(int id)
{
    return (id>=SNAKES_PER_PLAYER) == PLAYER_ID;
}

//Assume clamped x-y, even if limits have undefined behavior (should not happen)
struct Snake
{
    uint16_t next_direction; //Up by default (0), contains last attempted move
    uint16_t last_direction; //Contains current orientation of snake head

    int16_t min_w, max_w; //Bounds (for bitmask calculation)
    uint64_t mask[GRID_COLS];
    //Snake body, could be empty
    deque<pair<int16_t,int16_t>> body; 
    //TODO uint move mask (keep first-last coords, reconstruct the rest)
    //TODO keep real and clamped coordinates? (head/tail)

    void ClearSnake();
    void ProcessInputs(string body_str);
    
    void DropSnake(int fall);
    void CheckEmptyMask(int16_t tx);

    void RemoveTail();
    void AddHead(int16_t x, int16_t y);
    void RemoveHead();
    bool CheckKilled(); //Reset if less than 3

    void ToggleMaskFromGrid(uint64_t (&cols)[GRID_COLS]); //For either deletions/insertions
};

void Snake::ClearSnake()
{
    body.clear();
    memset(mask, 0, sizeof(mask));
    max_w = 0;
    min_w = GRID_COLS-1;
}

void Snake::ProcessInputs(string body_str)
{
    //Should be empty
    assert(body.empty());
    
    stringstream ss(body_str);
    string segment;

    // Split
    while (getline(ss, segment, ':'))
    {
        int16_t x, y;
        sscanf(segment.c_str(), "%d,%d", &x, &y);
        //TODO insert correctly in newer body deque (clamp after compare)

        x = clamp(x + X_DISP, 0, GRID_COLS-1);
        y = clamp(y + Y_DISP, 0, 63);
        
        min_w = (min_w > x) ?  x : min_w;
        max_w = (max_w < x) ?  x : max_w;
        body.push_back({x, y});
        mask[x] ^= (1ULL << y);
    }
}

void Snake::DropSnake(int fall)
{
    if (fall==0) return;

    //Drop mask
    for (int i=min_w; i<=max_w; i++)
        mask[i] <<= fall;
    
    //Drop body segments
    for (auto &seg : body)
        seg.second+=fall; 
}

void Snake::CheckEmptyMask(int16_t tx)
{
    if (mask[tx]>0) return;
    if (tx==min_w)
        min_w++;
    else if (tx==max_w)
        max_w--;
}

void Snake::RemoveTail()
{
    auto [tx,ty] = body.back();
    body.pop_back();

    mask[tx] ^= (1ULL<<ty);
    CheckEmptyMask(tx);
}

void Snake::AddHead(int16_t x, int16_t y)
{
    body.push_front({x,y});

    min_w = x < min_w ? x : min_w;
    max_w = x > max_w ? x : max_w;

    mask[x] ^= (1ULL<<y);
}

void Snake::RemoveHead()
{
    auto [hx,hy] = body.front();
    body.pop_front();

    mask[hx] ^= (1ULL<<hy);
    CheckEmptyMask(hx);
}

bool Snake::CheckKilled()
{
    return body.size()<3;
}

void Snake::ToggleMaskFromGrid(uint64_t (&cols)[GRID_COLS])
{
    for (int x=min_w; x<=max_w; x++)
        cols[x] ^= mask[x];
}

struct State
{
    uint64_t power_bitmask[GRID_COLS];
    uint64_t all_snake_bitmask[GRID_COLS];
    int16_t powers_left;

    int16_t turn;
    
    int16_t score, rival_score;
    int16_t losses, rival_losses;
    int16_t snakes_left, rival_snakes_left;
    
    Snake snakes[MAX_PLAYER_SNAKES*2];
    uint16_t alive_snake_mask;

    void RemoveSnake(int snake_id);
    void UpdateScore(int snake_id, int16_t score_diff);
    void UpdateScoreDropSnake(int snake_id);

    template<bool dbg> void SimulateTurn();
    void ReadTurnInputs(bool set_time=true);
    uint64_t HashState() const; //For next turn identification (or simulation errors?)
    bool ValidateAllSnakeMask();

    bool IsTerminal();
};

void State::RemoveSnake(int snake_id)
{
    if (IsPlayerSnake(snake_id))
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
    if (IsPlayerSnake(snake_id))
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
}

void State::UpdateScoreDropSnake(int snake_id)
{
    int total_lost = snakes[snake_id].body.size();
    if (IsPlayerSnake(snake_id))
    {
        score -= total_lost;
        assert(score>=0);
    }
    else //Rival
    {
        rival_score -= total_lost;
        assert(rival_score>=0);
    }
}

template<bool dbg>
void State::SimulateTurn()
{
    turn++;

    if (dbg) cerr<<"Simulate turn "<<turn<<endl;
    //Moves SHOULD be set on snakes next directions

    //Do moves
    pair<int16_t,int16_t> next_heads[SNAKES_PER_PLAYER*2];
    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        if ((alive_snake_mask&(1U<<i))==0)
        {
            if (dbg) cerr<<"M: Snake "<<i<<" dead"<<endl;
            assert(snakes[i].body.size()==0);
            continue;
        }
        assert(snakes[i].next_direction != (snakes[i].last_direction ^ 1U )); //Would be an invalid move
        auto [x,y] = snakes[i].body.front();
        x+=DX[snakes[i].next_direction];
        y+=DY[snakes[i].next_direction];
        next_heads[i] = {clamp(x, 0, GRID_COLS-1), clamp(y,0,63)};
        if (dbg) cerr<<"M: Snake "<<i<<" "<<DNAME[snakes[i].next_direction]<<" next head (wo/clamp): "<<x-X_DISP<<","<<y-Y_DISP<<endl;
    }

    //Do eats
    set<pair<int16_t,int16_t>> eaten;
    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        if ((alive_snake_mask&(1U<<i))==0)
            continue;
        
        auto [x,y] = next_heads[i];
        if (((power_bitmask[x]>>y)&1ULL)==0)
        {
            snakes[i].RemoveTail();
            all_snake_bitmask[x] ^= (1ULL<<y);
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
        power_bitmask[x] ^= (1ULL<<y);
        powers_left--;
    }

    //Do beheadings
    uint32_t collided_snakes = 0;

    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        if ((alive_snake_mask&(1U<<i))==0)
            continue;

        auto [x,y] = next_heads[i];
        uint64_t walls = grid_columns[x] | all_snake_bitmask[x];
        if (((walls>>y)&1ULL)==0)
        {
            snakes[i].AddHead(x,y);
        }
        else //Remove head (check if >=3 after tail removed)
        {
            collided_snakes |= (1U << i); //Wall collision

            if (snakes[i].CheckKilled())
            {
                if (dbg) cerr<<"B1: Snake "<<i<<" killed!"<<endl;
                UpdateScore(i, -3);
                //Remove from bitmask
                snakes[i].ToggleMaskFromGrid(all_snake_bitmask);
                snakes[i].ClearSnake();
                alive_snake_mask ^= (1U << i);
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
        if ((alive_snake_mask&(1U<<i))==0)
            continue;

        for (int j = i+1; j < SNAKES_PER_PLAYER*2; j++)
        {
            if ((alive_snake_mask&(1U<<j))==0)
                continue;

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
                        //Remove from bitmask
                        snakes[i].ToggleMaskFromGrid(all_snake_bitmask);
                        snakes[i].ClearSnake();
                        alive_snake_mask ^= (1U << i);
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
                        //Remove from bitmask
                        snakes[j].ToggleMaskFromGrid(all_snake_bitmask);
                        snakes[j].ClearSnake();
                        alive_snake_mask ^= (1U << j);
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
    {
        if ((collided_snakes & (1U << i)) > 0) continue; //Could not move
        snakes[i].last_direction = snakes[i].next_direction;
    }
    //Add snake heads to mask
    for (int i = 0; i < SNAKES_PER_PLAYER*2; i++)
    {
        if ((collided_snakes & (1U << i)) > 0) continue; //Could not move
        auto [x,y] = snakes[i].body.front();
        all_snake_bitmask[x] ^= (1ULL<<y);
    }
    
    //Add power as solid objects
    uint64_t solid_parts[GRID_COLS];
    for (int x=0; x<GRID_COLS; x++)
    {
        solid_parts[x] = grid_columns[x] | power_bitmask[x];
    }

    //Do falls
    uint16_t remaining_snakes = alive_snake_mask;

    int current_fall = 0; //1 for no fall
    int snake_fall[MAX_PLAYER_SNAKES*2] = {};

    while (remaining_snakes>0 && current_fall<HEIGHT)
    {
        //Initial full check
        uint64_t supports_found = 0;
        for (int x=0; x<GRID_COLS; x++)
        {
            supports_found |= (solid_parts[x] & (all_snake_bitmask[x]<<(current_fall+1)));
        }

        if (supports_found==0) //No support found
        {
            current_fall++;
            continue;
        }

        //One must be contained
        uint16_t check = remaining_snakes;
        while (check>0) //Iterate
        {
            int s_i = __builtin_ctz(check);
            check &= (check-1); // e.g. 1100 & 1011

            int16_t min_w = snakes[s_i].min_w;
            int16_t max_w = snakes[s_i].max_w;
            for (int w=min_w; w <= max_w; w++)
            {
                uint64_t supports = solid_parts[w] & (snakes[s_i].mask[w]<<(current_fall+1)); //Has one extra for overlaps
                if (supports>0)
                {
                    snake_fall[s_i] = current_fall;
                    if (dbg) cerr<<"F: Snake "<<s_i<<" found support ("<<current_fall<<")"<<endl;

                    // Add snake masks to solid parts
                    for (int m=min_w; m <= max_w; m++)
                        solid_parts[m] |= (snakes[s_i].mask[m]<<current_fall);
                    
                    // Remove from all snake bitmask
                    for (int m=min_w; m <= max_w; m++)
                        all_snake_bitmask[m] ^= snakes[s_i].mask[m];

                    snakes[s_i].DropSnake(current_fall);
                    
                    remaining_snakes ^= (1U<<s_i);
                    break;
                }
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

    //Update all snakes mask
    //Solid parts contains grid + power + supported snakes
    for (int x=0; x<GRID_COLS; x++)
    {
        all_snake_bitmask[x] = solid_parts[x] ^ (grid_columns[x] | power_bitmask[x]);
    }

    assert(ValidateAllSnakeMask());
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
    alive_snake_mask = 0;
    memset(all_snake_bitmask, 0, sizeof(all_snake_bitmask));

    for (int i = 0; i < snakebot_count; i++)
    {
        int s_i;
        string body;
        cin >> s_i >> body; cin.ignore();
        alive_snake_mask |= (1U<<s_i);

        if (IsPlayerSnake(s_i))
            snakes_left++;
        else
            rival_snakes_left++;

        snakes[s_i].ProcessInputs(body);
        snakes[s_i].ToggleMaskFromGrid(all_snake_bitmask);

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

        if ((alive_snake_mask&(1U<<i))==0)
            continue;
        
        //Add all snake parts in order
        for (auto &[x, y] : snakes[i].body) //TODO change this hash (can be done directly)
        {
            hash ^= uint64_t(x);
            hash *= FNV_PRIME;
            hash ^= uint64_t(y);
            hash *= FNV_PRIME;
        }
    }

    return hash;
}

bool State::ValidateAllSnakeMask()
{
    uint64_t correct_mask[GRID_COLS];
    memset(correct_mask, 0, sizeof(correct_mask));

    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        if ((alive_snake_mask&(1U<<i))==0)
            continue;

        int16_t min_w = snakes[i].min_w;
        for (int wx=snakes[i].min_w; wx<=snakes[i].max_w; wx++)
            snakes[i].ToggleMaskFromGrid(correct_mask);
        
    }

    for (int x=0; x<GRID_COLS; x++)
    {
        if (all_snake_bitmask[x] != correct_mask[x])
            return false;
    }
    
    return true;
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

    if ((st.alive_snake_mask&(1U<<snake_idx))==0)
        return FindOpponentMoves(st, snake_idx + 1, target_hash);

    // Try all 3 valid moves for this opponent snake
    for (int m = 0; m < 3; m++)
    {
        st.snakes[snake_idx].next_direction = ALLOWED_MOVES[st.snakes[snake_idx].last_direction][m];
        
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
        //TODO should be implicit (pick last move directly)
        auto [x1,y1] = new_state.snakes[i].body[1];
        auto [xh,yh] = new_state.snakes[i].body[0];

        if (x1<xh) test_st.snakes[i].next_direction = D_RIGHT;
        else if (x1>xh) test_st.snakes[i].next_direction = D_LEFT;
        else if (y1<yh) test_st.snakes[i].next_direction = D_DOWN;
        else test_st.snakes[i].next_direction = D_UP;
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
            if ((test_st.alive_snake_mask&(1U<<i))>0)
            {
                cerr<<"T ID "<<i<<": ";
                for (auto &[x, y] : test_st.snakes[i].body)
                    cerr<<"("<<x-X_DISP<<","<<y-Y_DISP<<") ";
                cerr<<endl;
            }
            if ((new_state.alive_snake_mask&(1U<<i))>0)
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

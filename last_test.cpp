#pragma GCC optimize("Ofast","unroll-all-loops","omit-frame-pointer","inline","unsafe-math-optimizations")
#pragma GCC option("arch=native","tune=native","no-zero-upper") //Enable AVX
#pragma GCC target("avx2")
#include <x86intrin.h> //AVX/SSE Extensions
#include <bits/stdc++.h> //All main STD libraries

using namespace std;
using namespace std::chrono;
#define NDEBUG


#ifndef NDEBUG
    #define constinit constexpr
#endif

int game_turn = 0;

constexpr uint64_t FIRST_TURN_TOTAL_MCS = 990'000;
constexpr uint64_t FIRST_TURN_DISPUTE_MCS = 920'000;
constexpr uint64_t INITIAL_SINGLE_MCS = 8'000; //Time for single pass

constexpr uint64_t LIMIT_TURN_MCS = 43'000;
constexpr uint64_t NEXT_SINGLE_MCS = 4'000; //Time for single pass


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

constexpr float INIT_MIN_DISPUTE_VALUE = 0.05f;
constexpr float INIT_MAX_DISPUTE_VALUE = 10.0f;
constexpr float MIN_DISPUTE_VALUE = 0.5f;
constexpr float MAX_DISPUTE_VALUE = 3.0f;

//TODO test several configurations
constexpr int INIT_R_WDW_SIZE = 10; //Amount of simulated turns each step
constexpr int INIT_R_WDW_STEPS = 19; //Rolling window steps, with overlap (half)
constexpr int INIT_LIMIT_MOVES = INIT_R_WDW_SIZE/2 + INIT_R_WDW_SIZE*INIT_R_WDW_STEPS/2; //Maximum simulation moves
constexpr int ADV_R_WDW_SIZE = 10; //Amount of simulated turns each step
constexpr int ADV_R_WDW_STEPS = 5; //Rolling window steps, with overlap (half)
constexpr int ADV_LIMIT_MOVES = ADV_R_WDW_SIZE/2 + ADV_R_WDW_SIZE*ADV_R_WDW_STEPS/2; //Maximum simulation moves
constexpr int TOTAL_STATES = MAX_TURNS + 1; //Includes starting position

constexpr float DECAY_TARGET = 0.001f; // The weight at max move
constexpr int DECAY_LIMIT = 80;
constexpr float TERMINAL_SCORE = 100; // Weight of terminal score (added to score)
constexpr float EATS_SCORE = 2.0; // Weight of eats
constexpr float LOSSES_SCORE = 1.5f; // Weight of piece loss
constexpr float KILLS_SCORE = 6.0f; // Weight of snake killed
constexpr float SNAKE_LENGTH_FACTOR = 0.05f; // Reduction factor of length^2 of snakes


//Mutation
constexpr int MAX_MLIST_ITEMS = max(INIT_LIMIT_MOVES, ADV_LIMIT_MOVES);
constexpr uint64_t MIN_MUTS = 1;
constexpr uint64_t MAX_MUTS = 12;
constexpr uint64_t MAX_ADV_MUTS = 4;

constexpr int MUTATE_FIRST_PROB = 10; //Force mutate first index (all snakes)

constexpr int W_MUTATE_TGT_PW   = 45; // Target close power source
constexpr int W_MUTATE_TAIL     = 20; // Target other own snake tail
constexpr int W_MUTATE_DRIFT    = 12; // Shift target
constexpr int W_MUTATE_DELETE   =  3; // Delete move
constexpr int W_MUTATE_MARGIN   = 10; // Shift move margin
constexpr int W_MUTATE_RANDOM   =  3; // Set random move
constexpr int W_MUTATE_INTERP   =  8; // Insert interpolated move
constexpr int W_MUTATE_SN_SOLID =  0; // Flip snake-as-solid bit
constexpr int W_MUTATE_PREF     =  4; // Change move preference
constexpr int W_MUTATE_PW_SOLID =  4; // Flip power-as-solid bit

constexpr int W_MUTATE_INSERT   =  0; // Insert random move

constexpr int CMUT_MAXDRIFT = 5; //Maximum target drift in either direction
constexpr int CMUT_POW_RANGE = 4; //Range to look for power targets

constexpr float DISPUTE_K = 1.5f; 
//LOOKUPS

//Distance masks for power sources
constexpr uint64_t POW_DIST_MASKS[CMUT_POW_RANGE] =
{
    0x0000000814080000,
    0x0000081422140800,
    0x0008142241221408,
    0x0014224100412214,
};
//Heuristic weights added by being close to target sources (<< score from eating)
constexpr float POW_DIST_H_WEIGHT[CMUT_POW_RANGE] = { 0.08f, 
    0.02f, 0.007f, 0.003f };


//Move preference: each pair should be symmetrical
uint32_t MOVE_PREF_LOOKUP[32][4] = 
{
    {D_RIGHT, D_LEFT, D_DOWN, D_UP}, {D_LEFT, D_RIGHT, D_DOWN, D_UP},
    {D_DOWN, D_UP, D_RIGHT, D_LEFT}, {D_DOWN, D_UP, D_LEFT, D_RIGHT},
    {D_DOWN, D_RIGHT, D_LEFT, D_UP}, {D_DOWN, D_LEFT, D_RIGHT, D_UP},
    {D_RIGHT, D_LEFT, D_UP, D_DOWN}, {D_LEFT, D_RIGHT, D_UP, D_DOWN},
    {D_LEFT, D_DOWN, D_UP, D_RIGHT}, {D_RIGHT, D_DOWN, D_UP, D_LEFT},
    {D_LEFT, D_UP, D_RIGHT, D_DOWN}, {D_RIGHT, D_UP, D_LEFT, D_DOWN},
    {D_DOWN, D_RIGHT, D_UP, D_LEFT}, {D_DOWN, D_LEFT, D_UP, D_RIGHT},
    {D_UP, D_LEFT, D_RIGHT, D_DOWN}, {D_UP, D_RIGHT, D_LEFT, D_DOWN},
    {D_LEFT, D_UP, D_DOWN, D_RIGHT}, {D_RIGHT, D_UP, D_DOWN, D_LEFT},
    {D_RIGHT, D_DOWN, D_LEFT, D_UP}, {D_LEFT, D_DOWN, D_RIGHT, D_UP},
    {D_UP, D_LEFT, D_DOWN, D_RIGHT}, {D_UP, D_RIGHT, D_DOWN, D_LEFT},
    {D_UP, D_DOWN, D_LEFT, D_RIGHT}, {D_UP, D_DOWN, D_RIGHT, D_LEFT},
    //Repeated
    {D_UP, D_DOWN, D_LEFT, D_RIGHT}, {D_UP, D_DOWN, D_RIGHT, D_LEFT},
    {D_LEFT, D_UP, D_DOWN, D_RIGHT}, {D_RIGHT, D_UP, D_DOWN, D_LEFT},
    {D_LEFT, D_UP, D_RIGHT, D_DOWN}, {D_RIGHT, D_UP, D_LEFT, D_DOWN},
    {D_DOWN, D_RIGHT, D_LEFT, D_UP}, {D_DOWN, D_LEFT, D_RIGHT, D_UP},
};

template<int _LIMIT>
constexpr array<float, _LIMIT> generate_decay_table()
{
    array<float, _LIMIT> table{};
    
    const float lnK = logf(DECAY_TARGET); 

    for (int t = 0; t < _LIMIT; ++t)
    {
        // Formula: exp( (t / horizon) * ln(K) )
        // Result: When t=0, exp(0) = 1.0
        // Result: When t=horizon, exp(lnK) = K
        table[t] = expf((static_cast<float>(t) / (DECAY_LIMIT-1)) * lnK);
    }
    
    return table;
}

// Guaranteed to be initialized at compile-time/load-time
constinit const array<float, MAX_MLIST_ITEMS> INI_DECAY_LOOKUP = generate_decay_table<MAX_MLIST_ITEMS>();
constinit const array<float, MAX_MLIST_ITEMS> ADV_DECAY_LOOKUP = generate_decay_table<MAX_MLIST_ITEMS>();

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


#define TIME_UNIT microseconds
#define CLOCK_USED system_clock
time_point<CLOCK_USED> turn_start;

#define T_NOW (CLOCK_USED::now())
#define T_DURATION(start,end) (duration_cast<TIME_UNIT>((end) - (start)).count())

// Check if bit is set
template <typename T>
constexpr bool check_bit(T x, unsigned pos) { 
    return (x >> pos) & T(1); 
}
// Set (turn ON) bit
template <typename T>
constexpr void set_bit(T &x, unsigned pos) { 
    x |= (T(1) << pos); 
}
// Clear (turn OFF) bit
template <typename T>
constexpr void clear_bit(T &x, unsigned pos) {
    x &= ~(T(1) << pos);
}
// Toggle (flip) bit
template <typename T>
constexpr void toggle_bit(T &x, unsigned pos) {
    x ^= (T(1) << pos);
}
// Assign bit to value (0 or 1)
template <typename T>
constexpr void assign_bit(T &x, unsigned pos, bool value) {
    x = (x & ~(T(1) << pos)) | (T(value) << pos);
}
// Get lowest set bit
template <typename T>
constexpr T lowest_set_bit(T x) {
    return x & (-x);
}
// Remove lowest set bit
template <typename T>
constexpr void remove_lowest_set_bit(T &x) {
    x &= (x - 1);
}

inline int select_kth_bit(uint64_t x, int k)
{
    while (k--)
    {
        x &= (x - 1); // remove lowest set bit
    }

    return __builtin_ctzll(x);
}




inline uint16_t wrap128(uint16_t v)
{
    return v & 127;
}

struct SnakeDeque
{
    uint64_t moves[4]; // 128 moves * 2 bits = 256 bits
    
    int16_t tail_x, tail_y;
    int16_t head_x, head_y;

    uint16_t tail_idx;
    uint16_t size;

    inline uint64_t get_move(uint16_t idx) const
    {
        assert(idx<=127);
        return (moves[idx >> 5] >> ((idx & 31) << 1)) & 3ULL;
    }
    inline void set_move(uint16_t idx, uint64_t m)
    {
        int arr_idx = idx >> 5;
        int shift = (idx & 31) << 1;
        moves[arr_idx] = (moves[arr_idx] & ~(3ULL << shift)) | (m << shift);
    }

    inline void push_front(int16_t x, int16_t y)
    {
        assert(!out_of_bounds(x,y));
        if (size == 0)
        {
            head_x = tail_x = x; 
            head_y = tail_y = y;
            size = 1; 
            tail_idx = 1; //for 3 elements, keep in same side
            return;
        }

        uint64_t m = calc_move(x - head_x, y - head_y);
        uint16_t idx = wrap128(tail_idx + size + 127);
        set_move(idx, m);

        head_x = x; 
        head_y = y;
        size++;
    }

    inline void push_back(int16_t x, int16_t y)
    {
        assert(!out_of_bounds(x,y));
        if (size == 0)
        {
            head_x = tail_x = x; 
            head_y = tail_y = y;
            size = 1; 
            tail_idx = 1; //for 3 elements, keep in same side
            return;
        }
        
        // Move from NEW tail to OLD tail
        uint64_t m = calc_move(tail_x - x, tail_y - y);
        tail_idx = wrap128(tail_idx + 127);
        set_move(tail_idx, m);
        
        tail_x = x; 
        tail_y = y;
        size++;
    }

    inline void pop_front()
    {
        if (size <= 1)
        {
            size=0;
            return;
        }
        uint64_t m = get_move(wrap128(tail_idx + size + 126));
        head_x = head_x-DX[m];
        head_y = head_y-DY[m];
        assert(!out_of_bounds(head_x,head_y));
        size--;
    }

    inline void pop_back()
    {
        if (size <= 1)
        {
            size=0;
            return;
        }
        uint64_t m = get_move(tail_idx);
        tail_x = tail_x+DX[m];
        tail_y = tail_y+DY[m];
        assert(!out_of_bounds(tail_x,tail_y));
        tail_idx = wrap128(tail_idx + 1);
        size--;
    }

    inline void apply_fall(int fall)
    {
        if (fall == 0 || size == 0) return;
        head_y += fall;
        tail_y += fall;
        assert(tail_y<GRID_SIZE);
        assert(head_y<GRID_SIZE);
    }

    inline uint64_t get_last_move() const
    {
        return get_move(wrap128(tail_idx + size + 126));
    }
};

int WIDTH, HEIGHT;
int SNAKES_PER_PLAYER;
int PLAYER_ID;
int player_diff, rival_diff; //Offsets for ID

inline bool IsPlayerSnake(int id) { return (id>=SNAKES_PER_PLAYER) == PLAYER_ID; }
inline int16_t MirrorX(int16_t x) { return (WIDTH - 1 - (x-X_DISP)) + X_DISP; }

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

#pragma region dispute


// constexpr array<float, MAX_TURNS*2+1> generate_dispute_exp_table()
// {
//     array<float, MAX_TURNS*2+1> table{};

//     for (int t = 0; t < MAX_TURNS*2+1; ++t)
//     {
//         table[t] = expf(-(t-MAX_TURNS)/DISPUTE_K);
//     }
    
//     return table;
// }

float DISPUTE_EXP_LOOKUP[MAX_TURNS*2+1];
// Guaranteed to be initialized at compile-time/load-time

void FillDisputeLookup()
{
    for (int t = 0; t < MAX_TURNS*2+1; ++t)
    {
        DISPUTE_EXP_LOOKUP[t] = expf(-(t-MAX_TURNS)/DISPUTE_K);
    }
}

struct DisputeCell 
{
    int16_t pl_lowest, rv_lowest;
    int16_t pl_set, rv_set;
};

DisputeCell dispute_matrix[GRID_SIZE][GRID_SIZE];
vector<pair<int16_t,int16_t>> powers_list;

int dispute_insertions = 0;
int dispute_player = 0;
int dispute_rival = 0;
int dispute_ratio = 0; //Should stay at 0

//Return advantage over rival
inline int16_t InsertDispute(int16_t x, int16_t y, int16_t turn, bool is_player)
{
    DisputeCell c = dispute_matrix[x][y];

    //Clear current
    if (c.pl_lowest<c.rv_lowest) dispute_ratio--;
    if (c.pl_lowest>c.rv_lowest) dispute_ratio++;

    if (is_player)
    {
        if ((c.pl_lowest==0) || (turn < c.pl_lowest) || (game_turn > c.pl_set))
        {
            if ((c.pl_lowest==0) || (c.pl_lowest==MAX_TURNS)) 
                dispute_player++;
            c.pl_lowest = turn;
            c.pl_set = game_turn;
            dispute_insertions++;
        }
        if (c.rv_lowest==0) c.rv_lowest = MAX_TURNS;
    }
    else
    {
        if ((c.rv_lowest==0) || (turn < c.rv_lowest) || (game_turn > c.rv_set))
        {
            if ((c.rv_lowest==0) || (c.rv_lowest==MAX_TURNS)) 
                dispute_rival++;
            c.rv_lowest = turn;
            c.rv_set = game_turn;
            dispute_insertions++;
        }
        if (c.pl_lowest==0) c.pl_lowest = MAX_TURNS;
    }

    //ReAdd dispute ratio
    if (c.pl_lowest<c.rv_lowest) dispute_ratio++;
    if (c.pl_lowest>c.rv_lowest) dispute_ratio--;
    
    dispute_matrix[x][y] = c;

    return is_player ? (turn-c.rv_lowest) : (turn-c.pl_lowest);
}

#pragma endregion

#pragma region State

struct TurnInfo //For heuristics
{
    float player_eats, rival_eats;
    int16_t player_losses, rival_losses;
    int16_t player_kills, rival_kills;
};

struct alignas(32) State
{
    Snake snakes[MAX_PLAYER_SNAKES*2];

    //TODO could improve locality? (interleave masks, depending how it operates)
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
    void ReadTurnInputs(ST &stream, bool set_time=true);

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
            assert(MAX_TURNS+advantage >= 0);
            assert(MAX_TURNS+advantage <= MAX_TURNS*2);
            float adv_factor;
            if (mirror)
                adv_factor = max(INIT_MIN_DISPUTE_VALUE, min(DISPUTE_EXP_LOOKUP[MAX_TURNS+advantage], INIT_MAX_DISPUTE_VALUE));
            else
                adv_factor = max(MIN_DISPUTE_VALUE, min(DISPUTE_EXP_LOOKUP[MAX_TURNS+advantage], MAX_DISPUTE_VALUE));
            if (advantage==0) adv_factor += MAX_DISPUTE_VALUE/2;


            if (is_player) info.player_eats += adv_factor;
            else info.rival_eats += adv_factor;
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
                int16_t mx = (WIDTH - 1 - (x-X_DISP)) + X_DISP;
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
void State::ReadTurnInputs(ST &stream, bool set_time /*=true*/)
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





constexpr uint32_t MOVETYPE_FIXED = 0;
constexpr uint32_t MOVETYPE_TARGET = 1;
constexpr uint32_t MOVETYPE_TAIL = 2;
constexpr uint32_t MOVETYPE_HEAD = 3;

struct MutableList
{
    uint32_t items[MAX_PLAYER_SNAKES][MAX_MLIST_ITEMS];
    float heuristic; //To store best

    static constexpr uint32_t MASK_TARGET    = 0x3F; // 6 bits
    static constexpr uint32_t MASK_MOVE_TYPE = 0x03; // 2 bits
    static constexpr uint32_t MASK_POWER     = 0x01; // 1 bit
    static constexpr uint32_t MASK_SNAKE     = 0x01; // 1 bit
    static constexpr uint32_t MASK_MARGIN    = 0x0F; // 4 bits
    static constexpr uint32_t MASK_SNAKE_ID  = 0x07; // 3 bits
    static constexpr uint32_t MASK_MOVE      = 0x03; // 2 bits
    static constexpr uint32_t MASK_PREF      = 0x1F; // 5 bits

    //Shift X = 0
    static constexpr uint32_t SHIFT_Y         = 6;
    static constexpr uint32_t SHIFT_MOVE_TYPE = 12;
    static constexpr uint32_t SHIFT_POWER     = 14;
    static constexpr uint32_t SHIFT_SNAKE     = 15;
    static constexpr uint32_t SHIFT_MARGIN    = 16;
    static constexpr uint32_t SHIFT_SNAKE_ID  = 20;
    static constexpr uint32_t SHIFT_MOVE      = 23;
    static constexpr uint32_t SHIFT_PREF      = 25;

    inline uint32_t get_target_x(int snk, int idx) const     { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return items[snk][idx] & MASK_TARGET; }
    inline uint32_t get_target_y(int snk, int idx) const     { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_Y) & MASK_TARGET; }
    inline uint32_t get_move_type(int snk, int idx) const    { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_MOVE_TYPE) & MASK_MOVE_TYPE; }
    inline bool     get_power_solid(int snk, int idx) const  { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_POWER) & MASK_POWER; }
    inline bool     get_snake_solid(int snk, int idx) const  { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_SNAKE) & MASK_SNAKE; }
    inline uint32_t get_margin(int snk, int idx) const       { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_MARGIN) & MASK_MARGIN; }
    inline uint32_t get_snake_id(int snk, int idx) const     { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_SNAKE_ID) & MASK_SNAKE_ID; }
    inline uint32_t get_move(int snk, int idx) const         { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_MOVE) & MASK_MOVE; }
    inline uint32_t get_preference(int snk, int idx) const   { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); return (items[snk][idx] >> SHIFT_PREF) & MASK_PREF; }

    inline void set_target_x(int snk, int idx, uint32_t v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_TARGET)) | (v & MASK_TARGET); }
    inline void set_target_y(int snk, int idx, uint32_t v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_TARGET << SHIFT_Y)) | ((v & MASK_TARGET) << SHIFT_Y); }
    inline void set_move_type(int snk, int idx, uint32_t v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_MOVE_TYPE << SHIFT_MOVE_TYPE)) | ((v & MASK_MOVE_TYPE) << SHIFT_MOVE_TYPE); }
    inline void set_power_solid(int snk, int idx, bool v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_POWER << SHIFT_POWER)) | ((static_cast<uint32_t>(v) & MASK_POWER) << SHIFT_POWER); }
    inline void set_snake_solid(int snk, int idx, bool v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_SNAKE << SHIFT_SNAKE)) | ((static_cast<uint32_t>(v) & MASK_SNAKE) << SHIFT_SNAKE); }
    inline void set_margin(int snk, int idx, uint32_t v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_MARGIN << SHIFT_MARGIN)) | ((v & MASK_MARGIN) << SHIFT_MARGIN); }
    inline void set_snake_id(int snk, int idx, uint32_t v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_SNAKE_ID << SHIFT_SNAKE_ID)) | ((v & MASK_SNAKE_ID) << SHIFT_SNAKE_ID); }
    inline void set_move(int snk, int idx, uint32_t v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_MOVE << SHIFT_MOVE)) | ((v & MASK_MOVE) << SHIFT_MOVE); }
    inline void set_preference(int snk, int idx, uint32_t v)
        { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (items[snk][idx] & ~(MASK_PREF << SHIFT_PREF)) | ((v & MASK_PREF) << SHIFT_PREF); }
    
    inline void set_random(int snk, int idx) { assert(snk<MAX_PLAYER_SNAKES && snk>=0); assert(idx>=0 && idx<MAX_MLIST_ITEMS); items[snk][idx] = (xorshift32()&0xffffffff); }

    void RemoveLastMove();
    void InitializeRandom();
    int GetItemFromMoveTick(const int snk, const int target_tick, int &first_tick) const;

    inline void MutateRandom(int snk, int idx);
    inline void MutateDrift(int snk, int idx);
    inline void MutateMargin(int snk, int idx);
    inline void MutatePreference(int snk, int idx);
    inline void MutateSnakeSolid(int snk, int idx);
    inline void MutatePowerSolid(int snk, int idx);
    inline void MutateDelete(int snk, int idx);
    inline void MutateInsert(int snk, int idx);
    inline void MutateInterpolate(int snk, int idx);
    inline void MutateTargetPower(int snk, int idx, bool is_player, const State &state);
    inline void MutateTargetSnakeTail(int snk, int idx, bool is_player, const State &state);
};

void MutableList::RemoveLastMove()
{
    for (int s=0; s<MAX_PLAYER_SNAKES; s++)
    {
        uint32_t margin = get_margin(s, 0);

        if (margin<1) //No moves left, displace list
        {
            for (int i=0; i<MAX_MLIST_ITEMS-1; i++)
                items[s][i] = items[s][i+1];
            set_random(s, MAX_MLIST_ITEMS-1);
        }
        else
        {
            set_margin(s, 0, margin-1);
        }
    }
}

void MutableList::InitializeRandom()
{
    for (int s=0; s<MAX_PLAYER_SNAKES; s++)
    {
        for (int i=0; i<MAX_MLIST_ITEMS; i++)
        {
            set_random(s, i);
            int tx = get_target_x(s, i); //Clamp to limits
            tx = clamp(tx, X_DISP, X_DISP+WIDTH-1);
            set_target_x(s, i, tx);
        }
    }
}

//Returns item index with move, and first tick of the move item
int MutableList::GetItemFromMoveTick(const int snk, const int target_tick, int &first_tick) const
{
    first_tick = 0;
    // Find which item corresponds to the target_tick
    for (int i = 0; i < MAX_MLIST_ITEMS; i++)
    {
        int duration = get_margin(snk, i) + 1; 
        if (first_tick + duration > target_tick || i == MAX_MLIST_ITEMS - 1)
            return i; //Item index

        first_tick += duration;
    }
    return MAX_MLIST_ITEMS-1; //Return last as fallback
}

void MutableList::MutateRandom(int snk, int idx)
{
    set_random(snk, idx);
}

void MutableList::MutateDrift(int snk, int idx)
{
    int tx = get_target_x(snk, idx);
    int ty = get_target_y(snk, idx);
    tx = clamp(tx + int(randMod(CMUT_MAXDRIFT*2+1) - CMUT_MAXDRIFT), 0, 63);
    ty = clamp(ty + int(randMod(CMUT_MAXDRIFT*2+1) - CMUT_MAXDRIFT), 0, 63);
    set_target_x(snk, idx, tx);
    set_target_y(snk, idx, ty);
}

void MutableList::MutateMargin(int snk, int idx)
{
    // Time Shifting (Margin adjust)
    int margin = get_margin(snk, idx);
    if (margin > 0 && (randMod(2) == 0))
        set_margin(snk, idx, margin - 1);
    else if (margin < 15) 
        set_margin(snk, idx, margin + 1);
    else
        set_margin(snk, idx, randMod(16));
}

void MutableList::MutatePreference(int snk, int idx)
{
    uint32_t pref = randMod(32);
    set_preference(snk, idx, pref);
    //Update move too
    set_move(snk, idx, MOVE_PREF_LOOKUP[pref][0]);
}

void MutableList::MutateSnakeSolid(int snk, int idx)
{
    set_snake_solid(snk, idx, randMod(2));
}

void MutableList::MutatePowerSolid(int snk, int idx)
{
    set_power_solid(snk, idx, randMod(2));
}

void MutableList::MutateDelete(int snk, int idx)
{
    for (int k = idx; k < MAX_MLIST_ITEMS - 1; k++)
    {
        items[snk][k] = items[snk][k+1];
    }
    // Randomize last
    set_random(snk, MAX_MLIST_ITEMS - 1);
}

void MutableList::MutateInsert(int snk, int idx)
{
    if (idx >= MAX_MLIST_ITEMS - 1) 
    {
        //Fallback, cannot insert at end
        set_random(snk, idx);
        return;
    }
    
    //Insert random
    // Shift array to the right
    for (int k = MAX_MLIST_ITEMS - 1; k > idx; k--)
        items[snk][k] = items[snk][k-1];
    
    set_random(snk, idx);
}

void MutableList::MutateInterpolate(int snk, int idx)
{
    if (idx >= MAX_MLIST_ITEMS - 1) 
    {
        //Fallback
        set_random(snk, idx);
        return;
    }

    // Shift array to the right
    for (int k = MAX_MLIST_ITEMS - 1; k > idx; k--)
        items[snk][k] = items[snk][k-1];

    // Split the margin to create a waypoint
    uint32_t next_margin = get_margin(snk, idx + 1);
    if (next_margin > 0)
    {
        uint32_t half = next_margin / 2;
        set_margin(snk, idx + 1, next_margin - half);
        set_margin(snk, idx, half);
        
        // Drift the target of the new inserted waypoint slightly
        int tx = get_target_x(snk, idx);
        int ty = get_target_y(snk, idx);
        set_target_x(snk, idx, clamp(tx + int(randMod(CMUT_MAXDRIFT*2+1) - CMUT_MAXDRIFT), 0, 63));
        set_target_y(snk, idx, clamp(ty + int(randMod(CMUT_MAXDRIFT*2+1) - CMUT_MAXDRIFT), 0, 63));
    }
    else
    {
        set_random(snk, idx); // Fallback if margin was 0
    }
}

void MutableList::MutateTargetPower(int snk, int idx, bool is_player, const State &state)
{
    set_random(snk, idx); //Randomize params
    int real_snake_id = snk + (is_player ? player_diff : rival_diff);

    if (randMod(100)<10)
    {
        //Select random
        auto [x,y] = powers_list[randMod(powers_list.size())];
        set_target_x(snk, idx, x);
        set_target_y(snk, idx, y);
        return;
    }

    //Selection based on previous index target X
    int prev_x;
    if (idx == 0)
        prev_x = state.snakes[real_snake_id].body.head_x;
    else
        prev_x = get_target_x(snk, idx-1);

    //Pick random nearby target
    int min_x = max(prev_x-CMUT_POW_RANGE, X_DISP);
    int max_x = min(prev_x+CMUT_POW_RANGE, X_DISP+WIDTH-1);

    int range = max_x - min_x + 1;
    
    // Create a bitmask with 'range' number of 1s (safe for up to 64 bits)
    uint64_t valid_cols = ((1ULL << range) - 1);
    while ((range>0) && (valid_cols!=0))
    {
        // 1. Pick a random available column from the mask
        int bit_idx = select_kth_bit(valid_cols, randMod(range));
        range--;
        
        int pick_x = min_x + bit_idx;
        
        if (state.power_bitmask[pick_x] != 0)
        {
            int pow_count = __builtin_popcountll(state.power_bitmask[pick_x]);
            int pick_y = select_kth_bit(state.power_bitmask[pick_x], randMod(pow_count));
            
            set_target_x(snk, idx, pick_x);
            set_target_y(snk, idx, pick_y);
            return;
        }
        
        clear_bit(valid_cols, bit_idx); 
    }

    //Select random
    auto [x,y] = powers_list[randMod(powers_list.size())];
    set_target_x(snk, idx, x);
    set_target_y(snk, idx, y);
}

void MutableList::MutateTargetSnakeTail(int snk, int idx, bool is_player, const State &state)
{
    int real_snake_id = snk + (is_player ? player_diff : rival_diff);

    set_move_type(snk, idx, MOVETYPE_TAIL);
    
    int total_snakes = is_player ? state.snakes_left : state.rival_snakes_left;
    if (total_snakes==1)
    {
        set_snake_id(snk, idx, real_snake_id); //Only itself left
        return;
    }
    int target_snk = randMod(total_snakes);
    
    for (int i=0; i<MAX_PLAYER_SNAKES*2; i++)
    {
        if (IsPlayerSnake(i) != is_player) continue;
        if (target_snk==0)
        {
            set_snake_id(snk, idx, i);
            return;
        }
        target_snk--;
    }
}


//Cummulative mutation weights (for if-else)
constexpr int CWM1_TGT_PW   =               + W_MUTATE_TGT_PW;
constexpr int CWM2_TAIL     = CWM1_TGT_PW   + W_MUTATE_TAIL;
constexpr int CWM3_DRIFT    = CWM2_TAIL     + W_MUTATE_DRIFT;
constexpr int CWM4_MARGIN   = CWM3_DRIFT    + W_MUTATE_MARGIN;
constexpr int CWM5_INTERP   = CWM4_MARGIN   + W_MUTATE_INTERP;
constexpr int CWM6_SN_SOLID = CWM5_INTERP   + W_MUTATE_SN_SOLID;
constexpr int CWM7_RANDOM   = CWM6_SN_SOLID + W_MUTATE_RANDOM;
constexpr int CWM8_PREF     = CWM7_RANDOM   + W_MUTATE_PREF;
constexpr int CWM9_PW_SOLID = CWM8_PREF     + W_MUTATE_PW_SOLID;
constexpr int CWM10_DELETE  = CWM9_PW_SOLID + W_MUTATE_DELETE;
constexpr int CWM_TOTAL_W   = CWM10_DELETE  + W_MUTATE_INSERT;

void PerformMutation(const State &state, bool is_player, MutableList &move_list, int s, int item)
{
    int mut_type = randMod(CWM_TOTAL_W);
    assert(s>=0 && s<MAX_PLAYER_SNAKES);
    assert(item<MAX_MLIST_ITEMS);

    if (mut_type < CWM1_TGT_PW)
        move_list.MutateTargetPower(s, item, is_player, state);
    else if (mut_type < CWM2_TAIL)
        move_list.MutateTargetSnakeTail(s, item, is_player, state);
    else if (mut_type < CWM3_DRIFT)
        move_list.MutateDrift(s, item);
    else if (mut_type < CWM4_MARGIN)
        move_list.MutateMargin(s, item);
    else if (mut_type < CWM5_INTERP)
        move_list.MutateInterpolate(s, item);
    else if (mut_type < CWM6_SN_SOLID)
        move_list.MutateSnakeSolid(s, item);
    else if (mut_type < CWM7_RANDOM)
        move_list.MutateRandom(s, item);
    else if (mut_type < CWM8_PREF)
        move_list.MutatePreference(s, item);
    else if (mut_type < CWM9_PW_SOLID)
        move_list.MutatePowerSolid(s, item);
    else if (mut_type < CWM10_DELETE)
        move_list.MutateDelete(s, item);
    else // INSERT
        move_list.MutateInsert(s, item);
}

void Mutate(const State &state, bool is_player, MutableList &move_list, int mut_amount, int max_move, int min_move=0)
{
    if (min_move==0 && randMod(100)<MUTATE_FIRST_PROB)
    {
        for (int i=0; i<SNAKES_PER_PLAYER; i++)
            PerformMutation(state, is_player, move_list, i, 0);
    }

    for (int m = 0; m < mut_amount; m++)
    {
        int s = randMod(SNAKES_PER_PLAYER);
        int target_tick = min_move + randMod(max_move-min_move+1);

        int current_tick = 0;
        int selected_item = move_list.GetItemFromMoveTick(s, target_tick, current_tick);
        PerformMutation(state, is_player, move_list, s, selected_item);
    }
}

//Invert mutable list left/right moves
MutableList InvertMutableList(const MutableList &move_list)
{
    MutableList inverted = move_list;

    for (int s=0; s<MAX_PLAYER_SNAKES; s++)
    {
        for (int m=0; m<MAX_MLIST_ITEMS; m++)
        {
            //Invert snake ref
            uint32_t snake_id = inverted.get_snake_id(s, m);
            inverted.set_snake_id(s, m, (snake_id+SNAKES_PER_PLAYER)%(SNAKES_PER_PLAYER * 2));
    
            //Invert fixed move
            uint32_t move = inverted.get_move(s, m);
            if (move == D_LEFT)       inverted.set_move(s, m, D_RIGHT);
            else if (move == D_RIGHT) inverted.set_move(s, m, D_LEFT);
    
            //Invert target X
            uint32_t tx = inverted.get_target_x(s, m);
            inverted.set_target_x(s, m, 63 - tx);
    
            //Invert move preference
            uint32_t pref = inverted.get_preference(s, m);
            inverted.set_preference(s, m, pref^1U);
        }
    }

    return inverted;
}

void SplitListAtMove(MutableList &move_list, int m)
{
    for (int s=0; s<MAX_PLAYER_SNAKES; s++)
    {
        int first_tick;
        int item = move_list.GetItemFromMoveTick(s, m, first_tick);

        //Split item
        if(first_tick==m) continue;
        assert(item<MAX_MLIST_ITEMS-1);

        //Displace items
        for (int k = MAX_MLIST_ITEMS - 1; k > item; k--)
            move_list.items[s][k] = move_list.items[s][k-1];

        //Set margins
        uint32_t margin = move_list.get_margin(s, item);
        assert(m-first_tick>0);
        uint32_t new_margin = uint32_t(m-first_tick);
        move_list.set_margin(s, item, new_margin-1);
        move_list.set_margin(s, item+1, margin-new_margin);
    }
}

inline bool PositionSolid(const State &state, int px, int py, bool power_solid, bool snake_solid)
{
    if (px < 0 || px >= GRID_SIZE || py < 0 || py >= GRID_SIZE) return true;
    if (check_bit(grid_columns[px], py)) return true;
    if (power_solid && check_bit(state.power_bitmask[px], py)) return true;
    if (snake_solid && check_bit(state.cache_snakemask[px], py)) return true;
    return false;
}

void SetMoveFromMutableItem(State &state, const int snake_id, const int item_id, MutableList &move_list)
{
    //Override targets for power mutations
    int ms_i = snake_id % SNAKES_PER_PLAYER; //Snake ID of individual player

    //Move margin checked outside
    auto& snake = state.snakes[snake_id];
    int16_t curr_x = snake.body.head_x;
    int16_t curr_y = snake.body.head_y;
    //Extract items
    int32_t target_x = int32_t(move_list.get_target_x(ms_i, item_id));
    int32_t target_y = int32_t(move_list.get_target_y(ms_i, item_id));
    uint32_t move_type = move_list.get_move_type(ms_i, item_id);
    bool     pow_solid = move_list.get_power_solid(ms_i, item_id);
    bool     snk_solid = true; //move_list.get_snake_solid(ms_i, item_id);
    uint32_t target_snake = move_list.get_snake_id(ms_i, item_id);
    uint32_t next_move = move_list.get_move(ms_i, item_id);
    uint32_t preference = move_list.get_preference(ms_i, item_id);

    //Set target
    switch (move_type)
    {
        case MOVETYPE_HEAD:
        {
            if (!state.IsSnakeAlive(target_snake)) break;
            
            target_x = state.snakes[target_snake].body.head_x;
            target_y = state.snakes[target_snake].body.head_y;
            //Override target each move
            move_list.set_target_x(ms_i, item_id, target_x);
            move_list.set_target_y(ms_i, item_id, target_y);
            break;
        }
        case MOVETYPE_TAIL:
        {
            if (!state.IsSnakeAlive(target_snake)) break;

            target_x = state.snakes[target_snake].body.tail_x;
            target_y = state.snakes[target_snake].body.tail_y;
            //Override target each move
            move_list.set_target_x(ms_i, item_id, target_x);
            move_list.set_target_y(ms_i, item_id, target_y);
            break;
        }
        case MOVETYPE_FIXED:
        {
            if (invalid_move(snake.body.get_last_move(), next_move))
            {
                //Force to pick first valid move (all have diff 1)
                target_x = curr_x;
                target_y = curr_y;
                break;
            }
            if (PositionSolid(state, curr_x+DX[next_move], curr_y+DY[next_move], pow_solid, snk_solid))
                break;
            //Valid move, return
            snake.next_move = next_move;
            //Override target each move
            move_list.set_target_x(ms_i, item_id, curr_x+DX[next_move]);
            move_list.set_target_y(ms_i, item_id, curr_y+DY[next_move]);
            return;
        }
    }

    int32_t best_move = -1;
    for (int i=0; i<4; i++)
    {
        next_move = MOVE_PREF_LOOKUP[preference][i];
        if (invalid_move(snake.body.get_last_move(), next_move))
            continue;
        if (PositionSolid(state, curr_x+DX[next_move], curr_y+DY[next_move], pow_solid, snk_solid))
        {
            //Check if tail
            if (snk_solid && (best_move<0))
            {
                for (int s=0; s<MAX_PLAYER_SNAKES*2; s++)
                {
                    if (!state.IsSnakeAlive(s)) continue;
                    int16_t tx = state.snakes[s].body.tail_x;
                    int16_t ty = state.snakes[s].body.tail_y;
                    if ((tx==curr_x+DX[next_move]) && (ty==curr_y+DY[next_move]))
                        best_move = next_move;
                }
            }
            continue;
        }
        
        //Check if goes closer
        if (abs(target_y - curr_y) > abs(target_y - curr_y - DY[next_move]))
        {
            snake.next_move = next_move;
            return;
        }
        if (abs(target_x - curr_x) > abs(target_x - curr_x - DX[next_move]))
        {
            snake.next_move = next_move;
            return;
        }
        if (best_move<0)
            best_move = next_move;
    }

    if (best_move >= 0)
    {
        snake.next_move = best_move;
        return;
    }

    //If no move, retest with power as not solid

    if (!pow_solid)
    {
        snake.next_move = snake.body.get_last_move();
        return; //No moves
    }
    for (int i=0; i<4; i++)
    {
        next_move = MOVE_PREF_LOOKUP[preference][i];
        if (invalid_move(snake.body.get_last_move(), next_move))
            continue;
        if (PositionSolid(state, curr_x+DX[next_move], curr_y+DY[next_move], false, snk_solid))
        {
            //Check if tail
            if (snk_solid && (best_move<0))
            {
                for (int s=0; s<MAX_PLAYER_SNAKES*2; s++)
                {
                    if (!state.IsSnakeAlive(s)) continue;
                    int16_t tx = state.snakes[s].body.tail_x;
                    int16_t ty = state.snakes[s].body.tail_y;
                    if ((tx==curr_x+DX[next_move]) && (ty==curr_y+DY[next_move]))
                        best_move = next_move;
                }
            }
            continue;
        }
        
        //Check if goes closer
        if (abs(target_y - curr_y) > abs(target_y - curr_y - DY[next_move]))
        {
            snake.next_move = next_move;
            return;
        }
        if (abs(target_x - curr_x) > abs(target_x - curr_x - DX[next_move]))
        {
            snake.next_move = next_move;
            return;
        }
        if (best_move<0)
            best_move = next_move;
    }

    if (best_move >= 0) //Can eat, go there
    {
        snake.next_move = best_move;
        return;
    }
    //No moves
    snake.next_move = snake.body.get_last_move();
}



float PlayerSingleHeuristic(const State &st, const TurnInfo &info, bool is_player)
{
    //Turn score
    float score = 0;
    if (is_player)
    {
        score = info.player_eats * EATS_SCORE 
            - info.player_losses * LOSSES_SCORE 
            - info.player_kills * KILLS_SCORE;
    }
    else
    {
        score = info.rival_eats * EATS_SCORE 
            - info.rival_losses * LOSSES_SCORE 
            - info.rival_kills * KILLS_SCORE;
    }
    int16_t dff = is_player ? player_diff : rival_diff;

    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        if (!st.IsSnakeAlive(s+dff)) continue;
        auto &snake = st.snakes[s+dff];

        //Generate close-bitmask (7x7)
        int head_y = snake.body.head_y;
        int head_x = snake.body.head_x;

        uint64_t mask = 0;
        int col = 0;

        for (int x=head_x-3; x<=head_x+3; x++, col++)
        {
            if (x<X_DISP) continue;
            if (x>=X_DISP+MAX_WIDTH) break;
            // Extract 7 bits around head_y
            uint64_t column_bits = (st.power_bitmask[x] >> (head_y - 3)) & 0x7F;

            // Place into mask with 8-bit spacing
            mask |= (column_bits << (col * 8));
        }

        score += __builtin_popcountll(mask) * POW_DIST_H_WEIGHT[0];
        // for (int i=0; i<CMUT_POW_RANGE; i++)
        // {
        //     //Add scores by distance
        //     uint64_t hits = mask & POW_DIST_MASKS[i];
        //     score += __builtin_popcountll(hits) * POW_DIST_H_WEIGHT[i];
        // }

        //Add length factor
        score += SNAKE_LENGTH_FACTOR * snake.body.size * snake.body.size;
    }

    if (st.IsTerminal()) //Should make it end faster
    {
        float terminal_val = 0;
        if (st.score > st.rival_score) terminal_val = TERMINAL_SCORE;
        else if (st.score < st.rival_score) terminal_val = -TERMINAL_SCORE;
        
        score += is_player ? terminal_val : -terminal_val;
    }
    
    //Score + close targets (add factor)
    return score;
}

//State & to track eaten power sources
template<bool mirror>
void EvaluateMovesSingle(State &eval_state, MutableList &move_list, bool is_player, int first_move, int last_move)
{
    int16_t dff = is_player ? player_diff : rival_diff;
    move_list.heuristic = 0;
    int ftick;

    //Init move lookups
    int current_item[SNAKES_PER_PLAYER];
    int ticks_left[SNAKES_PER_PLAYER];
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        current_item[s] = move_list.GetItemFromMoveTick(s, first_move, ftick);
        ticks_left[s] = move_list.get_margin(s, current_item[s]) - first_move + ftick;
    }

    for (int m=first_move; m<last_move; m++)
    {
        for (int s=0; s<SNAKES_PER_PLAYER; s++)
        {
            if (ticks_left[s] < 0) //margin 0 is 1 move
            {
                current_item[s] = min(MAX_MLIST_ITEMS-1, current_item[s]+1);
                ticks_left[s] = move_list.get_margin(s, current_item[s]);
            }
            SetMoveFromMutableItem(eval_state, s+dff, current_item[s], move_list);
            ticks_left[s]--;
        }
        TurnInfo info = {};
        eval_state.SimulateTurn<mirror>(info);
        move_list.heuristic += PlayerSingleHeuristic(eval_state, info, is_player) * INI_DECAY_LOOKUP[m]; 
    }
}

float AdversarialHeuristic(const State &st, const TurnInfo &info, const bool is_player)
{
    float score = 0;
    if (is_player)
    {
        score = st.score - st.rival_score
                + info.player_eats * EATS_SCORE - info.rival_eats
                + (info.rival_losses - info.player_losses) * LOSSES_SCORE
                + (info.rival_kills  - info.player_kills)  * KILLS_SCORE;
    }
    else
    {
        score = st.rival_score - st.score
                + info.rival_eats * EATS_SCORE - info.player_eats
                + (info.player_losses - info.rival_losses) * LOSSES_SCORE
                + (info.player_kills  - info.rival_kills)  * KILLS_SCORE;
    }

    int16_t dff = is_player ? player_diff : rival_diff;
    int16_t rev_dff = is_player ? rival_diff : player_diff;

    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        if (!st.IsSnakeAlive(s+dff)) continue;
        auto &snake = st.snakes[s+dff];

        //Generate close-bitmask (7x7)
        int head_y = snake.body.head_y;
        int head_x = snake.body.head_x;

        uint64_t mask = 0;
        int col = 0;

        for (int x=head_x-3; x<=head_x+3; x++, col++)
        {
            if (x<X_DISP) continue;
            if (x>=X_DISP+MAX_WIDTH) break;
            // Extract 7 bits around head_y
            uint64_t column_bits = (st.power_bitmask[x] >> (head_y - 3)) & 0x7F;

            // Place into mask with 8-bit spacing
            mask |= (column_bits << (col * 8));
        }

        score += __builtin_popcountll(mask) * POW_DIST_H_WEIGHT[0];
        // for (int i=0; i<CMUT_POW_RANGE; i++)
        // {
        //     //Add scores by distance
        //     uint64_t hits = mask & POW_DIST_MASKS[i];
        //     score += __builtin_popcountll(hits) * POW_DIST_H_WEIGHT[i];
        // }
        score += SNAKE_LENGTH_FACTOR * snake.body.size * snake.body.size;
    }

    //Substract long opposing snakes
    // for (int s=0; s<SNAKES_PER_PLAYER; s++)
    // {
    //     if (!st.IsSnakeAlive(s+rev_dff)) continue;
    //     auto &snake = st.snakes[s+rev_dff];
    //     score -= SNAKE_LENGTH_FACTOR * snake.body.size * snake.body.size;
    // }

    if (st.IsTerminal()) //Should make it end faster
    {
        float terminal_val = 0;
        if (st.score > st.rival_score) terminal_val = TERMINAL_SCORE;
        else if (st.score < st.rival_score) terminal_val = -TERMINAL_SCORE;
        
        score += is_player ? terminal_val : -terminal_val;
    }
    
    //Score + close targets (add factor)
    return score;
}

void EvaluateMovesAdversarial(State &eval_state, MutableList &player_list, MutableList &rival_list, int first_move, int last_move)
{
    player_list.heuristic = 0;
    rival_list.heuristic = 0;
    int ftick;

    //Init move lookups
    int current_item[MAX_PLAYER_SNAKES*2];
    int ticks_left[MAX_PLAYER_SNAKES*2];
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        current_item[s+player_diff] = player_list.GetItemFromMoveTick(s, first_move, ftick);
        ticks_left[s+player_diff] = player_list.get_margin(s, current_item[s+player_diff]) - first_move + ftick;

        current_item[s+rival_diff] = rival_list.GetItemFromMoveTick(s, first_move, ftick);
        ticks_left[s+rival_diff] = rival_list.get_margin(s, current_item[s+rival_diff]) - first_move + ftick;
    }

    for (int m=first_move; m<last_move; m++)
    {
        for (int s=0; s<SNAKES_PER_PLAYER; s++)
        {
            if (ticks_left[s+player_diff] < 0) //margin 0 is 1 move
            {
                current_item[s+player_diff] = min(MAX_MLIST_ITEMS-1, current_item[s+player_diff]+1);
                ticks_left[s+player_diff] = player_list.get_margin(s, current_item[s+player_diff]);
            }
            if (ticks_left[s+rival_diff] < 0) //margin 0 is 1 move
            {
                current_item[s+rival_diff] = min(MAX_MLIST_ITEMS-1, current_item[s+rival_diff]+1);
                ticks_left[s+rival_diff] = rival_list.get_margin(s, current_item[s+rival_diff]);
            }

            SetMoveFromMutableItem(eval_state, s+player_diff, current_item[s+player_diff], player_list);
            SetMoveFromMutableItem(eval_state, s+rival_diff,  current_item[s+rival_diff],  rival_list);

            ticks_left[s+player_diff]--;
            ticks_left[s+rival_diff]--;
        }
        TurnInfo info = {};
        eval_state.SimulateTurn<false>(info);
        player_list.heuristic += AdversarialHeuristic(eval_state, info, true) * ADV_DECAY_LOOKUP[m]; 
        rival_list.heuristic += AdversarialHeuristic(eval_state, info, false) * ADV_DECAY_LOOKUP[m]; 
    }
}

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

template<bool mirror>
void OptimizeSinglePlayer(const State &i_state, MutableList &move_list, 
    uint64_t alloc_time, bool is_player, uint32_t &iterations)
{
    uint64_t start_time = T_DURATION(turn_start, T_NOW);
    uint64_t window_duration = alloc_time / INIT_R_WDW_STEPS;

    State current_init_st = i_state;
    float prev_heuristic = 0;
    int16_t dff = is_player ? player_diff : rival_diff;

    State eval_state = current_init_st; //Remove heuristic
    EvaluateMovesSingle<mirror>(eval_state, move_list, is_player, 0, INIT_R_WDW_SIZE);

    for (int rw_i=0; rw_i<INIT_R_WDW_STEPS; rw_i++)
    {
        int start_move = INIT_R_WDW_SIZE * rw_i / 2;
        int last_move = INIT_R_WDW_SIZE + start_move;

        uint64_t win_time_limit = start_time + window_duration*(rw_i+1);
        uint64_t curr_time = T_DURATION(turn_start, T_NOW);
        int current_max_mut = MAX_MUTS;

        while (curr_time < win_time_limit)
        {
            MutableList candidate = move_list;
            int mut_amount = randMod(current_max_mut-MIN_MUTS+1) + MIN_MUTS;
            Mutate(current_init_st, is_player, candidate, mut_amount, last_move, start_move);

            eval_state = current_init_st;
            EvaluateMovesSingle<mirror>(eval_state, candidate, is_player, start_move, last_move);
            candidate.heuristic += prev_heuristic;

            //Accept
            if (candidate.heuristic > move_list.heuristic)
                move_list = candidate;
            

            iterations++;
            if ((iterations & 15) == 0) //Check each several
            {
                curr_time = T_DURATION(turn_start, T_NOW);
                uint64_t t_rem = win_time_limit - curr_time;
                current_max_mut = MIN_MUTS + (MAX_MUTS - MIN_MUTS) * t_rem / window_duration;

                if (curr_time-start_time > alloc_time) return;
            }
        }

        if (rw_i==INIT_R_WDW_STEPS-1)
            return;

        //Finish rolling window, advance moves
        SplitListAtMove(move_list, start_move+INIT_R_WDW_SIZE/2);
        for (int m=start_move; m<start_move+INIT_R_WDW_SIZE/2; m++)
        {
            for (int s=0; s<SNAKES_PER_PLAYER; s++)
            {
                if (!current_init_st.IsSnakeAlive(s+dff))
                    continue;
                int ftick;
                int item_i = move_list.GetItemFromMoveTick(s, m, ftick);
                SetMoveFromMutableItem(current_init_st, s+dff, item_i, move_list);
            }
            TurnInfo info = {};
            current_init_st.SimulateTurn<mirror>(info);
            prev_heuristic += PlayerSingleHeuristic(current_init_st, info, is_player) * INI_DECAY_LOOKUP[m]; 
        
            if (current_init_st.powers_left==0 || current_init_st.turn>=MAX_TURNS)
                return; //Don't check terminal, considers rival snakes
            
        }
    }
}

void AdversarialOptimization(const State &i_state, MutableList &player_list, MutableList &rival_list, 
    uint64_t time_limit, uint32_t &iterations)
{
    uint64_t start_time = T_DURATION(turn_start, T_NOW);
    if (start_time > time_limit)
    {
        cerr<<"Time ended!! "<<start_time<<"/"<<time_limit<<endl;
        return;
    }
    uint64_t window_duration = (time_limit - start_time) / ADV_R_WDW_STEPS;

    State current_init_st = i_state;
    float ply_prev_heur = 0;
    float riv_prev_heur = 0;

    State eval_state = current_init_st; //Remove heuristic
    EvaluateMovesAdversarial(eval_state, player_list, rival_list, 0, ADV_R_WDW_SIZE);

    for (int rw_i=0; rw_i<ADV_R_WDW_STEPS; rw_i++)
    {
        int start_move = ADV_R_WDW_SIZE * rw_i / 2;
        int last_move = ADV_R_WDW_SIZE + start_move;

        uint64_t win_time_limit = start_time + window_duration*(rw_i+1);
        uint64_t curr_time = T_DURATION(turn_start, T_NOW);
        int current_max_mut = MAX_ADV_MUTS;

        while (curr_time < win_time_limit)
        {
            MutableList own_candidate = player_list;
            MutableList riv_candidate = rival_list;

            int mut_amount = randMod(current_max_mut-MIN_MUTS+1) + MIN_MUTS;
            eval_state = current_init_st;

            if (player_list.heuristic < rival_list.heuristic)
            {
                Mutate(current_init_st, true, own_candidate, mut_amount, last_move, start_move);
                EvaluateMovesAdversarial(eval_state, own_candidate, riv_candidate, start_move, last_move);
                own_candidate.heuristic += ply_prev_heur;
                riv_candidate.heuristic += riv_prev_heur;

                //Accept mutation
                if (own_candidate.heuristic >= player_list.heuristic)
                {
                    player_list = own_candidate;
                    rival_list = riv_candidate;
                }
            }
            else //Rival has less
            {
                Mutate(current_init_st, false, riv_candidate, mut_amount, last_move, start_move);
                EvaluateMovesAdversarial(eval_state, own_candidate, riv_candidate, start_move, last_move);
                own_candidate.heuristic += ply_prev_heur;
                riv_candidate.heuristic += riv_prev_heur;

                if (riv_candidate.heuristic >= rival_list.heuristic)
                {
                    player_list = own_candidate;
                    rival_list = riv_candidate;
                }
            }

            iterations++;
            if ((iterations & 15) == 0) //Check each several
            {
                curr_time = T_DURATION(turn_start, T_NOW);
                uint64_t t_rem = win_time_limit - curr_time;
                current_max_mut = MIN_MUTS + (MAX_ADV_MUTS - MIN_MUTS) * t_rem / window_duration;

                if (curr_time>time_limit) return;
            }
        }

        if (rw_i==ADV_R_WDW_STEPS-1)
            return;

        //Finish rolling window, advance moves
        SplitListAtMove(player_list, start_move+ADV_R_WDW_SIZE/2);
        SplitListAtMove(rival_list, start_move+ADV_R_WDW_SIZE/2);
        for (int m=start_move; m<start_move+ADV_R_WDW_SIZE/2; m++)
        {
            int ftick;
            for (int s=0; s<SNAKES_PER_PLAYER; s++)
            {
                if (current_init_st.IsSnakeAlive(s+player_diff))
                {
                    int item_i = player_list.GetItemFromMoveTick(s, m, ftick);
                    SetMoveFromMutableItem(current_init_st, s+player_diff, item_i, player_list);
                }
                if (current_init_st.IsSnakeAlive(s+rival_diff))
                {
                    int item_i = rival_list.GetItemFromMoveTick(s, m, ftick);
                    SetMoveFromMutableItem(current_init_st, s+rival_diff, item_i, rival_list);
                }
            }
            TurnInfo info = {};
            current_init_st.SimulateTurn<false>(info);
            
            ply_prev_heur += AdversarialHeuristic(current_init_st, info, true)  * ADV_DECAY_LOOKUP[m];
            riv_prev_heur += AdversarialHeuristic(current_init_st, info, false) * ADV_DECAY_LOOKUP[m];
        
            if (current_init_st.IsTerminal())
                return;
        }
    }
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
    ReadGrid(cin);
    ReadSnakeIds(cin);

    State actual_state;
    actual_state.ReadTurnInputs(cin, false);

    FillDisputeLookup();
    
    seed = time(NULL);
    ostringstream oss;

    MutableList player_moves, rival_moves;
    player_moves.InitializeRandom();
    
    uint64_t cache_snakes[GRID_SIZE];
    State single_state = actual_state;
    RemoveOpponentSnakes(single_state, true, cache_snakes);

    uint32_t iterations = 0;
    uint32_t time_elapsed = 0;
    while (time_elapsed < FIRST_TURN_DISPUTE_MCS)
    {
        uint64_t alloc_time = min(INITIAL_SINGLE_MCS, FIRST_TURN_DISPUTE_MCS-time_elapsed);
        OptimizeSinglePlayer<true>(single_state, player_moves, alloc_time, true, iterations);
        time_elapsed = T_DURATION(turn_start, T_NOW);
    }
    oss << "[PDATA]["<<game_turn<<"] sp_heuristic = "<<fixed<<setprecision(3)<<player_moves.heuristic<<endl;
    oss << "[PDATA]["<<game_turn<<"] sp_iterations = "<<iterations<<endl;
    oss << "[PDATA]["<<game_turn<<"] sp_time = "<<T_DURATION(turn_start, T_NOW)<<endl;
    cerr<<oss.str()<<endl;
    ToggleRemovedSnakes(cache_snakes);

    iterations = 0;
    rival_moves = InvertMutableList(player_moves);
    AdversarialOptimization(actual_state, player_moves, rival_moves, FIRST_TURN_TOTAL_MCS, iterations);
    oss.str("");
    oss << "[PDATA]["<<game_turn<<"] ply_heur = "<<fixed<<setprecision(3)<<player_moves.heuristic<<endl;
    oss << "[PDATA]["<<game_turn<<"] riv_heur = "<<fixed<<setprecision(3)<<rival_moves.heuristic<<endl;
    oss << "[PDATA]["<<game_turn<<"] a_iterations = "<<iterations<<endl;
    oss << "[PDATA]["<<game_turn<<"] a_time = "<<T_DURATION(turn_start, T_NOW)<<endl;
    oss << "[PDATA]["<<game_turn<<"] disputes = "<<dispute_insertions<<endl;
    oss << "[PDATA]["<<game_turn<<"] disp_ratio = "<<dispute_ratio;
    cerr<<oss.str()<<endl;

    ExecuteActions(actual_state, player_moves);

    while (1)
    {
        game_turn++;
        actual_state.ReadTurnInputs(cin);
        actual_state.turn = game_turn;
        
        player_moves.RemoveLastMove();
        rival_moves.RemoveLastMove();

        time_elapsed = 0;
        iterations = 0;


        // Search optimal for player
        single_state = actual_state;
        RemoveOpponentSnakes(single_state, true, cache_snakes);
        OptimizeSinglePlayer<false>(single_state, player_moves, NEXT_SINGLE_MCS, true, iterations);
        oss.str("");
        oss << "[PDATA]["<<game_turn<<"] sp_heuristic = "<<fixed<<setprecision(3)<<player_moves.heuristic<<endl;
        oss << "[PDATA]["<<game_turn<<"] sp_iterations = "<<iterations<<endl;
        oss << "[PDATA]["<<game_turn<<"] sp_time = "<<T_DURATION(turn_start, T_NOW)<<endl;
        cerr<<oss.str()<<endl;
        ToggleRemovedSnakes(cache_snakes);

        // Search optimal for rival
        single_state = actual_state;
        iterations = 0;
        RemoveOpponentSnakes(single_state, false, cache_snakes);
        OptimizeSinglePlayer<false>(single_state, rival_moves, NEXT_SINGLE_MCS, false, iterations);
        oss.str("");
        oss << "[PDATA]["<<game_turn<<"] sr_heuristic = "<<fixed<<setprecision(3)<<rival_moves.heuristic<<endl;
        oss << "[PDATA]["<<game_turn<<"] sr_iterations = "<<iterations<<endl;
        oss << "[PDATA]["<<game_turn<<"] sr_time = "<<T_DURATION(turn_start, T_NOW)<<endl;
        cerr<<oss.str()<<endl;
        ToggleRemovedSnakes(cache_snakes);
        time_elapsed = T_DURATION(turn_start, T_NOW);

        iterations = 0;
        AdversarialOptimization(actual_state, player_moves, rival_moves, LIMIT_TURN_MCS, iterations);
        oss.str("");
        oss << "[PDATA]["<<game_turn<<"] ply_heur = "<<fixed<<setprecision(3)<<player_moves.heuristic<<endl;
        oss << "[PDATA]["<<game_turn<<"] riv_heur = "<<fixed<<setprecision(3)<<rival_moves.heuristic<<endl;
        oss << "[PDATA]["<<game_turn<<"] a_iterations = "<<iterations<<endl;
        oss << "[PDATA]["<<game_turn<<"] a_time = "<<T_DURATION(turn_start, T_NOW)<<endl;
        oss << "[PDATA]["<<game_turn<<"] disputes = "<<dispute_insertions<<endl;
        oss << "[PDATA]["<<game_turn<<"] disp_ratio = "<<dispute_ratio;
        cerr<<oss.str()<<endl;

        ExecuteActions(actual_state, player_moves);
    }
}
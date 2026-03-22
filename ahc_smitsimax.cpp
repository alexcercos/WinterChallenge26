#pragma GCC optimize("Ofast","unroll-all-loops","omit-frame-pointer","inline","unsafe-math-optimizations")
#pragma GCC option("arch=native","tune=native","no-zero-upper") //Enable AVX
#pragma GCC target("avx2")
#include <x86intrin.h> //AVX/SSE Extensions
#include <bits/stdc++.h> //All main STD libraries

using namespace std;
using namespace std::chrono;
// #define NDEBUG

#ifndef NDEBUG
    #define constinit
#endif

#pragma region configuration

//Mutation weights
constexpr int MUTATE_W_TGT_PW = 50;
constexpr int MUTATE_W_TAIL   = 20;
constexpr int MUTATE_W_DRIFT  = 15;
constexpr int MUTATE_W_MARGIN = 10;
constexpr int MUTATE_W_RANDOM =  5;

constexpr int SNAKEMUT_MOVES = 10; //To keep it simple; if >4 pick last

//Disputes
//To converge more easily for dispute calculation
constexpr float INIT_MIN_DISPUTE_VALUE = 0.2f;
constexpr float INIT_MAX_DISPUTE_VALUE = 10.0f;
constexpr float INIT_TERMINAL_BONUS = 10.0f; //Added

constexpr int INIT_R_WDW_SIZE = 8;
constexpr int INIT_R_WDW_STEPS = 15;
constexpr int INIT_MAX_MUT_CHANCE = 100;
constexpr int INIT_MIN_MUT_CHANCE = 10;

//Adversarial HC
constexpr float TERMINAL_BONUS = 50.0f; //Added

constexpr int ADV_R_WDW_SIZE = 4;
constexpr int ADV_R_WDW_STEPS = 10;
constexpr int ADV_MAX_MUT_CHANCE = 100;
constexpr int ADV_MIN_MUT_CHANCE = 10;
constexpr int ADV_ITERATIONS = 50; //Total iterations in one rollout

//Smitsimax
constexpr bool TREE_REUSE = true;
constexpr float UCB_exp = 10.0f;
constexpr float SM_RUNNING_AVG = 0.3f;

//Weights for snake score evaluation
constexpr float GLOBAL_SCORE_WEIGHT = 0.3f; 
constexpr float GLOBAL_HEURISTIC_WEIGHT = 0.1f;
constexpr float LOCAL_HEURISTIC_WEIGHT = 1.0f - GLOBAL_SCORE_WEIGHT - GLOBAL_HEURISTIC_WEIGHT;

constexpr float LOSSES_SCORE = 1.2f; // Weight of piece loss
constexpr float EAT_SCORE = 1.0f; // Weight of piece gain
constexpr float DIE_SCORE = 1.6f; // Weight of snake killed (per piece)
constexpr float BLOCK_SCORE = 0.5f; // Weight of blocking other snake
constexpr float DEAD_SNAKE_PENALIZATION = -1.0f; //Heuristic value of killed snake (in next turns)
constexpr float MIN_DISPUTE_VALUE = 0.8f;
constexpr float MAX_DISPUTE_VALUE = 2.5f;

constexpr float SNAKE_LENGTH_FACTOR = 0.03f; // Weight of snake length
constexpr float SNAKE_LENGTH_POW = 1.5f; // Length sc = (length)^pow

//Other
constexpr int MARGIN_DRIFT = 3; //Max mutable change in margin
constexpr int TARGET_DRIFT = 5; //Max mutable change in target drift

constexpr int LOOK_POW_RANGE = 4; //Range to look for power targets
constexpr uint64_t POW_DIST_MASKS[LOOK_POW_RANGE] =
{
    0x0000000814080000,
    0x0000081422140800,
    0x0008142241221408,
    0x0014224100412214,
};
//Heuristic weights added by being close to target sources (<< score from eating)
constexpr float POW_DIST_WEIGHT[LOOK_POW_RANGE] = { 0.07f, 0.04f, 0.025f, 0.015f };

constexpr float DECAY_TARGET = 0.001f; // The weight at max move
constexpr int DECAY_LIMIT = 60; //Position of decay target value

#pragma endregion

#pragma region constants
//Non configurable constants

constexpr int TREE_NODES = 84; // 4 + 16 + 64
constexpr int TREE_DEPTH = 3;
constexpr int ADV_ST_ITR = ADV_ITERATIONS / ADV_R_WDW_STEPS;

//Checks
static_assert(LOCAL_HEURISTIC_WEIGHT>=0.0f);
static_assert(ADV_ST_ITR>0);
#pragma endregion

//Includes (just those that don't need changes)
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
constexpr uint64_t FIRST_TURN_DISP_MCS = 940'000;
constexpr uint64_t FIRST_TURN_MCS = 990'000;
constexpr uint64_t LIMIT_TURN_MCS = 43'000;

constexpr uint64_t DISP_ROLLOUT_MCS = 10'000;

#define TIME_UNIT microseconds
#define CLOCK_USED system_clock
time_point<CLOCK_USED> turn_start;

#define T_NOW (CLOCK_USED::now())
#define T_DURATION(start,end) (duration_cast<TIME_UNIT>((end) - (start)).count())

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

constexpr float DISPUTE_K = 5.0f; //Divisive factor in exponent


//Move constants in deque for dependency

constexpr int MAX_PLAYER_SNAKES = 4;
constexpr int MAX_WIDTH = 44; //Can go out of bounds though
constexpr int MAX_HEIGHT = 24;
constexpr int MAX_TURNS = 200;

constexpr int X_DISP = 10; //Displace in mask lookup position
constexpr int Y_DISP = 64 - MAX_HEIGHT - 8; //Some margin for down-drops

int WIDTH, HEIGHT;
int SNAKES_PER_PLAYER;
int PLAYER_ID;
int player_diff, rival_diff; //Offsets for ID

int game_turn = 0;

inline bool IsPlayerSnake(int id) { return (id>=SNAKES_PER_PLAYER) == PLAYER_ID; }
inline int16_t MirrorX(int16_t x) { return (WIDTH - 1 - (x-X_DISP)) + X_DISP; }

uint64_t grid_columns[GRID_SIZE];


constexpr array<float, MAX_TURNS*2+1> generate_dispute_exp_table()
{
    array<float, MAX_TURNS*2+1> table{};

    for (int t = 0; t < MAX_TURNS*2+1; ++t)
    {
        table[t] = expf(-(t-MAX_TURNS)/DISPUTE_K);
    }
    
    return table;
}

// Guaranteed to be initialized at compile-time/load-time
constinit const array<float, MAX_TURNS*2+1> DISPUTE_EXP_LOOKUP = generate_dispute_exp_table();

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
    float WEIGHT_eat; //Weight for eating power source
    float WEIGHT_loss; //Weight for losing parts
    float WEIGHT_block; //Weight for blocking rival snakes (collide against snake)
    float WEIGHT_die;  //Weight for losing full snake
    float MAX_dispute, MIN_dispute; //Min-max dispute weights

    float snake_heuristics[MAX_PLAYER_SNAKES*2];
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
    void HeadToHeadCollision(int s1, int s2, TurnInfo &info);
    void ReviewSnakeCollision(int s, TurnInfo &info, int16_t x, int16_t y);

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
    bool is_player = IsPlayerSnake(s);

    if (snakes[s].IsKilled())
    {
        info.snake_heuristics[s] -= info.WEIGHT_die * 3;
        KillSnake(s);
    }
    else
    {
        info.snake_heuristics[s] -= info.WEIGHT_loss;
        UpdateScore(s, -1);
    }
}

void State::ReviewSnakeCollision(int snk, TurnInfo &info, int16_t x, int16_t y)
{
    if (check_bit(grid_columns[x], y)>0) return; //Is wall

    for (int s=0; s<MAX_PLAYER_SNAKES*2; s++)
    {
        //Collides against snake
        if (check_bit(snakes[s].mask[x], y)>0)
        {
            if (IsPlayerSnake(snk) == IsPlayerSnake(s))
                info.snake_heuristics[s] -= info.WEIGHT_block; //Penalize
            else
                info.snake_heuristics[s] += info.WEIGHT_block; //Reward
            return;
        }
    }
}

void State::HeadToHeadCollision(int s1, int s2, TurnInfo &info)
{
    //Extra bonus/punishment
    bool s1_player = IsPlayerSnake(s1);
    bool s2_player = IsPlayerSnake(s2);

    if (s1_player == s2_player)
    {
        //Both penalized extra
        info.snake_heuristics[s1] -= info.WEIGHT_loss/2;
        info.snake_heuristics[s2] -= info.WEIGHT_loss/2;
    }
    else if (snakes[s1].body.size > snakes[s2].body.size)
    {
        info.snake_heuristics[s1] += info.WEIGHT_block/2;
        info.snake_heuristics[s2] -= info.WEIGHT_loss/2;
    }
    else if (snakes[s1].body.size < snakes[s2].body.size)
    {
        info.snake_heuristics[s1] -= info.WEIGHT_loss/2;
        info.snake_heuristics[s2] += info.WEIGHT_block/2;
    }
    //No effect if same size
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
            info.snake_heuristics[s] -= info.WEIGHT_die * snakes[s].body.size;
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
            float adv_factor = max(info.MIN_dispute, min(DISPUTE_EXP_LOOKUP[MAX_TURNS+advantage], info.MAX_dispute));

            info.snake_heuristics[s] += adv_factor * info.WEIGHT_eat;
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
            ReviewSnakeCollision(s, info, x, y);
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
                HeadToHeadCollision(i, j, info);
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
                info.snake_heuristics[s_i] -= info.WEIGHT_die * snakes[s_i].body.size;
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


#pragma region lookups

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

constexpr array<float, MAX_TURNS+1> generate_decay_table()
{
    array<float, MAX_TURNS+1> table{};
    
    const float lnK = logf(DECAY_TARGET); 

    for (int t = 0; t < MAX_TURNS+1; ++t)
    {
        // Formula: exp( (t / horizon) * ln(K) )
        // Result: When t=0, exp(0) = 1.0
        // Result: When t=horizon, exp(lnK) = K
        table[t] = expf((static_cast<float>(t) / (DECAY_LIMIT-1)) * lnK);
    }
    
    return table;
}

// Guaranteed to be initialized at compile-time/load-time
constinit const array<float, MAX_TURNS+1> DECAY_LOOKUP = generate_decay_table();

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
        arr[i] = 1.0f / sqrtf(i+1);
    
    return arr;
}

//Works live
constinit const array<float, TOTAL_LOOKUP> SQRT_LN_LOOKUP = make_sqrt_ln_lookup();
constinit const array<float, TOTAL_LOOKUP> INV_SQRT_LOOKUP = make_inv_sqrt_lookup();

#pragma endregion

#pragma region mutations

constexpr uint32_t MOVETYPE_TARGET = 0;
constexpr uint32_t MOVETYPE_TAIL = 1;

struct SnakeMutable
{
    uint32_t moves[SNAKEMUT_MOVES];
    float heuristic;

    static constexpr uint32_t MASK_TARGET    = 0x3F; // 6 bits
    static constexpr uint32_t MASK_MOVE_TYPE = 0x01; // 1 bit
    static constexpr uint32_t MASK_MARGIN    = 0x0F; // 4 bits
    static constexpr uint32_t MASK_SNAKE_ID  = 0x03; // 2 bits (only own)
    static constexpr uint32_t MASK_PREF      = 0x1F; // 5 bits
    static constexpr uint32_t MASK_PREF_TH   = 0x07; // 3 bits

    //Shift X = 0
    static constexpr uint32_t SHIFT_Y         = 6;
    static constexpr uint32_t SHIFT_MOVE_TYPE = 12;
    static constexpr uint32_t SHIFT_MARGIN    = 13;
    static constexpr uint32_t SHIFT_SNAKE_ID  = 19;
    static constexpr uint32_t SHIFT_PREF      = 21;
    static constexpr uint32_t SHIFT_PREF_TH   = 26;

    inline uint32_t get_target_x(int idx) const     { assert(idx>=0 && idx<SNAKEMUT_MOVES); return moves[idx] & MASK_TARGET; }
    inline uint32_t get_target_y(int idx) const     { assert(idx>=0 && idx<SNAKEMUT_MOVES); return (moves[idx] >> SHIFT_Y) & MASK_TARGET; }
    inline uint32_t get_move_type(int idx) const    { assert(idx>=0 && idx<SNAKEMUT_MOVES); return (moves[idx] >> SHIFT_MOVE_TYPE) & MASK_MOVE_TYPE; }
    inline uint32_t get_margin(int idx) const       { assert(idx>=0 && idx<SNAKEMUT_MOVES); return (moves[idx] >> SHIFT_MARGIN) & MASK_MARGIN; }
    inline uint32_t get_snake_id(int idx) const     { assert(idx>=0 && idx<SNAKEMUT_MOVES); return (moves[idx] >> SHIFT_SNAKE_ID) & MASK_SNAKE_ID; }
    inline uint32_t get_preference(int idx) const   { assert(idx>=0 && idx<SNAKEMUT_MOVES); return (moves[idx] >> SHIFT_PREF) & MASK_PREF; }
    inline uint32_t get_threshold(int idx) const    { assert(idx>=0 && idx<SNAKEMUT_MOVES); return (moves[idx] >> SHIFT_PREF_TH) & MASK_PREF_TH; }

    inline void set_target_x(int idx, uint32_t v)
        { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (moves[idx] & ~(MASK_TARGET)) | (v & MASK_TARGET); }
    inline void set_target_y(int idx, uint32_t v)
        { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (moves[idx] & ~(MASK_TARGET << SHIFT_Y)) | ((v & MASK_TARGET) << SHIFT_Y); }
    inline void set_move_type(int idx, uint32_t v)
        { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (moves[idx] & ~(MASK_MOVE_TYPE << SHIFT_MOVE_TYPE)) | ((v & MASK_MOVE_TYPE) << SHIFT_MOVE_TYPE); }
    inline void set_margin(int idx, uint32_t v)
        { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (moves[idx] & ~(MASK_MARGIN << SHIFT_MARGIN)) | ((v & MASK_MARGIN) << SHIFT_MARGIN); }
    inline void set_snake_id(int idx, uint32_t v)
        { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (moves[idx] & ~(MASK_SNAKE_ID << SHIFT_SNAKE_ID)) | ((v & MASK_SNAKE_ID) << SHIFT_SNAKE_ID); }
    inline void set_preference(int idx, uint32_t v)
        { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (moves[idx] & ~(MASK_PREF << SHIFT_PREF)) | ((v & MASK_PREF) << SHIFT_PREF); }
    inline void set_threshold(int idx, uint32_t v)
        { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (moves[idx] & ~(MASK_PREF_TH << SHIFT_PREF)) | ((v & MASK_PREF_TH) << SHIFT_PREF_TH); }

    inline void set_random(int idx) { assert(idx>=0 && idx<SNAKEMUT_MOVES); moves[idx] = (xorshift32()&0xffffffff); }

    int GetItemFromMoveTick(const int target_tick) const;
};

int SnakeMutable::GetItemFromMoveTick(const int target_tick) const
{
    int first_tick = 0;
    // Find which item corresponds to the target_tick
    for (int i = 0; i < SNAKEMUT_MOVES; i++)
    {
        int duration = get_margin(i) + 1; 
        if (first_tick + duration > target_tick)
            return i; //Item index

        first_tick += duration;
    }
    return SNAKEMUT_MOVES-1; //Return last as fallback
}

constexpr int CWM1_TGT_PW = MUTATE_W_TGT_PW;
constexpr int CWM2_TAIL   = CWM1_TGT_PW + MUTATE_W_TAIL;
constexpr int CWM3_DRIFT  = CWM2_TAIL   + MUTATE_W_DRIFT;
constexpr int CWM4_MARGIN = CWM3_DRIFT  + MUTATE_W_MARGIN;
constexpr int CWM_TOTAL_W = CWM4_MARGIN + MUTATE_W_RANDOM;

void Mutate(SnakeMutable &sm, const State &state, const int snake_id)
{
    //One mutation
    int idx = randMod(SNAKEMUT_MOVES);
    int mut_type = randMod(CWM_TOTAL_W);
    bool is_player = IsPlayerSnake(snake_id);

    if (mut_type < CWM1_TGT_PW)
    {
        sm.set_random(idx); //Randomize params

        //Selection based on previous index target X
        int prev_x;
        if (idx == 0)
            prev_x = state.snakes[snake_id].body.head_x;
        else
            prev_x = sm.get_target_x(idx-1);
        
        //Pick random nearby target
        int min_x = max(prev_x-LOOK_POW_RANGE, X_DISP);
        int max_x = min(prev_x+LOOK_POW_RANGE, X_DISP+WIDTH-1);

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
                
                sm.set_target_x(idx, pick_x);
                sm.set_target_y(idx, pick_y);
                return;
            }
            
            clear_bit(valid_cols, bit_idx); 
        }

        //Select random
        auto [x,y] = powers_list[randMod(powers_list.size())];
        sm.set_target_x(idx, x);
        sm.set_target_y(idx, y);
    }
    else if (mut_type < CWM2_TAIL)
    {
        sm.set_random(idx); //Randomize params
        sm.set_move_type(idx, MOVETYPE_TAIL);

        int total_snakes = is_player ? state.snakes_left : state.rival_snakes_left;
        if (total_snakes==1)
        {
            sm.set_snake_id(idx, snake_id); //Only itself left
            return;
        }
        int target_snk = randMod(total_snakes);
        
        for (int i=0; i<SNAKES_PER_PLAYER; i++)
        {
            int true_id = i + (is_player ? player_diff : rival_diff);
            if (!state.IsSnakeAlive(true_id))
                continue;
            if (target_snk==0)
            {
                sm.set_snake_id(idx, true_id);
                return;
            }
            target_snk--;
        }
    }
    else if (mut_type < CWM3_DRIFT)
    {
        int tx = sm.get_target_x(idx);
        int ty = sm.get_target_y(idx);
        tx = clamp(tx + int(randMod(TARGET_DRIFT*2+1) - TARGET_DRIFT), 0, 63);
        ty = clamp(ty + int(randMod(TARGET_DRIFT*2+1) - TARGET_DRIFT), 0, 63);
        sm.set_target_x(idx, tx);
        sm.set_target_y(idx, ty);
    }
    else if (mut_type < CWM4_MARGIN)
    {
        // Time Shifting (Margin adjust)
        int margin = sm.get_margin(idx);
        int r = randMod(3);
        if (r == 0)
            sm.set_margin(idx, max(0, margin - 1 - (int)randMod(MARGIN_DRIFT)));
        else if (r==1) 
            sm.set_margin(idx, min(63, margin + 1 + (int)randMod(MARGIN_DRIFT)));
        else
            sm.set_margin(idx, randMod(64));
    }
    else //Random
    {
        sm.set_random(idx);
    }
}

inline bool PositionSolid(const State &state, int px, int py, bool tail_solid)
{
    if (px < 0 || px >= GRID_SIZE || py < 0 || py >= GRID_SIZE) return true;
    if (check_bit(grid_columns[px], py)) return true;
    if (check_bit(state.cache_snakemask[px], py))
    {
        if (tail_solid) return true;

        for (int s=0; s<MAX_PLAYER_SNAKES*2; s++)
        {
            if (!state.IsSnakeAlive(s)) continue;
            if (px==state.snakes[s].body.tail_x && py == state.snakes[s].body.tail_y)
                return false;
        }
        return true;
    }
    return false;
}

void SetMoveFromMutableItem(State &state, const int snake_id, const int item_id, SnakeMutable &sm)
{
    auto& snake = state.snakes[snake_id];
    int16_t curr_x = snake.body.head_x;
    int16_t curr_y = snake.body.head_y;
    //Extract items
    int32_t target_x = int32_t(sm.get_target_x(item_id));
    int32_t target_y = int32_t(sm.get_target_y(item_id));
    uint32_t move_type = sm.get_move_type(item_id);
    uint32_t target_snake = sm.get_snake_id(item_id);
    uint32_t preference = sm.get_preference(item_id);
    uint32_t pref_th = sm.get_threshold(item_id);

    if (move_type == MOVETYPE_TAIL && state.IsSnakeAlive(target_snake))
    {
        target_x = state.snakes[target_snake].body.tail_x;
        target_y = state.snakes[target_snake].body.tail_y;
        //Override target each move
        sm.set_target_x(item_id, target_x);
        sm.set_target_y(item_id, target_y);
    }
    
    int32_t best_move = -1;
    int best_axis_dist = MAX_TURNS;
    for (int i=0; i<4; i++)
    {
        uint32_t next_move = MOVE_PREF_LOOKUP[preference][i];
        if (invalid_move(snake.body.get_last_move(), next_move))
            continue;
        if (PositionSolid(state, curr_x+DX[next_move], curr_y+DY[next_move], true))
        {
            //Go towards tail in any case
            if (move_type==MOVETYPE_TAIL && (curr_x+DX[next_move]==target_x) && (curr_y+DY[next_move]==target_y))
            {
                best_move = next_move;
                break;
            }
            continue;
        }
        
        //Check if goes closer
        if (abs(target_y - curr_y) > abs(target_y - curr_y - DY[next_move]))
        {
            int mov_diff = abs(target_y - curr_y - DY[next_move]);
            if (best_axis_dist - pref_th > mov_diff)
            {
                best_axis_dist = mov_diff;
                best_move = next_move;
            }
            continue;
        }
        if (abs(target_x - curr_x) > abs(target_x - curr_x - DX[next_move]))
        {
            int mov_diff = abs(target_x - curr_x - DX[next_move]);
            if (best_axis_dist - pref_th > mov_diff)
            {
                best_axis_dist = mov_diff;
                best_move = next_move;
            }
            continue;
        }
        if (best_move<0) //Don't collide
        {
            best_move = next_move;
            continue;
        }
    }

    if (best_move >= 0)
    {
        snake.next_move = best_move;
        return;
    }

    //Retry without tails
    for (int i=0; i<4; i++)
    {
        uint32_t next_move = MOVE_PREF_LOOKUP[preference][i];
        if (invalid_move(snake.body.get_last_move(), next_move))
            continue;
        if (PositionSolid(state, curr_x+DX[next_move], curr_y+DY[next_move], false))
            continue;
        
        //Check if goes closer
        if (abs(target_y - curr_y) > abs(target_y - curr_y - DY[next_move]))
        {
            int mov_diff = abs(target_y - curr_y - DY[next_move]);
            if (best_axis_dist - pref_th > mov_diff)
            {
                best_axis_dist = mov_diff;
                best_move = next_move;
            }
            continue;
        }
        if (abs(target_x - curr_x) > abs(target_x - curr_x - DX[next_move]))
        {
            int mov_diff = abs(target_x - curr_x - DX[next_move]);
            if (best_axis_dist - pref_th > mov_diff)
            {
                best_axis_dist = mov_diff;
                best_move = next_move;
            }
            continue;
        }
        if (best_move<0) //Don't collide
        {
            best_move = next_move;
            continue;
        }
    }

    if (best_move >= 0) //Can eat, go there
    {
        snake.next_move = best_move;
        return;
    }
    //No moves
    snake.next_move = snake.body.get_last_move();
}

void SetRandom(SnakeMutable (&ms)[MAX_PLAYER_SNAKES])
{
    for (int s=0; s<MAX_PLAYER_SNAKES; s++)
    {
        for (int i=0; i<SNAKEMUT_MOVES; i++)
            ms[s].set_random(i);
    }
}

#pragma endregion

#pragma region disputes

//Calculate near-power mask
inline float PowerDistance(const State &st, const int16_t head_x, const int16_t head_y)
{
    uint64_t mask = 0;
    int col = 0;
    float score = 0;

    for (int x=head_x-3; x<=head_x+3; x++, col++)
    {
        if (x<X_DISP) continue;
        if (x>=X_DISP+MAX_WIDTH) break;
        // Extract 7 bits around head_y
        uint64_t column_bits = (st.power_bitmask[x] >> (head_y - 3)) & 0x7F;

        // Place into mask with 8-bit spacing
        mask |= (column_bits << (col * 8));
    }

    for (int i=0; i<LOOK_POW_RANGE; i++)
    {
        //Add scores by distance
        uint64_t hits = mask & POW_DIST_MASKS[i];
        score += __builtin_popcountll(hits) * POW_DIST_WEIGHT[i];
    }
    return score;
}

void SinglePlayerHeuristic(const State &st, const TurnInfo &info, float (&heuristics)[MAX_PLAYER_SNAKES])
{
    //Complete individual heuristics
    float total_h = 0;
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        heuristics[s] = 0;
        if (!st.IsSnakeAlive(s+player_diff))
        {
            heuristics[s] += DEAD_SNAKE_PENALIZATION;
            total_h += heuristics[s];
            continue;
        }
        auto &snake = st.snakes[s+player_diff];

       heuristics[s] = info.snake_heuristics[s+player_diff];
       heuristics[s] += PowerDistance(st, snake.body.head_x, snake.body.head_y);
       heuristics[s] += SNAKE_LENGTH_FACTOR * powf(snake.body.size, SNAKE_LENGTH_POW);
        
        total_h += heuristics[s];
    }
    //Aggregate heuristics
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        heuristics[s]*=LOCAL_HEURISTIC_WEIGHT;
        heuristics[s]+=(total_h * GLOBAL_HEURISTIC_WEIGHT);
    }
    //Final score not used here
}

void EvaluateMovesSingle(State &eval_state, SnakeMutable (&pl_snakes)[MAX_PLAYER_SNAKES], int first_move, int total_moves)
{
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
        pl_snakes[s].heuristic = 0;

    for (int m=0; m<total_moves; m++)
    {
        assert(m+first_move<=MAX_TURNS);
        for (int s=0; s<SNAKES_PER_PLAYER; s++)
        {
            int item_p = pl_snakes[s].GetItemFromMoveTick(m);
            SetMoveFromMutableItem(eval_state, s+player_diff, item_p, pl_snakes[s]);
        }
        TurnInfo info = {};
        info.MAX_dispute = INIT_MAX_DISPUTE_VALUE;
        info.MIN_dispute = INIT_MIN_DISPUTE_VALUE;
        info.WEIGHT_loss = LOSSES_SCORE;
        info.WEIGHT_eat =  EAT_SCORE;
        info.WEIGHT_die =  DIE_SCORE;
        info.WEIGHT_block = BLOCK_SCORE;
        
        eval_state.SimulateTurn<true>(info);

        float heuristics[MAX_PLAYER_SNAKES];
        SinglePlayerHeuristic(eval_state, info, heuristics);

        //Add to lists
        for (int s=0; s<SNAKES_PER_PLAYER; s++)
        {
            //Already weighted (global/local heuristic)
            pl_snakes[s].heuristic += heuristics[s] * DECAY_LOOKUP[m+first_move];
        }

        if (eval_state.powers_left==0 || eval_state.turn>=MAX_TURNS)
        {
            for (int s=0; s<SNAKES_PER_PLAYER; s++)
                pl_snakes[s].heuristic += GLOBAL_SCORE_WEIGHT * INIT_TERMINAL_BONUS * DECAY_LOOKUP[first_move+m];
            return; //Don't check terminal, considers rival snakes
        }
    }
}

//Single player optimization, fill dispute matrix
void DisputeCalculation(const State &i_state, uint64_t alloc_time, uint32_t &iterations)
{
    SnakeMutable pl_snakes[MAX_PLAYER_SNAKES] = {};
    SetRandom(pl_snakes);
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
        pl_snakes[s].heuristic = -FLT_MAX;
    uint64_t window_duration = alloc_time / INIT_R_WDW_STEPS;

    State current_init_st = i_state;
    float prev_heuristics[MAX_PLAYER_SNAKES] = {};

    for (int rw_i=0; rw_i<INIT_R_WDW_STEPS; rw_i++)
    {
        int start_move = INIT_R_WDW_SIZE * rw_i / 2;
        int last_move = INIT_R_WDW_SIZE + start_move;

        uint64_t win_time_limit = window_duration*(rw_i+1);
        uint64_t curr_time = T_DURATION(turn_start, T_NOW);
        int current_mut_chance = INIT_MAX_MUT_CHANCE;

        while (curr_time < win_time_limit)
        {
            SnakeMutable candidate[MAX_PLAYER_SNAKES];
            memcpy(candidate, pl_snakes, sizeof(pl_snakes));

            for (int s=0; s<SNAKES_PER_PLAYER; s++)
            {
                if (randMod(100) > current_mut_chance)
                    continue;
                Mutate(candidate[s], current_init_st, s);
            }
            State eval_state = current_init_st;
            EvaluateMovesSingle(eval_state, candidate, start_move, INIT_R_WDW_SIZE);
            
            for (int s=0; s<SNAKES_PER_PLAYER; s++)
            {
                candidate[s].heuristic += prev_heuristics[s];

                if (candidate[s].heuristic > pl_snakes[s].heuristic)
                    pl_snakes[s] = candidate[s];
            }

            iterations++;
            if ((iterations & 63) == 0) //Check each several
            {
                curr_time = T_DURATION(turn_start, T_NOW);
                uint64_t t_rem = win_time_limit - curr_time;
                current_mut_chance = INIT_MIN_MUT_CHANCE + (INIT_MAX_MUT_CHANCE - INIT_MIN_MUT_CHANCE) * t_rem / window_duration;
            }
        }

        //Finish rolling window, advance moves
        for (int m=0; m<INIT_R_WDW_SIZE/2; m++)
        {
            for (int s=0; s<SNAKES_PER_PLAYER; s++)
            {
                if (!current_init_st.IsSnakeAlive(s+player_diff))
                    continue;
                
                int item_i = pl_snakes[s].GetItemFromMoveTick(m);
                SetMoveFromMutableItem(current_init_st, s+player_diff, item_i, pl_snakes[s]);
            }
            TurnInfo info = {};
            info.MAX_dispute = INIT_MAX_DISPUTE_VALUE;
            info.MIN_dispute = INIT_MIN_DISPUTE_VALUE;
            info.WEIGHT_loss = LOSSES_SCORE;
            info.WEIGHT_eat =  EAT_SCORE;
            info.WEIGHT_die =  DIE_SCORE;
            info.WEIGHT_block = BLOCK_SCORE;
            current_init_st.SimulateTurn<true>(info);
            
            float new_h[MAX_PLAYER_SNAKES];
            SinglePlayerHeuristic(current_init_st, info, new_h);

            //Add to lists
            for (int s=0; s<SNAKES_PER_PLAYER; s++)
            {
                //Already weighted (global/local heuristic)
                prev_heuristics[s] += new_h[s] * DECAY_LOOKUP[m+start_move];
            }
            
            if (current_init_st.powers_left==0 || current_init_st.turn>=MAX_TURNS)
                return; //Don't check terminal, considers rival snakes
        }
        //Substract moves
        for (int s=0; s<SNAKES_PER_PLAYER; s++)
        {
            uint32_t margin = pl_snakes[s].get_margin(0);
            if (margin < INIT_R_WDW_SIZE/2)
            {
                //Init random with 1 move
                pl_snakes[s].set_random(0);
                pl_snakes[s].set_margin(0, 0);
            }
            else
                pl_snakes[s].set_margin(0, margin-INIT_R_WDW_SIZE/2);
        }
    }
}

#pragma endregion

#pragma region adv. HC rollout

void AdversarialHeuristic(const State &st, const TurnInfo &info, bool is_player, float (&heuristics)[MAX_PLAYER_SNAKES])
{
    int16_t dff = is_player ? player_diff : rival_diff;
    //Complete individual heuristics
    float total_h = 0;
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        heuristics[s] = 0;
        if (!st.IsSnakeAlive(s+dff))
        {
            heuristics[s] += DEAD_SNAKE_PENALIZATION;
            total_h += heuristics[s];
            continue;
        }
        auto &snake = st.snakes[s+dff];

        heuristics[s] = info.snake_heuristics[s+dff];
        heuristics[s] += PowerDistance(st, snake.body.head_x, snake.body.head_y);
        heuristics[s] += SNAKE_LENGTH_FACTOR * powf(snake.body.size, SNAKE_LENGTH_POW);
        
        total_h += heuristics[s];
    }

    //Add scores
    float curr_score = (st.score - st.rival_score) * GLOBAL_SCORE_WEIGHT;

    if (st.IsTerminal())
    {
        if (st.score > st.rival_score) curr_score += TERMINAL_BONUS;
        //Prevent ties
        if (st.score <= st.rival_score) curr_score -= TERMINAL_BONUS;
    }

    //Aggregate heuristics
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        heuristics[s]*=LOCAL_HEURISTIC_WEIGHT;
        heuristics[s]+=(total_h * GLOBAL_HEURISTIC_WEIGHT);
        heuristics[s]+=((is_player ? curr_score : -curr_score) * GLOBAL_SCORE_WEIGHT);
    }
}

void EvaluateMovesAdversarial(State &eval_state, SnakeMutable (&pl_snakes)[MAX_PLAYER_SNAKES],
    SnakeMutable (&rv_snakes)[MAX_PLAYER_SNAKES], int first_move, int total_moves)
{
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        pl_snakes[s].heuristic = 0;
        rv_snakes[s].heuristic = 0;
    }

    for (int m=0; m<total_moves; m++)
    {
        assert(m+first_move<=MAX_TURNS); //Should reach terminal and break
        for (int s=0; s<SNAKES_PER_PLAYER; s++)
        {
            int item_p = pl_snakes[s].GetItemFromMoveTick(m);
            int item_r = rv_snakes[s].GetItemFromMoveTick(m);
            SetMoveFromMutableItem(eval_state, s+player_diff, item_p, pl_snakes[s]);
            SetMoveFromMutableItem(eval_state, s+rival_diff, item_r, rv_snakes[s]);
        }
        TurnInfo info = {};
        info.MAX_dispute = MAX_DISPUTE_VALUE;
        info.MIN_dispute = MIN_DISPUTE_VALUE;
        info.WEIGHT_loss = LOSSES_SCORE;
        info.WEIGHT_eat =  EAT_SCORE;
        info.WEIGHT_die =  DIE_SCORE;
        info.WEIGHT_block = BLOCK_SCORE;
        
        eval_state.SimulateTurn<false>(info);

        float pl_heuristics[MAX_PLAYER_SNAKES];
        float rv_heuristics[MAX_PLAYER_SNAKES];
        AdversarialHeuristic(eval_state, info, true, pl_heuristics);
        AdversarialHeuristic(eval_state, info, false, rv_heuristics);

        //Add to lists
        for (int s=0; s<SNAKES_PER_PLAYER; s++)
        {
            //Already weighted (global/local heuristic)
            pl_snakes[s].heuristic += pl_heuristics[s] * DECAY_LOOKUP[m+first_move];
            rv_snakes[s].heuristic += rv_heuristics[s] * DECAY_LOOKUP[m+first_move];
        }

        if (eval_state.IsTerminal())
            return;
        
    }
}

//Return heuristic results for each snake
void AdversarialRollout(const State &i_state, uint32_t &iterations, 
    SnakeMutable (&pl_snakes)[MAX_PLAYER_SNAKES], SnakeMutable (&rv_snakes)[MAX_PLAYER_SNAKES])
{
    SetRandom(pl_snakes);
    SetRandom(rv_snakes);

    State current_init_st = i_state;
    float prev_heuristics[MAX_PLAYER_SNAKES*2] = {};

    State eval_state = current_init_st; //Init heuristic
    EvaluateMovesAdversarial(eval_state, pl_snakes, rv_snakes, TREE_DEPTH, ADV_R_WDW_SIZE);

    for (int rw_i=0; rw_i<ADV_R_WDW_STEPS; rw_i++)
    {
        int start_move = TREE_DEPTH + ADV_R_WDW_SIZE * rw_i / 2;
        int last_move = ADV_R_WDW_SIZE + start_move;

        for (int it=0; it<ADV_ST_ITR; it++)
        {
            int current_mut_chance = ADV_MAX_MUT_CHANCE + (ADV_MAX_MUT_CHANCE - ADV_MIN_MUT_CHANCE) * (ADV_ST_ITR-it) / ADV_ST_ITR;
            SnakeMutable own_candidate[MAX_PLAYER_SNAKES];
            SnakeMutable riv_candidate[MAX_PLAYER_SNAKES];
            memcpy(own_candidate, pl_snakes, sizeof(pl_snakes));
            memcpy(riv_candidate, rv_snakes, sizeof(rv_snakes));

            eval_state = current_init_st;

            if ((it&1)==0) //Check player
            {
                //Mutate
                for (int s=0; s<SNAKES_PER_PLAYER; s++)
                {
                    if (randMod(100) > current_mut_chance)
                        continue;
                    Mutate(own_candidate[s], current_init_st, s);
                }
            }
            else
            {
                //Mutate
                for (int s=0; s<SNAKES_PER_PLAYER; s++)
                {
                    if (randMod(100) > current_mut_chance)
                        continue;
                    Mutate(riv_candidate[s], current_init_st, s);
                }
            }
            //Can accept of other player if improved
            EvaluateMovesAdversarial(eval_state, own_candidate, riv_candidate, start_move, last_move);
            for (int s=0; s<SNAKES_PER_PLAYER; s++)
            {
                own_candidate[s].heuristic += prev_heuristics[s+player_diff];
                riv_candidate[s].heuristic += prev_heuristics[s+rival_diff];

                //Accept individually
                if (own_candidate[s].heuristic > pl_snakes[s].heuristic)
                    pl_snakes[s] = own_candidate[s];
                if (riv_candidate[s].heuristic > rv_snakes[s].heuristic)
                    rv_snakes[s] = riv_candidate[s];
            }
        }

        //Finish rolling window, advance moves
        for (int m=0; m<ADV_R_WDW_SIZE/2; m++)
        {
            for (int s=0; s<SNAKES_PER_PLAYER; s++)
            {
                if (current_init_st.IsSnakeAlive(s+player_diff))
                {
                    int p_item_i = pl_snakes[s].GetItemFromMoveTick(m);
                    SetMoveFromMutableItem(current_init_st, s+player_diff, p_item_i, pl_snakes[s]);
                }
                if (current_init_st.IsSnakeAlive(s+rival_diff))
                {
                    int r_item_i = rv_snakes[s].GetItemFromMoveTick(m);
                    SetMoveFromMutableItem(current_init_st, s+rival_diff, r_item_i, rv_snakes[s]);
                }
            }
            TurnInfo info = {};
            info.MAX_dispute = MAX_DISPUTE_VALUE;
            info.MIN_dispute = MIN_DISPUTE_VALUE;
            info.WEIGHT_loss = LOSSES_SCORE;
            info.WEIGHT_eat =  EAT_SCORE;
            info.WEIGHT_die =  DIE_SCORE;
            info.WEIGHT_block = BLOCK_SCORE;
            current_init_st.SimulateTurn<false>(info);
            
            float pl_new_h[MAX_PLAYER_SNAKES];
            float rv_new_h[MAX_PLAYER_SNAKES];
            AdversarialHeuristic(current_init_st, info, true, pl_new_h);
            AdversarialHeuristic(current_init_st, info, false, rv_new_h);

            //Add to lists
            for (int s=0; s<SNAKES_PER_PLAYER; s++)
            {
                //Already weighted (global/local heuristic)
                prev_heuristics[s+player_diff] += pl_new_h[s] * DECAY_LOOKUP[m+start_move];
                prev_heuristics[s+rival_diff] += rv_new_h[s] * DECAY_LOOKUP[m+start_move];
            }
            
            if (current_init_st.powers_left==0 || current_init_st.turn>=MAX_TURNS)
                return; //Don't check terminal, considers rival snakes
        }
        //Substract moves
        for (int s=0; s<SNAKES_PER_PLAYER; s++)
        {
            uint32_t pmargin = pl_snakes[s].get_margin(0);
            if (pmargin < ADV_R_WDW_SIZE/2)
            {
                //Init random with 1 move
                pl_snakes[s].set_random(0);
                pl_snakes[s].set_margin(0, 0);
            }
            else
                pl_snakes[s].set_margin(0, pmargin-ADV_R_WDW_SIZE/2);
            
            uint32_t rmargin = rv_snakes[s].get_margin(0);
            if (rmargin < ADV_R_WDW_SIZE/2)
            {
                //Init random with 1 move
                rv_snakes[s].set_random(0);
                rv_snakes[s].set_margin(0, 0);
            }
            else
                rv_snakes[s].set_margin(0, rmargin-ADV_R_WDW_SIZE/2);
        }
    }
    iterations+=ADV_ITERATIONS;
}


#pragma endregion

#pragma region smitsimax

//Nodes in fixed positions
struct Node
{
    float score; //Score diff, map control?
    int32_t visits;
};

inline int node_first_child(int index) { return (index+1)*4; }
inline int node_parent(int index) { return index/4-1; }

Node snake_trees[MAX_PLAYER_SNAKES*2][TREE_NODES];

//TODO filter walls manually
int UCBSelect(int last_orient, int first_child, Node (&tree)[TREE_NODES])
{
    int best_move = D_UP;
    float best_ucb = -FLT_MAX;

    int32_t p_visits = 0;
    for (int m=0; m<4; m++) p_visits += tree[first_child+m].visits;

    for (int m=0; m<4; m++)
    {
        if (invalid_move(last_orient, m))
            continue;
        
        if (tree[first_child+m].visits==0)
        {
            if ((best_ucb<FLT_MAX) || (randMod(2)==1))
            {
                best_move = m;
                best_ucb = FLT_MAX;
            }
            //Unvisited
            continue;
        }

        assert(p_visits<=TOTAL_LOOKUP);
        assert(p_visits>0);

        float sq_ln_p = SQRT_LN_LOOKUP[p_visits-1];
        float inv_sq_v = INV_SQRT_LOOKUP[tree[first_child+m].visits-1];

        float curr_ucb = tree[first_child+m].score + UCB_exp * sq_ln_p * inv_sq_v;

        if (curr_ucb > best_ucb)
        {
            best_ucb = curr_ucb;
            best_move = m;
        }
    }
    return best_move;
}

void AddResultToNodes(int child_node, float score, Node (&tree)[TREE_NODES])
{
    while (child_node>=0)
    {
        assert(child_node<TREE_NODES);
        int32_t t_visits = tree[child_node].visits;
        if (tree[child_node].visits==0)
            tree[child_node].score = score;
        else
            tree[child_node].score = tree[child_node].score*(1.0f-SM_RUNNING_AVG) + score*SM_RUNNING_AVG;
        tree[child_node].visits++;

        child_node = node_parent(child_node);
    }
}

void SmitsimaxRollout(const State &st, uint32_t &iterations)
{
    //Can go backwards
    int selected_nodes[MAX_PLAYER_SNAKES*2] = {};
    float prev_heuristics[MAX_PLAYER_SNAKES*2] = {};

    State eval_st = st;

    //Perform moves, compute heuristics
    for (int t=0; t<TREE_DEPTH; t++)
    {
        for (int s=0; s<MAX_PLAYER_SNAKES*2; s++)
        {
            int m = UCBSelect(eval_st.snakes[s].body.get_last_move(), selected_nodes[s], snake_trees[s]);
            eval_st.snakes[s].next_move = m;
            if (t<TREE_DEPTH-1) //Don't select last child
                selected_nodes[s] = node_first_child(selected_nodes[s] + m);
        }
        //Perform move
        TurnInfo info = {};
        info.MAX_dispute = MAX_DISPUTE_VALUE;
        info.MIN_dispute = MIN_DISPUTE_VALUE;
        info.WEIGHT_loss = LOSSES_SCORE;
        info.WEIGHT_eat =  EAT_SCORE;
        info.WEIGHT_die =  DIE_SCORE;
        info.WEIGHT_block = BLOCK_SCORE;
        
        eval_st.SimulateTurn<false>(info);
        float pl_new_h[MAX_PLAYER_SNAKES];
        float rv_new_h[MAX_PLAYER_SNAKES];
        AdversarialHeuristic(eval_st, info, true, pl_new_h);
        AdversarialHeuristic(eval_st, info, false, rv_new_h);

        for (int s=0; s<SNAKES_PER_PLAYER; s++)
        {
            //Already weighted (global/local heuristic)
            prev_heuristics[s+player_diff] += pl_new_h[s] * DECAY_LOOKUP[t];
            prev_heuristics[s+rival_diff]  += rv_new_h[s] * DECAY_LOOKUP[t];
        }

        if (eval_st.IsTerminal())
        {
            for (int s=0; s<MAX_PLAYER_SNAKES*2; s++)
                AddResultToNodes(selected_nodes[s], prev_heuristics[s], snake_trees[s]);
            return;
        }
    }

    //Rollout state (if not terminal)
    SnakeMutable pl_snakes[MAX_PLAYER_SNAKES];
    SnakeMutable rv_snakes[MAX_PLAYER_SNAKES];
    AdversarialRollout(eval_st, iterations, pl_snakes, rv_snakes);

    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        //Already weighted (global/local heuristic)
        prev_heuristics[s+player_diff] += pl_snakes[s].heuristic;
        prev_heuristics[s+rival_diff] +=  rv_snakes[s].heuristic;
    }

    //Add heuristic results to move matrix of each snake
    for (int s=0; s<MAX_PLAYER_SNAKES*2; s++)
    {
        AddResultToNodes(selected_nodes[s], prev_heuristics[s], snake_trees[s]);
    }

}

void UpdateTreeFromMove(Node (&tree)[TREE_NODES], int move)
{
    memcpy(&tree[0], &tree[4 + move * 4], sizeof(Node) * 4);
    memcpy(&tree[4], &tree[20 + move * 16],sizeof(Node) * 16);
    memset(&tree[20], 0, sizeof(Node) * 64);
}

#pragma endregion

#pragma region aux funcs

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

void ExecuteActions(State &state)
{
    string command_str;
    for (int s=0; s<SNAKES_PER_PLAYER; s++)
    {
        int snk_i = s + player_diff;

        if (!state.IsSnakeAlive(snk_i))
            continue;
        
        int best_m = 0;
        float best_h = -FLT_MAX;
        for (int m=0; m<4; m++)
        {
            if (invalid_move(state.snakes[snk_i].body.get_last_move(), m))
                continue;
            
            if (snake_trees[snk_i][m].score > best_h)
            {
                best_h = snake_trees[snk_i][m].score;
                best_m = m;
            }
        }
        //Pick highest move from tree root

        command_str += to_string(snk_i);
        command_str += " " + string(DNAME[best_m]);
        command_str += ";";
    }
    cout<<command_str<<endl;
}

void TurnExecution(State &state, uint64_t time_limit)
{
    uint32_t time_elapsed = 0;
    uint32_t iterations = 0;
    uint32_t rollouts = 0;

    while (time_elapsed < time_limit)
    {
        SmitsimaxRollout(state, iterations);
        time_elapsed = T_DURATION(turn_start, T_NOW);
        rollouts++;
    }    
    ostringstream oss;
    oss << fixed<<setprecision(3);
    oss << "[PDATA]["<<game_turn<<"] sm_iterations = "<<iterations<<endl;
    oss << "[PDATA]["<<game_turn<<"] sm_rollouts = "<<rollouts<<endl;
    oss << "[PDATA]["<<game_turn<<"] sm_time = "<<T_DURATION(turn_start, T_NOW)<<endl;
    oss << "[PDATA]["<<game_turn<<"] disputes = "<<dispute_insertions<<endl;
    oss << "[PDATA]["<<game_turn<<"] disp_ratio = "<<float(dispute_ratio)/powers_list.size()<<endl;
    cerr<<oss.str()<<endl;
    
    cerr<<"           | ";
    for (int m=0; m<4; m++)
        cerr<<DNAME[m]<<" | ";
    cerr<<endl;
    for (int s=0; s<SNAKES_PER_PLAYER*2; s++)
    {        
        cerr<<fixed<<setprecision(3)
            <<"SNK "<<s<<" h -> | ";
        for (int m=0; m<4; m++)
        {
            cerr<<snake_trees[s][m].score<<"/"<<snake_trees[s][m].visits<<" | ";
        }
        cerr<<endl;
    }

    ExecuteActions(state);
}

#pragma endregion

int main()
{
    State actual_state;

    { //Initialization
        ReadGrid(cin);
        ReadSnakeIds(cin);

        actual_state.ReadTurnInputs(cin, false);
        
        seed = time(NULL);
    }

    { //Optimize for dispute calculation
        uint64_t cache_snakes[GRID_SIZE];
        State single_state = actual_state;
        RemoveOpponentSnakes(single_state, true, cache_snakes);

        uint32_t iterations = 0;
        uint32_t time_elapsed = 0;
        while (time_elapsed < FIRST_TURN_DISP_MCS)
        {
            uint64_t alloc_time = min(DISP_ROLLOUT_MCS, FIRST_TURN_DISP_MCS-time_elapsed);
            DisputeCalculation(single_state, alloc_time, iterations);
            time_elapsed = T_DURATION(turn_start, T_NOW);
        }
        ostringstream oss;
        oss << fixed<<setprecision(3);
        oss << "[PDATA]["<<game_turn<<"] disp_iterations = "<<iterations<<endl;
        oss << "[PDATA]["<<game_turn<<"] disp_time = "<<T_DURATION(turn_start, T_NOW)<<endl;
        cerr<<oss.str()<<endl;
        ToggleRemovedSnakes(cache_snakes);
    }

    TurnExecution(actual_state, FIRST_TURN_MCS);

    while (1)
    {
        { //Init next turn
            game_turn++;
            actual_state.ReadTurnInputs(cin);
            actual_state.turn = game_turn;
            if (TREE_REUSE)
            {
                for (int s=0; s<MAX_PLAYER_SNAKES*2; s++)
                    UpdateTreeFromMove(snake_trees[s], actual_state.snakes[s].body.get_last_move());
            }
            else
            {
                //Clear all if no reuse
                memset(snake_trees, 0, sizeof(snake_trees));
            }
        }
        
        TurnExecution(actual_state, LIMIT_TURN_MCS);
    }
}
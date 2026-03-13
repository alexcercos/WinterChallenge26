#pragma once
#include <bits/stdc++.h>

using namespace std;

constexpr int MAX_PLAYER_SNAKES = 4;
constexpr int MAX_WIDTH = 45; //Can go out of bounds though
constexpr int MAX_HEIGHT = 30;
constexpr int MAX_TURNS = 200;

constexpr int X_DISP = 10; //Displace in mask lookup position
constexpr int GRID_COLS = MAX_WIDTH + X_DISP*2;

int WIDTH;
int HEIGHT;
int SNAKES_PER_PLAYER;
int own_snakebots_id[MAX_PLAYER_SNAKES]; //To store player snake ids

//Grid, ignore too high in cells or out of bounds greater than X_DISP
//Constant for all game, in cols for fall computations
uint32_t grid_columns[GRID_COLS];

constexpr int D_UP = 0;
constexpr int D_DOWN = 1;
constexpr int D_LEFT = 2;
constexpr int D_RIGHT = 3;

constexpr int DX[] = {0, 0, -1, 1};
constexpr int DY[] = {-1, 1, 0, 0};
constexpr string DNAME[] = {"UP","DOWN","LEFT","RIGHT"};

void ReadGrid()
{
    int my_id;
    cin >> my_id >> WIDTH >> HEIGHT; cin.ignore();

    for (int i = 0; i < HEIGHT; i++)
    {
        string row;
        getline(cin, row);

        for (int j = 0; j < WIDTH; j++)
        {
            if (row[j] == '#')
                grid_columns[X_DISP + j] |= (1U << i);
        }
    }
}

void ReadSnakeIds()
{
    cin >> SNAKES_PER_PLAYER; cin.ignore();

    for (int i = 0; i < SNAKES_PER_PLAYER; i++)
    {
        cin >> own_snakebots_id[i]; cin.ignore();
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
    int16_t min_w, max_w; //Bounds (for bitmask calculation)
    deque<uint32_t> masks; //Deque to remove left or right (if 0)
    //Snake body, could be empty
    deque<pair<int16_t,int16_t>> body;
};

struct State
{
    uint32_t power_bitmask[GRID_COLS];
    int16_t powers_left;

    int16_t turn;
    int16_t snakes_per_player;
    
    int16_t score, rival_score;
    int16_t losses, rival_losses;
    
    Snake snakes[MAX_PLAYER_SNAKES*2];

    void SimulateTurn();
    void ReadTurnInputs();
    uint32_t HashState(); //For next turn identification (or simulation errors?)
};

void State::SimulateTurn()
{
    turn++;
    //Moves SHOULD be set on snakes directions

    //TODO

    //Do moves
    //-Add next head

    //Do eats
    //-Preserve or remove tail
    //-Update power masks

    //Do beheadings
    //-Preserve or remove heads
    //-Check snakes <3 parts

    //Do falls
    //-Update in order
}

void State::ReadTurnInputs()
{
    memset(power_bitmask, 0, sizeof(power_bitmask));

    cin >> powers_left; cin.ignore();
    
    for (int i = 0; i < powers_left; i++)
    {
        int x, y;
        cin >> x >> y; cin.ignore();
        power_bitmask[X_DISP + x] |= (1U << y);
    }
    int snakebot_count;
    cin >> snakebot_count; cin.ignore();
    
    //Clear snakes before reading turn
    for (int i = 0; i < MAX_PLAYER_SNAKES*2; i++)
    {
        snakes[i].body.clear();
        snakes[i].masks.clear();
        snakes[i].min_w = GRID_COLS;
        snakes[i].max_w = -1;
    }

    for (int i = 0; i < snakebot_count; i++)
    {
        int s_i;
        string body;
        cin >> s_i >> body; cin.ignore();

        vector<pair<int16_t,int16_t>> parts;
        stringstream ss(body);
        string segment;

        int16_t min_w = -1;
        int16_t max_w = GRID_COLS;

        // Split
        while (getline(ss, segment, ':'))
        {
            int x, y;
            sscanf(segment.c_str(), "%d,%d", &x, &y);
            parts.emplace_back(X_DISP + x, y);
            min_w = (min_w > X_DISP+x) ? X_DISP + x : min_w;
            max_w = (max_w < X_DISP+x) ? X_DISP + x : max_w;
        }
        snakes[s_i].min_w = min_w;
        snakes[s_i].max_w = max_w;

        //Initialize masks
        for (int c=min_w; c<=max_w; c++)
        {
            snakes[s_i].masks.push_back(0U);
        }

        // Insert in reverse (tail first)
        for (int j = parts.size() - 1; j >= 0; j--)
        {
            auto [x,y] = parts[j];
            snakes[s_i].body.push_back(parts[j]);
            //Displaced 1 already to search support
            snakes[s_i].masks[x-min_w] |= (1U << (y+1)); 
        }
    }
}

uint32_t State::HashState()
{
    const uint32_t FNV_PRIME = 0x01000193;
    uint32_t hash = 0x811C9DC5;
    
    // Power masks
    for (int x=X_DISP; x<X_DISP+WIDTH; x++)
    {
        hash ^= power_bitmask[x];
        hash *= FNV_PRIME;
    }

    //Snakes
    for (int i=0; i<SNAKES_PER_PLAYER*2; i++)
    {
        hash ^= uint32_t(i); //Snake ID (in case of empty)
        hash *= FNV_PRIME;
        
        //Add all snake parts in order
        for (auto &[x, y] : snakes[i].body)
        {
            hash ^= uint32_t(x);
            hash *= FNV_PRIME;
            hash ^= uint32_t(y);
            hash *= FNV_PRIME;
        }
    }
}

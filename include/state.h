#pragma once
#include <bits/stdc++.h>

using namespace std;

constexpr int MAX_PLAYER_SNAKES = 4;
constexpr int MAX_WIDTH = 45; //Can go out of bounds though
constexpr int MAX_HEIGHT = 30;
constexpr int MAX_TURNS = 200;

int own_snakebots_id[MAX_PLAYER_SNAKES]; //To store player snake ids
//TODO fixed cells bitmask? by height? (32)

struct State
{
    queue<pair<int16_t,int16_t>> snake_bodies[MAX_PLAYER_SNAKES*2];
    int16_t turn;
    int16_t snakes_per_player;

    //Power sources
};
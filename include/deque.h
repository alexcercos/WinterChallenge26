#pragma once
#include <bits/stdc++.h>

using namespace std;

//TODO review, adapt, insert in state file?

struct SnakeDeque
{
    static constexpr int MAX_LEN = 128;

    uint64_t moves[4] = {};   // 256 bits (2 bits per move)
    
    uint16_t start = 0;       // index of tail move
    uint16_t size  = 0;       // number of moves stored

    int16_t tail_x, tail_y;
    int16_t head_x, head_y;

    uint64_t (*mask); // pointer to Snake mask array

    void Init(int16_t x, int16_t y, uint64_t (&mask_arr)[GRID_COLS]);
    void PushHead(uint8_t dir);
    void PopHead();
    void PopTail();
};

inline uint16_t wrap128(uint16_t v)
{
    return v & 127;
}

inline uint16_t bit_index(uint16_t i)
{
    return i * 2;
}

inline void set_move(uint64_t m[4], uint16_t idx, uint8_t dir)
{
    uint16_t b = idx * 2;
    uint16_t w = b >> 6;
    uint16_t o = b & 63;

    m[w] &= ~(3ULL << o);
    m[w] |= (uint64_t(dir) << o);
}

inline uint8_t get_move(uint64_t m[4], uint16_t idx)
{
    uint16_t b = idx * 2;
    uint16_t w = b >> 6;
    uint16_t o = b & 63;

    return (m[w] >> o) & 3ULL;
}

void SnakeDeque::Init(int16_t x, int16_t y, uint64_t (&mask_arr)[GRID_COLS])
{
    start = 0;
    size = 0;

    tail_x = head_x = x;
    tail_y = head_y = y;

    mask = mask_arr;
    (*mask)[x] ^= (1ULL << y);
}

void SnakeDeque::PushHead(uint8_t dir)
{
    uint16_t idx = wrap128(start + size);

    set_move(moves, idx, dir);
    size++;

    head_x += DX[dir];
    head_y += DY[dir];

    (*mask)[head_x] ^= (1ULL << head_y);
}

void SnakeDeque::PopTail()
{
    if(size == 0) return;

    uint8_t dir = get_move(moves, start);

    (*mask)[tail_x] ^= (1ULL << tail_y);

    tail_x += DX[dir];
    tail_y += DY[dir];

    start = wrap128(start + 1);
    size--;
}

void SnakeDeque::PopHead()
{
    if(size == 0) return;

    (*mask)[head_x] ^= (1ULL << head_y);

    uint16_t idx = wrap128(start + size - 1);
    uint8_t dir = get_move(moves, idx);

    head_x -= DX[dir];
    head_y -= DY[dir];

    size--;
}
#pragma once
#include <bits/stdc++.h>

using namespace std;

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
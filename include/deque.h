#pragma once
#include <bits/stdc++.h>

using namespace std;

#include "constants.h"

inline uint16_t wrap128(uint16_t v)
{
    return v & 127;
}

struct SnakeDeque
{
    int16_t head_x, head_y;
    int16_t tail_x, tail_y;

    uint64_t moves[4]; // 128 moves * 2 bits = 256 bits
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

    void push_front(int16_t x, int16_t y)
    {
        assert(x>=0 && x<GRID_SIZE);
        assert(y>=0 && y<GRID_SIZE);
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

    void push_back(int16_t x, int16_t y)
    {
        assert(x>=0 && x<GRID_SIZE);
        assert(y>=0 && y<GRID_SIZE);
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

    void pop_front()
    {
        if (size <= 1)
        {
            size=0;
            return;
        }
        uint64_t m = get_move(wrap128(tail_idx + size + 126));
        head_x = head_x-DX[m];
        head_y = head_y-DY[m];
        assert(head_x>=0 && head_x<GRID_SIZE);
        assert(head_y>=0 && head_y<GRID_SIZE);
        size--;
    }

    void pop_back()
    {
        if (size <= 1)
        {
            size=0;
            return;
        }
        uint64_t m = get_move(tail_idx);
        tail_x = tail_x+DX[m];
        tail_y = tail_y+DY[m];
        assert(tail_x>=0 && tail_x<GRID_SIZE);
        assert(tail_y>=0 && tail_y<GRID_SIZE);
        tail_idx = wrap128(tail_idx + 1);
        size--;
    }

    void apply_fall(int fall)
    {
        if (fall == 0 || size == 0) return;
        head_y += fall;
        tail_y += fall;
        assert(tail_x<GRID_SIZE);
        assert(head_y<GRID_SIZE);
    }

    inline uint64_t get_last_move() const
    {
        return get_move(wrap128(tail_idx + size + 126));
    }
};
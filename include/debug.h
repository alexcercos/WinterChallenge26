#pragma once
#include <bits/stdc++.h>

using namespace std;

#include "constants.h"

void PrintSetBits(const uint64_t mask[GRID_COLS], const string& label) 
{
    cerr << "--- Bitmask [" << label << "] ---" << endl;
    bool found = false;
    for (int x = 0; x < GRID_COLS; x++) 
    {
        if (mask[x] == 0) continue;
        
        for (int y = 0; y < 64; y++) 
        {
            if ((mask[x] >> y) & 1U) 
            {
                cerr << "(" << x-X_DISP << "," << y-Y_DISP << ") ";
                found = true;
            }
        }
    }
    if (!found) cerr << "EMPTY";
    cerr << endl;
}
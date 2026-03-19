#pragma once
#include <bits/stdc++.h>

using namespace std;

#include "constants.h"

void PrintSetBitsIndexes(const uint64_t mask[GRID_COLS], const string& label) 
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

void PrintSetBits(const uint64_t mask[GRID_COLS], const string& label) 
{
    int minX = GRID_COLS, maxX = -1;
    int minY = 64, maxY = -1;
    bool found = false;

    // 1. Find the bounds of set bits
    for (int x = 0; x < GRID_COLS; x++) {
        if (mask[x] == 0) continue;
        for (int y = 0; y < 64; y++) {
            if ((mask[x] >> y) & 1ULL) {
                if (x < minX) minX = x;
                if (x > maxX) maxX = x;
                if (y < minY) minY = y;
                if (y > maxY) maxY = y;
                found = true;
            }
        }
    }

    cerr << "--- Bitmask [" << label << "] ---" << endl;
    if (!found) {
        cerr << "EMPTY MASK" << endl;
        return;
    }

    // 2. Print metadata (adjusted by displacement)
    cerr << "Bounds: X[" << minX - X_DISP << " to " << maxX - X_DISP 
         << "], Y[" << minY - Y_DISP << " to " << maxY - Y_DISP << "]" << endl;

    // 3. Print the ASCII Grid
    // We iterate Y from Max to Min so the top of the terminal is the "top" of the map
    for (int y = minY; y <= maxY; y++) {
        // Line header for Y coordinate
        string row = (y - Y_DISP < 10 && y - Y_DISP >= 0 ? " " : "") + to_string(y - Y_DISP) + "| ";
        
        for (int x = minX; x <= maxX; x++) {
            if ((mask[x] >> y) & 1ULL) {
                row += "#";
            } else {
                row += "_";
            }
        }
        cerr << row << endl;
    }

    // 4. Print X-axis legend
    string footer = "   +";
    for (int x = minX; x <= maxX; x++) footer += "-";
    cerr << footer << endl << "    ";
    for (int x = minX; x <= maxX; x++) {
        // Print last digit of X for scale
        cerr << abs(x - X_DISP) % 10;
    }
    cerr << endl << "---------------------------" << endl;
}
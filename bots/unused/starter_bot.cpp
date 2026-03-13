#pragma GCC optimize("Ofast","unroll-all-loops","omit-frame-pointer","inline","unsafe-math-optimizations")
#pragma GCC option("arch=native","tune=native","no-zero-upper") //Enable AVX
#pragma GCC target("avx2")
#include <x86intrin.h> //AVX/SSE Extensions
#include <bits/stdc++.h> //All main STD libraries

using namespace std;

void InitialInput()
{
    int my_id, width, height;
    cin >> my_id >> width >> height; cin.ignore();
    
    for (int i = 0; i < height; i++)
    {
        string row;
        getline(cin, row);
    }
    int snakebots_per_player;
    cin >> snakebots_per_player; cin.ignore();

    for (int i = 0; i < snakebots_per_player; i++)
    {
        int my_snakebot_id;
        cin >> my_snakebot_id; cin.ignore();
    }
    
    for (int i = 0; i < snakebots_per_player; i++)
    {
        int opp_snakebot_id;
        cin >> opp_snakebot_id; cin.ignore();
    }

    //TODO store information
}

void TurnInput()
{
    int power_source_count;
    cin >> power_source_count; cin.ignore();
    
    for (int i = 0; i < power_source_count; i++)
    {
        int x, y;
        cin >> x >> y; cin.ignore();
    }
    int snakebot_count;
    cin >> snakebot_count; cin.ignore();
    
    for (int i = 0; i < snakebot_count; i++)
    {
        int snakebot_id;
        string body;
        cin >> snakebot_id >> body; cin.ignore();
    }

    //TODO store/update information
}

int main()
{
    InitialInput();
    TurnInput();

    //TODO first turn here, 1s limit

    cout << "WAIT" << endl; //TODO change this

    // game loop
    while (1) 
    {
        TurnInput();

        //TODO next turns, 50ms limit

        cout << "WAIT" << endl; //TODO change this
    }
}
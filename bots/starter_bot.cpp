#pragma GCC optimize("Ofast","unroll-all-loops","omit-frame-pointer","inline","unsafe-math-optimizations")
#pragma GCC option("arch=native","tune=native","no-zero-upper") //Enable AVX
#pragma GCC target("avx2")
#include <x86intrin.h> //AVX/SSE Extensions
#include <bits/stdc++.h> //All main STD libraries

using namespace std;

int main()
{
    int my_id, width, height;
    cin >> my_id >> width >> height; cin.ignore();
    cerr<<"ID: "<<my_id<<" W="<<width<<" H="<<height<<endl;
    for (int i = 0; i < height; i++)
    {
        string row;
        getline(cin, row);
        cerr<<row<<endl;
    }
    int snakebots_per_player;
    cin >> snakebots_per_player; cin.ignore();
    cerr<<endl<<"Snakes: "<<snakebots_per_player<<endl;
    cerr<<"Mine [ ";
    for (int i = 0; i < snakebots_per_player; i++)
    {
        int my_snakebot_id;
        cin >> my_snakebot_id; cin.ignore();
        cerr<<my_snakebot_id<<", ";
    }
    cerr<<"]"<<endl<<"Opponent [ ";
    for (int i = 0; i < snakebots_per_player; i++)
    {
        int opp_snakebot_id;
        cin >> opp_snakebot_id; cin.ignore();
        cerr<<opp_snakebot_id<<", ";
    }
    cerr<<"]"<<endl;

    // game loop
    while (1) 
    {
        int power_source_count;
        cin >> power_source_count; cin.ignore();
        cerr<<"Pow: "<<power_source_count<<endl;
        for (int i = 0; i < power_source_count; i++)
        {
            int x;
            int y;
            cin >> x >> y; cin.ignore();
            cerr<<"   ("<<x<<", "<<y<<")"<<endl;
        }
        int snakebot_count;
        cin >> snakebot_count; cin.ignore();
        cerr<<"Snakes: "<<snakebot_count<<endl;
        for (int i = 0; i < snakebot_count; i++)
        {
            int snakebot_id;
            string body;
            cin >> snakebot_id >> body; cin.ignore();
            cerr<<snakebot_id<<": "<<body<<endl;
        }

        // Write an action using cout. DON'T FORGET THE "<< endl"
        // To debug: cerr << "Debug messages..." << endl;

        cout << "WAIT" << endl;
    }
}
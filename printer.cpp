#include <iostream>
#include <string>
#include <vector>
#include <algorithm>

using namespace std;

/**
 * Auto-generated code below aims at helping you parse
 * the standard input according to the problem statement.
 **/

int main()
{
    int my_id;
    cin >> my_id; cin.ignore();
    int width;
    cin >> width; cin.ignore();
    int height;
    cin >> height; cin.ignore();

    cerr<<my_id<<" "<<width<<" "<<height<<endl;

    for (int i = 0; i < height; i++) {
        string row;
        getline(cin, row);
        cerr<<row<<endl;
    }
    int snakebots_per_player;
    cin >> snakebots_per_player; cin.ignore();
    cerr<<snakebots_per_player<<endl;

    for (int i = 0; i < snakebots_per_player; i++) {
        int my_snakebot_id;
        cin >> my_snakebot_id; cin.ignore();
        cerr<<my_snakebot_id<<endl;
    }
    for (int i = 0; i < snakebots_per_player; i++) {
        int opp_snakebot_id;
        cin >> opp_snakebot_id; cin.ignore();
        cerr<<opp_snakebot_id<<endl;
    }

    // game loop
    while (1) {
        int power_source_count;
        cin >> power_source_count; cin.ignore();
        cerr<<power_source_count<<endl;

        for (int i = 0; i < power_source_count; i++) {
            int x;
            int y;
            cin >> x >> y; cin.ignore();
            cerr<<x<<" "<<y<<endl;
        }
        int snakebot_count;
        cin >> snakebot_count; cin.ignore();
        cerr<<snakebot_count<<endl;
        for (int i = 0; i < snakebot_count; i++) {
            int snakebot_id;
            string body;
            cin >> snakebot_id >> body; cin.ignore();
            cerr<<snakebot_id<<" "<<body<<endl;
        }

        // Write an action using cout. DON'T FORGET THE "<< endl"
        // To debug: cerr << "Debug messages..." << endl;

        cout << "WAIT" << endl;
        break; //Interrupt
    }
}
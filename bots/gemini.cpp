#pragma GCC optimize("Ofast","unroll-all-loops","omit-frame-pointer","inline","unsafe-math-optimizations")
#pragma GCC option("arch=native","tune=native","no-zero-upper") //Enable AVX
#pragma GCC target("avx2")
#include <x86intrin.h> //AVX/SSE Extensions
#include <bits/stdc++.h> //All main STD libraries

using namespace std;

struct Point {
    int x, y;
    bool operator==(const Point& o) const { return x == o.x && y == o.y; }
    bool operator!=(const Point& o) const { return x != o.x || y != o.y; }
};

struct Snakebot {
    int id;
    vector<Point> body;
};

int my_id, width, height;
vector<string> base_grid;
vector<int> my_snakebots;
vector<int> opp_snakebots;

vector<Point> power_sources;
map<int, Snakebot> snakes;
map<int, Snakebot> prev_snakes; // For prediction tracking

int dx[] = {0, 0, -1, 1};
int dy[] = {-1, 1, 0, 0};
string dir_names[] = {"UP", "DOWN", "LEFT", "RIGHT"};

vector<Point> parseBody(const string& s) {
    vector<Point> res;
    stringstream ss(s);
    string token;
    while (getline(ss, token, ':')) {
        int comma = token.find(',');
        int x = stoi(token.substr(0, comma));
        int y = stoi(token.substr(comma + 1));
        res.push_back({x, y});
    }
    return res;
}

void InitialInput() {
    cin >> my_id >> width >> height; cin.ignore();
    
    for (int i = 0; i < height; i++) {
        string row;
        getline(cin, row);
        base_grid.push_back(row);
    }
    int snakebots_per_player;
    cin >> snakebots_per_player; cin.ignore();

    for (int i = 0; i < snakebots_per_player; i++) {
        int s_id;
        cin >> s_id; cin.ignore();
        my_snakebots.push_back(s_id);
    }
    
    for (int i = 0; i < snakebots_per_player; i++) {
        int s_id;
        cin >> s_id; cin.ignore();
        opp_snakebots.push_back(s_id);
    }
}

void TurnInput() {
    prev_snakes = snakes;
    snakes.clear();
    power_sources.clear();

    int power_source_count;
    cin >> power_source_count; cin.ignore();
    
    for (int i = 0; i < power_source_count; i++) {
        int x, y;
        cin >> x >> y; cin.ignore();
        power_sources.push_back({x, y});
    }
    
    int snakebot_count;
    cin >> snakebot_count; cin.ignore();
    
    for (int i = 0; i < snakebot_count; i++) {
        int snakebot_id;
        string body_str;
        cin >> snakebot_id >> body_str; cin.ignore();
        
        Snakebot bot;
        bot.id = snakebot_id;
        bot.body = parseBody(body_str);
        snakes[snakebot_id] = bot;
    }

    // Prediction error logging
    for (int id : my_snakebots) {
        if (prev_snakes.count(id) && snakes.count(id) == 0) {
            cerr << "[Prediction] Snakebot " << id << " died unexpectedly!" << endl;
        }
    }
}

bool isSolid(int x, int y) {
    if (x < 0 || x >= width || y < 0 || y >= height) return true; // Treat out of bounds as solid to stay alive
    if (base_grid[y][x] == '#') return true;
    for (auto const& [id, bot] : snakes) {
        for (const auto& pt : bot.body) {
            if (pt.x == x && pt.y == y) return true;
        }
    }
    return false;
}

string GetBestMove(int id, Point head) {
    // Queue stores: {current_x, current_y, first_move_direction}
    queue<tuple<int, int, int>> q;
    vector<vector<bool>> visited(height, vector<bool>(width, false));
    
    visited[head.y][head.x] = true;
    
    for (int i = 0; i < 4; i++) {
        int nx = head.x + dx[i];
        int ny = head.y + dy[i];
        if (!isSolid(nx, ny)) {
            q.push({nx, ny, i});
            visited[ny][nx] = true;
        }
    }
    
    int best_dir = -1;
    bool found = false;
    
    while (!q.empty() && !found) {
        auto [cx, cy, first_dir] = q.front();
        q.pop();
        
        // Check if current cell has a power source
        for (const auto& ps : power_sources) {
            if (ps.x == cx && ps.y == cy) {
                best_dir = first_dir;
                found = true;
                break;
            }
        }
        if (found) break;
        
        // Expand
        for (int i = 0; i < 4; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];
            if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                if (!visited[ny][nx] && !isSolid(nx, ny)) {
                    visited[ny][nx] = true;
                    q.push({nx, ny, first_dir});
                }
            }
        }
    }
    
    if (best_dir != -1) {
        return dir_names[best_dir];
    }
    
    // Fallback: Pick any safe move to survive
    for (int i = 0; i < 4; i++) {
        int nx = head.x + dx[i];
        int ny = head.y + dy[i];
        if (!isSolid(nx, ny)) {
            return dir_names[i];
        }
    }
    
    return "UP"; // Inevitable collision
}

string ExecuteTurn() {
    string actions = "";
    bool first_action = true;
    
    for (int id : my_snakebots) {
        if (snakes.find(id) == snakes.end()) continue; // Dead snake
        
        Point head = snakes[id].body[0];
        string move = GetBestMove(id, head);
        
        if (!first_action) actions += ";";
        actions += to_string(id) + " " + move;
        first_action = false;
    }
    
    return actions.empty() ? "WAIT" : actions;
}

int main() {
    InitialInput();
    TurnInput();

    // First turn
    cout << ExecuteTurn() << endl;

    // Game loop
    while (1) {
        TurnInput();
        
        // Next turns
        cout << ExecuteTurn() << endl;
    }
    return 0;
}
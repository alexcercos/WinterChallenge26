#pragma GCC optimize("Ofast","unroll-all-loops","omit-frame-pointer","inline","unsafe-math-optimizations")
#pragma GCC option("arch=native","tune=native","no-zero-upper")
#pragma GCC target("avx2")
#include <x86intrin.h>
#include <bits/stdc++.h>
using namespace std;

// ── Direction helpers ──────────────────────────────────────────────────────────
const int DX[] = {0, 0, -1, 1};
const int DY[] = {-1, 1, 0, 0};
const string DNAME[] = {"UP","DOWN","LEFT","RIGHT"};
const int INF = 1e9;

// ── Global state ───────────────────────────────────────────────────────────────
int W, H, MY_ID;
set<pair<int,int>> PLATFORMS; // precomputed once from grid

struct Bot {
    int id = 0;
    vector<pair<int,int>> body; // body[0] = head
    int last_dir = 0;           // last commanded direction
};

map<int, Bot> bots;
vector<int> my_ids, opp_ids;
vector<pair<int,int>> psources;
map<int, pair<int,int>> pred_heads; // prediction for next turn check

bool inB(int x, int y) { return x >= 0 && x < W && y >= 0 && y < H; }

// ── Input ──────────────────────────────────────────────────────────────────────

void InitInput() {
    cin >> MY_ID >> W >> H; cin.ignore();
    for (int y = 0; y < H; y++) {
        string row; getline(cin, row);
        for (int x = 0; x < W; x++)
            if (row[x] == '#') PLATFORMS.insert({x, y});
    }
    int spp; cin >> spp; cin.ignore();
    my_ids.resize(spp); opp_ids.resize(spp);
    for (int i = 0; i < spp; i++) { cin >> my_ids[i];  cin.ignore(); bots[my_ids[i]].id  = my_ids[i]; }
    for (int i = 0; i < spp; i++) { cin >> opp_ids[i]; cin.ignore(); bots[opp_ids[i]].id = opp_ids[i]; }
}

void ReadTurn() {
    psources.clear();
    int psc; cin >> psc; cin.ignore();
    for (int i = 0; i < psc; i++) {
        int x, y; cin >> x >> y; cin.ignore();
        psources.push_back({x, y});
    }

    int bc; cin >> bc; cin.ignore();
    set<int> alive;
    for (int i = 0; i < bc; i++) {
        int bid; string bs; cin >> bid >> bs; cin.ignore();
        alive.insert(bid);
        bots[bid].body.clear();
        stringstream ss(bs); string tok;
        while (getline(ss, tok, ':')) {
            int c = tok.find(',');
            bots[bid].body.push_back({stoi(tok.substr(0, c)), stoi(tok.substr(c+1))});
        }
    }
    for (auto it = bots.begin(); it != bots.end();) {
        if (!alive.count(it->first)) it = bots.erase(it); else ++it;
    }

    // ── Prediction error check ─────────────────────────────────────────────────
    for (auto& [id, exp] : pred_heads) {
        if (!bots.count(id)) {
            cerr << "[PRED ERR] Bot " << id << " expected alive but was removed\n";
        } else {
            auto& act = bots[id].body[0];
            if (act != exp)
                cerr << "[PRED ERR] Bot " << id
                     << " expected head (" << exp.first << "," << exp.second << ")"
                     << " got (" << act.first << "," << act.second << ")\n";
        }
    }
    pred_heads.clear();
}

// ── Obstacle sets ──────────────────────────────────────────────────────────────

struct Obs {
    set<pair<int,int>> block; // destroys head on collision
    set<pair<int,int>> gsup;  // provides gravity support
};

Obs buildObs(int bot_id) {
    Obs o;
    o.block = PLATFORMS;
    o.gsup  = PLATFORMS;

    for (auto& [id, bot] : bots) {
        bool is_self = (id == bot_id);
        int sz = (int)bot.body.size();
        for (int i = 0; i < sz; i++) {
            auto& p = bot.body[i];
            bool is_own_head = (is_self && i == 0);
            bool is_own_tail = (is_self && i == sz-1);
            if (is_own_head) continue;          // own head = our current pos, skip
            if (is_own_tail) { o.gsup.insert(p); continue; } // tail moves away; gravity only
            o.block.insert(p);
            o.gsup.insert(p);
        }
    }
    for (auto& p : psources) o.gsup.insert(p); // PS is solid for gravity, not movement
    return o;
}

// ── Gravity helper ─────────────────────────────────────────────────────────────

// Drop position (x,y) downward until something is directly below it.
// Returns settled y, or -1 if falls out of bounds.
int dropY(int x, int y, const set<pair<int,int>>& gsup) {
    while (y + 1 < H && !gsup.count({x, y+1})) y++;
    return (y < H) ? y : -1;
}

// ── BFS with gravity ───────────────────────────────────────────────────────────

// Returns {bfs_distance, first_direction} from bot's head to `target`.
// {INF, -1} if unreachable.
pair<int,int> bfsFull(int bot_id, pair<int,int> target) {
    if (!bots.count(bot_id)) return {INF, -1};
    const Bot& bot = bots.at(bot_id);
    if (bot.body.empty()) return {INF, -1};

    auto [hx, hy] = bot.body[0];
    if (hx == target.first && hy == target.second) return {0, bot.last_dir};

    Obs obs = buildObs(bot_id);
    const auto& block = obs.block;
    const auto& gsup  = obs.gsup;

    // State: (x, y) after gravity settling → {dist, first_dir}
    unordered_map<int, pair<int,int>> vis;
    auto enc = [&](int x, int y) { return y * W + x; };

    struct Item { int x, y, d, fd; };
    queue<Item> q;

    // ── Seed first moves ───────────────────────────────────────────────────────
    for (int dir = 0; dir < 4; dir++) {
        int nx = hx + DX[dir], ny = hy + DY[dir];
        if (!inB(nx, ny)) continue;
        if (block.count({nx, ny})) continue;

        bool is_tgt = (nx == target.first && ny == target.second);
        int gy = ny;
        if (!is_tgt) { gy = dropY(nx, ny, gsup); if (gy < 0) continue; }
        if (nx == target.first && gy == target.second) return {1, dir};

        int e = enc(nx, gy);
        if (!vis.count(e)) { vis[e] = {1, dir}; q.push({nx, gy, 1, dir}); }
    }

    // ── BFS loop ───────────────────────────────────────────────────────────────
    while (!q.empty()) {
        auto [cx, cy, d, fd] = q.front(); q.pop();
        if (cx == target.first && cy == target.second) return {d, fd};
        if (d > W + H) continue; // depth cap to ensure 50ms

        for (int dir = 0; dir < 4; dir++) {
            int nx = cx + DX[dir], ny = cy + DY[dir];
            if (!inB(nx, ny)) continue;
            if (block.count({nx, ny})) continue;

            bool is_tgt = (nx == target.first && ny == target.second);
            int gy = ny;
            if (!is_tgt) { gy = dropY(nx, ny, gsup); if (gy < 0) continue; }
            if (nx == target.first && gy == target.second) return {d+1, fd};

            int e = enc(nx, gy);
            if (!vis.count(e)) { vis[e] = {d+1, fd}; q.push({nx, gy, d+1, fd}); }
        }
    }
    return {INF, -1};
}

// ── Turn output ────────────────────────────────────────────────────────────────

string computeOutput() {
    if (psources.empty()) return "WAIT";

    // ── Precompute BFS for all (my_bot × PS) pairs ─────────────────────────────
    // cache[bot_id][ps] = {dist, first_dir}
    map<int, map<pair<int,int>, pair<int,int>>> cache;
    for (int id : my_ids) {
        if (!bots.count(id)) continue;
        for (auto& ps : psources)
            cache[id][ps] = bfsFull(id, ps);
    }

    // ── Greedy PS assignment ───────────────────────────────────────────────────
    // Each bot claims the PS it can reach soonest; each PS claimed at most once.
    map<int, pair<int,int>> assignments;
    set<pair<int,int>> claimed;

    vector<tuple<int,int,pair<int,int>>> items; // {dist, bot_id, ps}
    for (int id : my_ids) {
        if (!bots.count(id)) continue;
        for (auto& ps : psources)
            items.push_back({cache[id][ps].first, id, ps});
    }
    sort(items.begin(), items.end());

    for (auto& [d, id, ps] : items) {
        if (d >= INF) break;
        if (assignments.count(id) || claimed.count(ps)) continue;
        assignments[id] = ps;
        claimed.insert(ps);
        cerr << "[ASSIGN] Bot " << id << " -> PS (" << ps.first << "," << ps.second
             << ") dist=" << d << "\n";
    }

    // ── Fallback for bots that got no assignment ───────────────────────────────
    for (int id : my_ids) {
        if (!bots.count(id) || assignments.count(id)) continue;
        int best_d = INF; pair<int,int> best_ps = psources[0];
        for (auto& ps : psources) {
            int d = cache.count(id) ? cache[id][ps].first : INF;
            if (d < best_d) { best_d = d; best_ps = ps; }
        }
        assignments[id] = best_ps;
        cerr << "[ASSIGN FALLBACK] Bot " << id << " -> PS (" << best_ps.first << "," << best_ps.second << ")\n";
    }

    // ── Generate command string ────────────────────────────────────────────────
    string out;
    int mark_cnt = 0;

    for (int id : my_ids) {
        if (!bots.count(id)) continue;

        int dir = -1;
        if (assignments.count(id)) {
            auto& ps = assignments[id];
            if (cache.count(id) && cache[id].count(ps))
                dir = cache[id][ps].second;
        }

        // Fallback: any direction that doesn't immediately collide
        if (dir < 0) {
            Obs obs = buildObs(id);
            auto [hx, hy] = bots[id].body[0];
            for (int d = 0; d < 4; d++) {
                int nx = hx + DX[d], ny = hy + DY[d];
                if (inB(nx, ny) && !obs.block.count({nx, ny})) { dir = d; break; }
            }
        }
        if (dir < 0) dir = bots[id].last_dir; // maintain last direction as last resort
        bots[id].last_dir = dir;

        // Store simplified prediction for next-turn validation (no gravity applied)
        auto [hx, hy] = bots[id].body[0];
        pred_heads[id] = {hx + DX[dir], hy + DY[dir]};

        string cmd = to_string(id) + " " + DNAME[dir];
        cerr << "  -> " << cmd;
        if (assignments.count(id)) {
            auto& ps = assignments[id];
            cerr << "  (target " << ps.first << "," << ps.second << ")";
        }
        cerr << "\n";
        out += (out.empty() ? "" : ";") + cmd;
    }

    // Debug: mark assigned PS targets (up to 4)
    for (auto& [id, ps] : assignments) {
        if (mark_cnt++ >= 4) break;
        out += ";MARK " + to_string(ps.first) + " " + to_string(ps.second);
    }

    return out.empty() ? "WAIT" : out;
}

// ── Main ───────────────────────────────────────────────────────────────────────

void InitialInput()
{
    InitInput();
}

void TurnInput()
{
    ReadTurn();
}

int main()
{
    ios_base::sync_with_stdio(false);
    cin.tie(nullptr);

    InitialInput();
    TurnInput();

    // First turn — 1 s budget
    cout << computeOutput() << "\n";
    cout.flush();

    // Game loop — 50 ms budget per turn
    while (true) {
        TurnInput();
        cout << computeOutput() << "\n";
        cout.flush();
    }
}
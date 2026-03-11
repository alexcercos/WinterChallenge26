#pragma GCC optimize("Ofast","unroll-all-loops","omit-frame-pointer","inline","unsafe-math-optimizations")
#pragma GCC option("arch=native","tune=native","no-zero-upper")
#pragma GCC target("avx2")

#include <x86intrin.h>
#include <bits/stdc++.h>

using namespace std;

struct Pos{
    int x,y;
};

struct Snake{
    int id;
    vector<Pos> body;
};

int my_id,width,height;

vector<string> grid_static;

vector<int> my_snakes;
vector<int> opp_snakes;

unordered_map<int,Snake> snakes;

vector<Pos> powers;

unordered_map<int,Pos> predicted_head;

const int dx[4]={0,0,-1,1};
const int dy[4]={-1,1,0,0};
const string dirName[4]={"UP","DOWN","LEFT","RIGHT"};

bool inside(int x,int y){
    return x>=0 && x<width && y>=0 && y<height;
}

bool isPlatform(int x,int y){
    return grid_static[y][x]=='#';
}

bool occupied(int x,int y){
    for(auto &p:snakes){
        for(auto &b:p.second.body)
            if(b.x==x && b.y==y) return true;
    }
    return false;
}

bool powerAt(int x,int y){
    for(auto&p:powers)
        if(p.x==x && p.y==y) return true;
    return false;
}

bool solid(int x,int y){
    if(!inside(x,y)) return false;
    if(isPlatform(x,y)) return true;
    if(occupied(x,y)) return true;
    if(powerAt(x,y)) return true;
    return false;
}

int manhattan(Pos a,Pos b){
    return abs(a.x-b.x)+abs(a.y-b.y);
}

int fallDistance(Pos p){
    int dist=0;
    while(true){
        int ny=p.y+1;
        if(ny>=height) return 1000;
        if(solid(p.x,ny)) break;
        p.y++;
        dist++;
    }
    return dist;
}

int moveScore(Snake &s,int dir){

    Pos head=s.body[0];
    Pos n{head.x+dx[dir],head.y+dy[dir]};

    if(!inside(n.x,n.y)) return -1e9;
    if(isPlatform(n.x,n.y)) return -1e9;
    if(occupied(n.x,n.y)) return -1e9;

    int score=0;

    if(powerAt(n.x,n.y))
        score+=200;

    int fall=fallDistance(n);
    if(fall>=1000) return -1e9;

    score-=fall*4;

    Pos landed{n.x,n.y+fall};

    if(!powers.empty()){
        int best=1e9;
        for(auto&p:powers)
            best=min(best,manhattan(landed,p));
        score-=best*5;
    }

    int walls=0;
    for(int d=0;d<4;d++){
        int nx=landed.x+dx[d];
        int ny=landed.y+dy[d];
        if(!inside(nx,ny) || solid(nx,ny)) walls++;
    }

    score-=walls*10;

    for(auto &id:opp_snakes){
        auto &es=snakes[id];
        Pos eh=es.body[0];
        if(abs(eh.x-landed.x)+abs(eh.y-landed.y)<=1)
            score-=80;
    }

    return score;
}

void InitialInput()
{
    cin >> my_id >> width >> height; cin.ignore();
   
    grid_static.resize(height);

    for (int i = 0; i < height; i++)
    {
        getline(cin, grid_static[i]);
    }

    int snakebots_per_player;
    cin >> snakebots_per_player; cin.ignore();

    for (int i = 0; i < snakebots_per_player; i++)
    {
        int id;
        cin >> id; cin.ignore();
        my_snakes.push_back(id);
    }
   
    for (int i = 0; i < snakebots_per_player; i++)
    {
        int id;
        cin >> id; cin.ignore();
        opp_snakes.push_back(id);
    }
}

void TurnInput()
{
    powers.clear();
    snakes.clear();

    int power_source_count;
    cin >> power_source_count; cin.ignore();
   
    for (int i = 0; i < power_source_count; i++)
    {
        int x, y;
        cin >> x >> y; cin.ignore();
        powers.push_back({x,y});
    }

    int snakebot_count;
    cin >> snakebot_count; cin.ignore();
   
    for (int i = 0; i < snakebot_count; i++)
    {
        int id;
        string body;
        cin >> id >> body; cin.ignore();

        Snake s;
        s.id=id;

        stringstream ss(body);
        string part;

        while(getline(ss,part,':')){
            int x,y;
            sscanf(part.c_str(),"%d,%d",&x,&y);
            s.body.push_back({x,y});
        }

        snakes[id]=s;

        if(predicted_head.count(id)){
            Pos pred=predicted_head[id];
            Pos real=s.body[0];
            if(pred.x!=real.x || pred.y!=real.y){
                cerr<<"Prediction error for "<<id<<" predicted "
                    <<pred.x<<","<<pred.y<<" got "
                    <<real.x<<","<<real.y<<endl;
            }
        }
    }
}

int chooseMove(Snake &s){

    int bestDir=0;
    int bestScore=-1e9;

    for(int d=0;d<4;d++){
        int sc=moveScore(s,d);
        if(sc>bestScore){
            bestScore=sc;
            bestDir=d;
        }
    }

    Pos h=s.body[0];
    predicted_head[s.id]={h.x+dx[bestDir],h.y+dy[bestDir]};

    return bestDir;
}

int main()
{
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    InitialInput();

    while (1)
    {
        TurnInput();

        vector<string> actions;

        for(int id:my_snakes){
            if(!snakes.count(id)) continue;

            Snake &s=snakes[id];

            int dir=chooseMove(s);

            actions.push_back(
                to_string(id)+" "+dirName[dir]
            );
        }

        if(actions.empty())
            cout<<"WAIT\n";
        else{

            for(int i=0;i<actions.size();i++){
                if(i) cout<<";";
                cout<<actions[i];
            }
            cout<<"\n";
        }
    }
}
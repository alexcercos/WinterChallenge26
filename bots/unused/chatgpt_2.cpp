#pragma GCC optimize("Ofast","unroll-all-loops","omit-frame-pointer","inline","unsafe-math-optimizations")
#pragma GCC option("arch=native","tune=native","no-zero-upper")
#pragma GCC target("avx2")

#include <x86intrin.h>
#include <bits/stdc++.h>
using namespace std;

struct Pos{int x,y;};
struct Snake{int id; vector<Pos> body;};

int my_id,width,height;

vector<string> grid_static;

vector<int> my_ids,opp_ids;

unordered_map<int,Snake> snakes;

vector<Pos> powers;

unordered_map<int,Pos> predicted;

const int dx[4]={0,0,-1,1};
const int dy[4]={-1,1,0,0};
const string dname[4]={"UP","DOWN","LEFT","RIGHT"};

bool inside(int x,int y){
    return x>=0 && x<width && y>=0 && y<height;
}

bool platform(int x,int y){
    return grid_static[y][x]=='#';
}

bool powerAt(int x,int y){
    for(auto&p:powers)
        if(p.x==x && p.y==y) return true;
    return false;
}

bool bodyAt(int x,int y){
    for(auto&s:snakes)
        for(auto&b:s.second.body)
            if(b.x==x && b.y==y) return true;
    return false;
}

bool solid(int x,int y){
    if(!inside(x,y)) return false;
    if(platform(x,y)) return true;
    if(bodyAt(x,y)) return true;
    if(powerAt(x,y)) return true;
    return false;
}

int gravity(Pos &p){
    int fall=0;
    while(true){
        int ny=p.y+1;
        if(ny>=height) return 1000;
        if(solid(p.x,ny)) break;
        p.y++;
        fall++;
    }
    return fall;
}

int floodFill(Pos start){

    static bool vis[50][50];
    memset(vis,0,sizeof(vis));

    queue<Pos>q;
    q.push(start);
    vis[start.y][start.x]=1;

    int cnt=0;

    while(!q.empty()){

        Pos p=q.front(); q.pop();
        cnt++;

        for(int d=0;d<4;d++){

            int nx=p.x+dx[d];
            int ny=p.y+dy[d];

            if(!inside(nx,ny)) continue;
            if(vis[ny][nx]) continue;
            if(solid(nx,ny)) continue;

            Pos np{nx,ny};
            gravity(np);

            if(vis[np.y][np.x]) continue;

            vis[np.y][np.x]=1;
            q.push(np);
        }
    }

    return cnt;
}

int enemyThreat(Pos p){

    int danger=0;

    for(int id:opp_ids){

        if(!snakes.count(id)) continue;

        Pos h=snakes[id].body[0];

        for(int d=0;d<4;d++){
            if(h.x+dx[d]==p.x && h.y+dy[d]==p.y)
                danger++;
        }
    }

    return danger;
}

int distPower(Pos start,Pos target){

    queue<pair<Pos,int>>q;
    set<pair<int,int>> vis;

    q.push({start,0});
    vis.insert({start.x,start.y});

    while(!q.empty()){

        auto [p,d]=q.front(); q.pop();

        if(p.x==target.x && p.y==target.y)
            return d;

        for(int i=0;i<4;i++){

            Pos np{p.x+dx[i],p.y+dy[i]};

            if(!inside(np.x,np.y)) continue;
            if(platform(np.x,np.y)) continue;

            gravity(np);

            if(vis.count({np.x,np.y})) continue;

            vis.insert({np.x,np.y});
            q.push({np,d+1});
        }
    }

    return 1000;
}

int scoreMove(Snake &s,int dir,Pos target){

    Pos head=s.body[0];

    Pos nh{head.x+dx[dir],head.y+dy[dir]};

    if(!inside(nh.x,nh.y)) return -1e9;
    if(platform(nh.x,nh.y)) return -1e9;
    if(bodyAt(nh.x,nh.y)) return -1e9;

    int score=0;

    if(powerAt(nh.x,nh.y))
        score+=400;

    int fall=gravity(nh);

    if(fall>=1000) return -1e9;

    score-=fall*4;

    int dist=distPower(nh,target);

    score-=dist*8;

    int terr=floodFill(nh);

    score+=terr*0.8;

    int danger=enemyThreat(nh);

    score-=danger*120;

    if(danger && s.body.size()>3)
        score+=60;

    return score;
}

void InitialInput(){

    cin>>my_id>>width>>height; cin.ignore();

    grid_static.resize(height);

    for(int i=0;i<height;i++)
        getline(cin,grid_static[i]);

    int per;
    cin>>per; cin.ignore();

    for(int i=0;i<per;i++){
        int id; cin>>id; cin.ignore();
        my_ids.push_back(id);
    }

    for(int i=0;i<per;i++){
        int id; cin>>id; cin.ignore();
        opp_ids.push_back(id);
    }
}

void TurnInput(){

    powers.clear();
    snakes.clear();

    int pc;
    cin>>pc; cin.ignore();

    for(int i=0;i<pc;i++){
        int x,y; cin>>x>>y; cin.ignore();
        powers.push_back({x,y});
    }

    int sc;
    cin>>sc; cin.ignore();

    for(int i=0;i<sc;i++){

        int id; string body;
        cin>>id>>body; cin.ignore();

        Snake s; s.id=id;

        stringstream ss(body);
        string part;

        while(getline(ss,part,':')){
            int x,y;
            sscanf(part.c_str(),"%d,%d",&x,&y);
            s.body.push_back({x,y});
        }

        snakes[id]=s;

        if(predicted.count(id)){
            Pos p=predicted[id];
            Pos r=s.body[0];

            if(p.x!=r.x || p.y!=r.y)
                cerr<<"Prediction error "<<id<<" "<<p.x<<","<<p.y
                <<" vs "<<r.x<<","<<r.y<<endl;
        }
    }
}

int main(){

    ios::sync_with_stdio(false);
    cin.tie(NULL);

    InitialInput();

    while(true){

        TurnInput();

        vector<string> actions;

        for(int id:my_ids){

            if(!snakes.count(id)) continue;

            Snake &s=snakes[id];

            Pos target=s.body[0];

            if(!powers.empty())
                target=powers[id%powers.size()];

            int best=-1e9;
            int bestDir=0;

            for(int d=0;d<4;d++){

                int sc=scoreMove(s,d,target);

                if(sc>best){
                    best=sc;
                    bestDir=d;
                }
            }

            Pos h=s.body[0];

            predicted[id]={h.x+dx[bestDir],h.y+dy[bestDir]};

            actions.push_back(
                to_string(id)+" "+dname[bestDir]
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
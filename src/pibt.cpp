#include "pibt.hpp"
#include<algorithm>
#include<queue>
#include<numeric>


PIBT::PIBT(const Graph& g, const Instance& i, int seed) : ins(i), G(g), N((int)i.starts.size()), V(g.size()), rng(seed){
    priority.assign(N, 0.0);
    eps.assign(N, 0.0);

    Q_from.assign(N, NIL);
    Q_to.assign(N, NIL);

    occupied_now.assign(V, NIL);
    occupied_next.assign(V, NIL);

    for (int a = 0; a < N; ++a){
        Q_from[a] = ins.starts[a];
        occupied_now[ins.starts[a]] = a;
    }

    for (int a = 0; a < N; ++a){
        eps[a] = (double)a / N;
        priority[a] = eps[a];
    }

    const int INF = V;
    dist.assign(N, std::vector<int>(V, INF));
    for (int a = 0; a < N; ++a){
        int goal = ins.goals[a];
        std::queue<int> q;
        dist[a][goal] = 0;
        q.push(goal);
    
        while(!q.empty()){
            int u = q.front(); q.pop();
            for (int w : G.neighbours[u]){
                if (dist[a][w] != INF) continue;
                dist[a][w] = dist[a][u] + 1;
                q.push(w);
            }
        }
    }
}

bool PIBT::allAtGoals() const {
    for (int i = 0; i < N; ++i){
        if (Q_from[i] != ins.goals[i]) return false;
    }
    return true;
}

bool PIBT::funcPIBT(int ai, int aj){
    std::vector<int> C = G.neighbours[Q_from[ai]];
    C.push_back(Q_from[ai]);
    std::shuffle(C.begin(), C.end(), rng);

    std::sort(C.begin(), C.end(), [&](int u, int w){
        if(dist[ai][u] != dist[ai][w]){
            return dist[ai][u] < dist[ai][w];
        }else{
            return occupied_now[u] == NIL && occupied_now[w] != NIL;
        }
    });
    for (int v : C){
        if (occupied_next[v] != NIL) continue;
        if (aj != NIL && Q_from[aj] == v) continue;
        Q_to[ai] = v;
        occupied_next[v] = ai;

        int ak = occupied_now[v];
        if (ak != NIL && Q_to[ak] == NIL){
            if (!funcPIBT(ak, ai)) continue;
        }
        return true;
    }
    Q_to[ai] = Q_from[ai];
    occupied_next[Q_from[ai]] = ai;
    return false;
}

void PIBT::step(){
    for (int a = 0; a < N; ++a){
        if (Q_from[a] == ins.goals[a]) priority[a] = eps[a];
        else priority[a] += 1.0;
    }

    std::vector<int> order(N);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b){return priority[a] > priority[b];});

    for (int a : order){
        if(Q_to[a] == NIL) funcPIBT(a, NIL);
    }

    for (int a = 0; a < N; ++a) occupied_now[Q_from[a]] = NIL;

    for (int a = 0; a < N; ++a){
        occupied_next[Q_to[a]] = NIL;
        Q_from[a] = Q_to[a];
        occupied_now[Q_from[a]] = a;
        Q_to[a] = NIL;
    }
}

bool pibt(const Graph& g, const Instance& ins, Solution& sol, int max_timestep, int seed){
    PIBT solver(g, ins, seed);
    sol.clear();
    sol.push_back(solver.Q_from);
    for (int t = 0; t < max_timestep; ++t){
        if (solver.allAtGoals()) return true;
        solver.step();
        sol.push_back(solver.Q_from);
    }
    return solver.allAtGoals();
}
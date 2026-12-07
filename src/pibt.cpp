#include "pibt.hpp"
#include<algorithm>
#include<queue>
#include<numeric>


PIBT::PIBT(const Graph& g, const Instance& i) : ins(i), G(g), N((int)i.starts.size()), V(g.size()){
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
    (void)ai; (void)aj;
    return false;
}

void PIBT::step(){
    Q_to = Q_from;
    Q_from = Q_to;
}

bool pibt(const Graph& g, const Instance& ins, Solution& sol, int max_timestep){
    PIBT solver(g, ins);
    sol.clear();
    sol.push_back(solver.Q_from);
    for (int t = 0; t < max_timestep; ++t){
        if (solver.allAtGoals()) return true;
        solver.step();
        sol.push_back(solver.Q_from);
    }
    return solver.allAtGoals();
}
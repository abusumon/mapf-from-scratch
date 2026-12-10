#include "lacam.hpp"
#include <algorithm>
#include <numeric>
#include <stack>
#include <chrono>
#include <iostream>

LaCAM::LaCAM(const Graph& g, const Instance& i, int seed) : G(g), ins(i), N((int)i.starts.size()), V(g.size()){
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

    Q_from.assign(N, NIL);
    Q_to.assign(N, NIL);

    occupied_now.assign(V, NIL);
    occupied_next.assign(V, NIL);

    rng.seed(seed);
    tie_breakers.assign(V, 0.0);
}

LNode* LaCAM::make_lnode(LNode* parent, int who, int where, int depth){
    l_pool.push_back(std::make_unique<LNode>(LNode{parent, who, where, depth}));
    return l_pool.back().get();
}

HNode* LaCAM::make_hnode(const Config& Q, HNode* parent){
    h_pool.push_back(std::make_unique<HNode>());
    HNode* H = h_pool.back().get();
    H->Q = Q;
    H->parent = parent;

    H->priorities.assign(N, 0.0);
    for (int i = 0; i < N; ++i){
        if (parent == nullptr){
            H->priorities[i] = (double)dist[i][Q[i]] / V;
        } else if (Q[i] != ins.goals[i]){
            H->priorities[i] = parent->priorities[i] + 1.0;
        } else {
            double p = parent->priorities[i];
            H->priorities[i] = p - (int)p;
        }
    }

    H->order.resize(N);
    std::iota(H->order.begin(), H->order.end(), 0);
    std::sort(H->order.begin(), H->order.end(), [&](int a, int b){
        return H->priorities[a] > H->priorities[b];
    });

    H->tree.push(make_lnode(nullptr, NIL, NIL, 0));
    return H;
}



bool LaCAM::solve(Solution& sol, double time_limit_ms){
    auto t_start = std::chrono::steady_clock::now();

    std::stack<HNode*> open;
    std::unordered_map<Config, HNode*, ConfigHash> explored;

    HNode* H_init = make_hnode(ins.starts, nullptr);
    open.push(H_init);
    explored[ins.starts] = H_init;

    while (!open.empty()){
        double elapsed = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - t_start).count();
        if (elapsed > time_limit_ms){
            status = "timeout";
            return false;
        }

        HNode* H = open.top();
        if (H->Q == ins.goals){
            backtrack(H, sol);
            status = "solved";
            return true;
        }
        if (H->tree.empty()){
            open.pop();
            continue;
        }

        LNode* L = H->tree.front();
        H->tree.pop();

        if (L->depth < N){
            int i = H->order[L->depth];
            int v = H->Q[i];
            for (int u : G.neighbours[v]){
                H->tree.push(make_lnode(L, i, u, L->depth + 1));
            }
            H->tree.push(make_lnode(L, i, v, L->depth + 1));
        }

        Config Q_new;
        if (!get_new_config(H, L, Q_new)) continue;

        auto it = explored.find(Q_new);
        if (it != explored.end()){
            if (reinsert) open.push(it->second);
            continue;
        }

        HNode* H_new = make_hnode(Q_new, H);
        open.push(H_new);
        explored[Q_new] = H_new;
    }
    status = "no_solution";
    return false;
}

bool LaCAM::get_new_config(HNode* H, LNode* L, Config& Q_new){
    for (int a = 0; a < N; ++a){
        if (Q_from[a] != NIL) occupied_now[Q_from[a]] = NIL;
        if (Q_to[a]   != NIL) occupied_next[Q_to[a]]  = NIL;
    }

    for (int a = 0; a < N; ++a){
        Q_from[a] = H->Q[a];
        occupied_now[Q_from[a]] = a;
        Q_to[a] = NIL;
    }

    for (LNode* c = L; c->parent != nullptr; c = c->parent){
        int i = c->who;
        int u = c->where;

        if (occupied_next[u] != NIL) return false;

        int j = occupied_now[u];
        if (j != NIL && j != i && Q_to[j] == Q_from[i]) return false;

        Q_to[i] = u;
        occupied_next[u] = i;
    }

    for (int a : H->order){
        if (Q_to[a] == NIL && !funcPIBT(a)) return false;
    }

    Q_new = Q_to;
    return true;
}

bool LaCAM::funcPIBT(int ai){
    std::vector<int> C = G.neighbours[Q_from[ai]];
    C.push_back(Q_from[ai]);
    std::uniform_real_distribution<double> U(0.0, 1.0);
    for (int v : C) tie_breakers[v] = U(rng);
    std::sort(C.begin(), C.end(), [&](int u, int w){return dist[ai][u] + tie_breakers[u] < dist[ai][w] + tie_breakers[w];});

    for (int v : C){
        if (occupied_next[v] != NIL) continue;

        int ak = occupied_now[v];
        if (ak != NIL && Q_to[ak] == Q_from[ai]) continue;

        Q_to[ai] = v;
        occupied_next[v] = ai;

        if (ak != NIL && Q_to[ak] == NIL){
            if (!funcPIBT(ak)) continue;
        }
        return true;
    }

    Q_to[ai] = Q_from[ai];
    occupied_next[Q_from[ai]] = ai;
    return false;
}

void LaCAM::backtrack(HNode* H, Solution& sol){
    sol.clear();
    while (H != nullptr){
        sol.push_back(H->Q);
        H = H->parent;
    }
    std::reverse(sol.begin(), sol.end());
}
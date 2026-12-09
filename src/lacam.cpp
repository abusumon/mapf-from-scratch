#include "lacam.hpp"
#include <algorithm>
#include <numeric>
#include <stack>
#include <iostream>

LaCAM::LaCAM(const Graph& g, const Instance& i) : G(g), ins(i), N((int)i.starts.size()), V(g.size()){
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
    H->order = get_order(Q, parent);
    H->tree.push(make_lnode(nullptr, NIL, NIL, 0));
    return H;
}

std::vector<int> LaCAM::get_order(const Config& Q, HNode* parent){
    std::vector<int> order(N);
    std::iota(order.begin(), order.end(), 0);

    if(parent == nullptr){
        std::sort(order.begin(), order.end(), [&](int a, int b){
            return dist[a][Q[a]] > dist[b][Q[b]];
        });
    }else{
        order = parent->order;
        std::stable_partition(order.begin(), order.end(), [&](int a){
            return Q[a] != ins.goals[a];
        });
    }
    return order;
}

bool LaCAM::solve(Solution& sol, int max_iterations){
    std::stack<HNode*> open;
    std::unordered_map<Config, HNode*, ConfigHash> explored;

    HNode* H_init = make_hnode(ins.starts, nullptr);
    open.push(H_init);
    explored[ins.starts] = H_init;

    int iter = 0;
    while(!open.empty() && iter < max_iterations){
        ++iter;
        HNode* H = open.top();
        if (H->Q == ins.goals){
            backtrack(H, sol);
            return true;
        }
        if (H->tree.empty()){
            open.pop();
            continue;
        }

        LNode* L = H->tree.front();
        H->tree.pop();

        if(L->depth < N){
            int i = H->order[L->depth];
            int v = H->Q[i];
            for (int u : G.neighbours[v]){
                H->tree.push(make_lnode(L, i, u, L->depth + 1));
            }
            H->tree.push(make_lnode(L, i, v, L->depth + 1));
        }

        Config Q_new;
        if (!get_new_config(H, L, Q_new)) continue;
        if (explored.find(Q_new) != explored.end()) continue;

        HNode* H_new = make_hnode(Q_new, H);
        open.push(H_new);
        explored[Q_new] = H_new;
    }
    std::cout << "lacam stopped after " << iter << " iterations\n";
    return false;
}

bool LaCAM::get_new_config(HNode* H, LNode* L, Config& Q_new){
    (void)L;
    Q_new = H->Q;
    return true;
}

bool LaCAM::funcPIBT(int ai){ (void)ai; return false;}
void LaCAM::backtrack(HNode* H, Solution& sol){
    (void)H;
    (void)sol;
}
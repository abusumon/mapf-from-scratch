#pragma once

#include <vector>
#include <queue>
#include <unordered_map>
#include <memory>
#include<string>
#include<random>
#include "graph.hpp"
#include "pibt.hpp"
#include "types.hpp"
#include "dist_table.hpp"
#include "move_order.hpp"


struct LNode{
    LNode* parent;
    int who;
    int where;
    int depth;
};

struct HNode{
    Config Q;
    HNode* parent;
    std::vector<int> order;
    std::queue<LNode*> tree;
    std::vector<double> priorities;
};

struct ConfigHash{
    size_t operator()(const Config& Q) const{
        size_t h = Q.size();
        for (int v : Q){
            h ^= v + 0x9e3779b9 + (h << 6) + (h >> 2);
        }
        return h;
    }
};

class LaCAM{
public:
    LaCAM(const Graph& g, const Instance& i, int seed=0);
    bool solve(Solution& sol, double time_limit_ms);
    bool reinsert = false;
    std::string status;
    MoveOrder* mover = &default_order;

    long long n_hnodes = 0;
    long long n_lnodes = 0;
    long long n_gen_calls = 0;
    long long n_gen_fails = 0;
    long long max_gen_calls = -1;

private:
    const Graph& G;
    const Instance& ins;
    const int N;
    const int V;
    DistTable dist;

    std::vector<std::unique_ptr<HNode>> h_pool;
    std::vector<std::unique_ptr<LNode>> l_pool;
    std::mt19937 rng;
    DistanceOrder default_order;

    LNode* make_lnode(LNode* parent, int who, int where, int depth);
    HNode* make_hnode(const Config& Q, HNode* parent);

    std::vector<int> get_order(const Config& Q, HNode* parent);
    bool get_new_config(HNode* H, LNode* L, Config& Q_new);

    std::vector<int> Q_from, Q_to, occupied_now, occupied_next;
    const std::vector<double>* cur_priorities = nullptr;
    bool funcPIBT(int ai);

    void backtrack(HNode* H, Solution& sol);
};
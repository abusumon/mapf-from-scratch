#pragma once

#include<vector>
#include<random>
#include "graph.hpp"

using Config = std::vector<int>;
using Solution = std::vector<Config>;

constexpr int NIL = -1;

struct PIBT {
    const Instance& ins;
    const Graph& G;    
    int N;
    int V;
    std::vector<std::vector<int>> dist;
    std::vector<double> priority;
    std::vector<double> eps;

    Config Q_from;
    Config Q_to;
    std::vector<int> occupied_now;
    std::vector<int> occupied_next;

    std::mt19937 rng;

    explicit PIBT(const Graph& g, const Instance& i, int seed = 0);
    void step();
    bool funcPIBT(int ai, int aj);
    bool allAtGoals() const;
};

bool pibt(const Graph& g, const Instance& ins, Solution& sol, int max_timestep = 1000, int seed = 0);
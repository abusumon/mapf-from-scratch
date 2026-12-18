#pragma once

#include<vector>
#include<random>
#include "graph.hpp"
#include "types.hpp"
#include "dist_table.hpp"
#include "move_order.hpp"

struct PIBT {
    const Instance& ins;
    const Graph& G;    
    int N;
    int V;
    DistTable dist;
    std::vector<double> priority;
    std::vector<double> eps;

    Config Q_from;
    Config Q_to;
    std::vector<int> occupied_now;
    std::vector<int> occupied_next;

    std::mt19937 rng;

    DistanceOrder default_order;
    MoveOrder* mover = &default_order;

    explicit PIBT(const Graph& g, const Instance& i, int seed = 0);
    void step();
    bool funcPIBT(int ai, int aj);
    bool allAtGoals() const;
};

bool pibt(const Graph& g, const Instance& ins, Solution& sol, int max_timestep = 1000, int seed = 0, MoveOrder* mover = nullptr);
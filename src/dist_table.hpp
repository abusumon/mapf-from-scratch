#pragma once
#include<vector>
#include "graph.hpp"

const int INF = 1000000000;

struct DistTable{
    std::vector<std::vector<int>> d;
    int get(int i, int v) const { return d[i][v];}
};

DistTable build_dist_table(const Graph& g, const Instance& ins);
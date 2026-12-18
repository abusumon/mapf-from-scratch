#pragma once 
#include<vector>
#include<random>
#include "types.hpp"
#include "graph.hpp"

struct MoveContext{
    int agent;
    int from;
    const std::vector<int>& dist_to_goal;
    const std::vector<int>& occupied_now;
    const Graph& G;
    const std::vector<double>& priority;
    const std::vector<int>& goals;
};

class MoveOrder{
    public:
        virtual ~MoveOrder() = default;
        virtual void order(const MoveContext& ctx, std::vector<int>& C, std::mt19937& rng) = 0;
};

class DistanceOrder : public MoveOrder{
    public:
        void order(const MoveContext& ctx, std::vector<int>& C, std::mt19937& rng) override;
};
#pragma once
#include "move_order.hpp"
#include "features.hpp"

class LinearOrder : public MoveOrder{
    public:
        Weights w{};
        double tie_noise = 0.01;

        double score(const Features& f) const;
        void order(const MoveContext& ctx, std::vector<int>& C, std::mt19937& rng) override;
};
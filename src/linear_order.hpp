#pragma once
#include "move_order.hpp"
#include "features.hpp"

class LinearOrder : public MoveOrder {
public:
    Weights w{};
    double tie_noise = 0.01;

    bool sample = false;
    Weights grad_logp{}; 
    long long n_decisions = 0; 
    void reset_grad();

    double score(const Features& f) const;
    void order(const MoveContext& ctx, std::vector<int>& C, std::mt19937& rng) override;

    double log_prob(const std::vector<Features>& F) const;
    Weights grad_log_prob(const std::vector<Features>& F) const;
};
#include "linear_order.hpp"
#include <algorithm>
#include <utility>
#include <cmath>

double LinearOrder::score(const Features& f) const {
    double s = 0.0;
    for (int j = 0; j < N_FEATURES; ++j) s += w[j] * f[j];
    return s;
}

void LinearOrder::reset_grad(){
    grad_logp.fill(0.0);
    n_decisions = 0;
}

void LinearOrder::order(const MoveContext& ctx, std::vector<int>& C, std::mt19937& rng){
    const int m = (int)C.size();
    std::vector<Features> F(m);
    std::vector<std::pair<double, int>> keyed(m);   

    if (!sample){
        std::uniform_real_distribution<double> U(0.0, 1.0);
        for (int i = 0; i < m; ++i){
            F[i] = compute_features(ctx, C[i]);
            keyed[i] = {score(F[i]) - tie_noise * U(rng), i};
        }
    } else {
        // Gumbel trick
        std::uniform_real_distribution<double> U(1e-12, 1.0);
        for (int i = 0; i < m; ++i){
            F[i] = compute_features(ctx, C[i]);
            double gumbel = -std::log(-std::log(U(rng)));
            keyed[i] = {score(F[i]) + gumbel, i};
        }
    }

    std::sort(keyed.begin(), keyed.end(),
              [](const auto& a, const auto& b){ return a.first > b.first; });

    std::vector<int> C_sorted(m);
    std::vector<Features> F_sorted(m);
    for (int k = 0; k < m; ++k){
        C_sorted[k] = C[keyed[k].second];
        F_sorted[k] = F[keyed[k].second];
    }
    C = C_sorted;

    if (sample){
        Weights g = grad_log_prob(F_sorted);
        for (int j = 0; j < N_FEATURES; ++j) grad_logp[j] += g[j];
        ++n_decisions;
    }
}

double LinearOrder::log_prob(const std::vector<Features>& F) const {
    const int m = (int)F.size();
    std::vector<double> s(m);
    for (int i = 0; i < m; ++i) s[i] = score(F[i]);

    double lp = 0.0;
    for (int k = 0; k < m; ++k){
        double mx = *std::max_element(s.begin() + k, s.end());
        double z = 0.0;
        for (int j = k; j < m; ++j) z += std::exp(s[j] - mx);
        lp += s[k] - (mx + std::log(z));
    }
    return lp;
}

Weights LinearOrder::grad_log_prob(const std::vector<Features>& F) const {
    const int m = (int)F.size();
    std::vector<double> s(m);
    for (int i = 0; i < m; ++i) s[i] = score(F[i]);

    Weights g{};
    for (int k = 0; k + 1 < m; ++k){            // the last pick has probability 1
        double mx = *std::max_element(s.begin() + k, s.end());
        double z = 0.0;
        for (int j = k; j < m; ++j) z += std::exp(s[j] - mx);

        for (int d = 0; d < N_FEATURES; ++d){
            double expected = 0.0;
            for (int j = k; j < m; ++j) expected += std::exp(s[j] - mx) / z * F[j][d];
            g[d] += F[k][d] - expected;
        }
    }
    return g;
}
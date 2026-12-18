#include "linear_order.hpp"
#include<algorithm>
#include<utility>

double LinearOrder::score(const Features& f) const{
    double s = 0.0;
    for (int j = 0; j < N_FEATURES; ++j) s += w[j] * f[j];
    return s;
}

void LinearOrder::order(const MoveContext& ctx, std::vector<int>& C, std::mt19937& rng){
    std::uniform_real_distribution<double> U(0.0, 1.0);
    
    std::vector<std::pair<double, int>> scored;
    scored.reserve(C.size());
    for (int v : C){
        double s = score(compute_features(ctx, v)) - tie_noise * U(rng);
        scored.push_back({s, v});
    }

    std::sort(scored.begin(), scored.end(),  [](const auto& a, const auto& b){return a.first > b.first; });
    for (size_t i = 0; i < C.size(); ++i) C[i] = scored[i].second;
}
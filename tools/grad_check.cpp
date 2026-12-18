#include "linear_order.hpp"
#include <iostream>
#include <cmath>
#include <map>

int main(){
    std::mt19937 rng(7);
    std::normal_distribution<double> N01(0.0, 1.0);

    // 1. Gradient check: analytic gradient vs finite differences.
    LinearOrder lin;
    for (double& x : lin.w) x = N01(rng);
    std::vector<Features> F(5);
    for (auto& f : F) for (double& x : f) x = N01(rng);

    Weights g = lin.grad_log_prob(F);
    double worst = 0.0;
    const double h = 1e-6;
    for (int d = 0; d < N_FEATURES; ++d){
        LinearOrder plus = lin, minus = lin;
        plus.w[d] += h;
        minus.w[d] -= h;
        double numeric = (plus.log_prob(F) - minus.log_prob(F)) / (2 * h);
        worst = std::max(worst, std::fabs(numeric - g[d]));
    }
    std::cout << "max |analytic - numeric| = " << worst << "\n";

    // 2. Sampling check: how often each candidate is picked first vs softmax.
    std::vector<double> s(F.size()), p(F.size());
    double z = 0.0;
    for (size_t i = 0; i < F.size(); ++i){ s[i] = lin.score(F[i]); z += std::exp(s[i]); }
    for (size_t i = 0; i < F.size(); ++i) p[i] = std::exp(s[i]) / z;

    std::uniform_real_distribution<double> U(1e-12, 1.0);
    std::vector<int> first(F.size(), 0);
    const int trials = 200000;
    for (int t = 0; t < trials; ++t){
        int best = 0; double best_key = -1e300;
        for (size_t i = 0; i < F.size(); ++i){
            double key = s[i] - std::log(-std::log(U(rng)));
            if (key > best_key){ best_key = key; best = (int)i; }
        }
        ++first[best];
    }
    for (size_t i = 0; i < F.size(); ++i)
        std::cout << "candidate " << i << ": softmax " << p[i]
                  << "  sampled first " << (double)first[i] / trials << "\n";
}
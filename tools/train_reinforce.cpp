#include "graph.hpp"
#include "pibt.hpp"
#include "linear_order.hpp"
#include "instance_gen.hpp"
#include <iostream>
#include <cmath>
#include <algorithm>

double run_episode(const Graph& g, const Instance& ins, LinearOrder& lin, int seed, int max_steps){
    PIBT solver(g, ins, seed);
    solver.mover = &lin;
    int N = (int)ins.starts.size();
    double away = 0.0;
    for (int t = 0; t < max_steps; ++t){
        if (solver.allAtGoals()) break;
        solver.step();
        for (int a = 0; a < N; ++a) if (solver.Q_from[a] != ins.goals[a]) away += 1.0;
    }
    return -away / N;
}

int main(int argc, char** argv){
    int iterations = argc > 1 ? std::stoi(argv[1]) : 200;
    const int K = 4;              
    const double lr = 0.05;       // Adam learning rate
    const double beta1 = 0.9, beta2 = 0.999, adam_eps = 1e-8;
    const int max_steps = 600;    // episode length cap

    std::vector<std::string> maps = {"warehouse-20-40-10-2-1", "random-32-32-10"};
    std::vector<Graph> graphs;
    for (auto& m : maps) graphs.push_back(load_map("maps/" + m + ".map"));
    std::vector<int> agent_counts = {100, 200};

    std::mt19937 rng(2026);
    LinearOrder lin;
    lin.sample = true;
    lin.w = {-5, 0, -0.5, 0, 0, 0, 0, 0};   // distance rule, scaled so sampling stays close to it

    Weights adam_m{}, adam_v{};

    for (int it = 0; it < iterations; ++it){
        int mi = (it % 3 == 2) ? 1 : 0;          // 2/3 warehouse, 1/3 random
        int k = agent_counts[rng() % agent_counts.size()];
        Instance ins = random_instance(graphs[mi], k, rng);

        std::vector<double> R(K);
        std::vector<Weights> G(K);
        for (int e = 0; e < K; ++e){
            lin.reset_grad();
            R[e] = run_episode(graphs[mi], ins, lin, (int)rng(), max_steps);
            for (int d = 0; d < N_FEATURES; ++d) G[e][d] = lin.grad_logp[d] / std::max(1LL, lin.n_decisions);
        }

        double mean = 0.0, var = 0.0;
        for (double r : R) mean += r / K;
        for (double r : R) var += (r - mean) * (r - mean) / K;
        double sd = std::sqrt(var) + 1e-8;

        Weights step{};
        for (int e = 0; e < K; ++e){
            double A = (R[e] - mean) / sd;
            for (int d = 0; d < N_FEATURES; ++d) step[d] += A * G[e][d] / K;
        }
        // Adam: gradient ascent with per-weight step sizes.
        for (int d = 0; d < N_FEATURES; ++d){
            adam_m[d] = beta1 * adam_m[d] + (1 - beta1) * step[d];
            adam_v[d] = beta2 * adam_v[d] + (1 - beta2) * step[d] * step[d];
            double m_hat = adam_m[d] / (1 - std::pow(beta1, it + 1));
            double v_hat = adam_v[d] / (1 - std::pow(beta2, it + 1));
            lin.w[d] += lr * m_hat / (std::sqrt(v_hat) + adam_eps);
        }

        if (it % 10 == 0 || it == iterations - 1){
            std::cout << "it " << it << " map " << maps[mi] << " k " << k
                      << " meanR " << mean << " w";
            for (double x : lin.w) std::cout << " " << x;
            std::cout << std::endl;
        }
    }

    std::cout << "final weights: ";
    for (int d = 0; d < N_FEATURES; ++d) std::cout << lin.w[d] << (d + 1 < N_FEATURES ? "," : "\n");
}
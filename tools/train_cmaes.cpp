#include "graph.hpp"
#include "lacam.hpp"
#include "linear_order.hpp"
#include "instance_gen.hpp"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <numeric>
#include <thread>

constexpr int D = N_FEATURES - 1;
using Vec = std::array<double, D>;
using Mat = std::array<Vec, D>;

Mat cholesky(const Mat& C){
    Mat A{};
    for (int i = 0; i < D; ++i){
        for (int j = 0; j <= i; ++j){
            double s = C[i][j];
            for (int k = 0; k < j; ++k) s -= A[i][k] * A[j][k];
            if (i == j) A[i][i] = std::sqrt(std::max(s, 1e-20));
            else        A[i][j] = s / A[j][j];
        }
    }
    return A;
}

Vec mul(const Mat& A, const Vec& z){
    Vec y{};
    for (int i = 0; i < D; ++i) for (int j = 0; j < D; ++j) y[i] += A[i][j] * z[j];
    return y;
}

Vec solve_lower(const Mat& A, const Vec& y){
    Vec z{};
    for (int i = 0; i < D; ++i){
        double s = y[i];
        for (int j = 0; j < i; ++j) s -= A[i][j] * z[j];
        z[i] = s / A[i][i];
    }
    return z;
}

double norm(const Vec& v){
    double s = 0.0;
    for (double x : v) s += x * x;
    return std::sqrt(s);
}

struct TrainInstance { int graph; Instance ins; int seed; };

const long long BUDGET = 5000;

double fitness(const Vec& x, const std::vector<Graph>& graphs, const std::vector<TrainInstance>& set){
    LinearOrder lin;
    for (int d = 0; d < D; ++d) lin.w[d] = x[d];
    lin.w[N_FEATURES - 1] = 0.0;

    double total = 0.0;
    for (const auto& t : set){
        LaCAM L(graphs[t.graph], t.ins, t.seed);
        L.mover = &lin;
        L.max_gen_calls = BUDGET;
        Solution sol;
        bool ok = L.solve(sol, 1e12);
        total += ok ? std::log((double)L.n_gen_calls) : std::log(2.0 * BUDGET);
    }
    return total / set.size();
}

int main(int argc, char** argv){
    int generations = argc > 1 ? std::stoi(argv[1]) : 40;

    std::vector<std::string> maps = {"warehouse-20-40-10-2-1", "random-64-64-20", "random-32-32-10"};
    std::vector<Graph> graphs;
    for (auto& m : maps) graphs.push_back(load_map("maps/" + m + ".map"));

    int threads = argc > 2 ? std::stoi(argv[2]) : (int)std::thread::hardware_concurrency();
    if (threads < 1) threads = 1;

    std::mt19937 rng(2027);

    auto make_set = [&](std::mt19937& r){
        std::vector<TrainInstance> set;
        auto add = [&](int gi, int k, int count){
            for (int i = 0; i < count; ++i) set.push_back({gi, random_instance(graphs[gi], k, r), (int)r()});
        };
        add(0, 200, 10);
        add(0, 300, 6);
        add(1, 400, 4);
        add(2, 300, 4);
        return set;
    };

    std::mt19937 val_rng(777);
    std::vector<TrainInstance> val_set = make_set(val_rng);

    const int lambda = 10;
    const int mu = lambda / 2;
    std::vector<double> wts(mu);
    for (int i = 0; i < mu; ++i) wts[i] = std::log(mu + 0.5) - std::log(i + 1.0);
    double wsum = std::accumulate(wts.begin(), wts.end(), 0.0);
    for (double& v : wts) v /= wsum;
    double mueff = 0.0;
    for (double v : wts) mueff += v * v;
    mueff = 1.0 / mueff;

    const double n = D;
    const double cs = (mueff + 2) / (n + mueff + 5);
    const double ds = 1 + 2 * std::max(0.0, std::sqrt((mueff - 1) / (n + 1)) - 1) + cs;
    const double cc = (4 + mueff / n) / (n + 4 + 2 * mueff / n);
    const double c1 = 2 / ((n + 1.3) * (n + 1.3) + mueff);
    const double cmu = std::min(1 - c1, 2 * (mueff - 2 + 1 / mueff) / ((n + 2) * (n + 2) + mueff));
    const double chiN = std::sqrt(n) * (1 - 1 / (4 * n) + 1 / (21 * n * n));

    Vec m = {-1, 0, -0.1, 0, 0, 0, 0};
    double sigma = 0.3;
    Mat C{};
    for (int i = 0; i < D; ++i) C[i][i] = 1.0;
    Vec ps{}, pc{};

    std::cout << "threads " << threads << "\n";
    double best_val = fitness(m, graphs, val_set);
    Vec best_m = m;
    std::cout << "validation fitness, distance rule: " << best_val << std::endl;

    std::normal_distribution<double> N01(0.0, 1.0);
    for (int g = 0; g < generations; ++g){
        Mat A = cholesky(C);
        std::vector<TrainInstance> set = make_set(rng);

        std::vector<Vec> X(lambda), Y(lambda);
        std::vector<double> F(lambda);
        for (int k = 0; k < lambda; ++k){
            Vec z;
            for (double& v : z) v = N01(rng);
            Y[k] = mul(A, z);
            for (int d = 0; d < D; ++d) X[k][d] = m[d] + sigma * Y[k][d];
        }

        std::vector<std::thread> pool;
        for (int t = 0; t < threads; ++t){
            pool.emplace_back([&, t](){
                for (int k = t; k < lambda; k += threads) F[k] = fitness(X[k], graphs, set);
            });
        }
        for (auto& th : pool) th.join();

        std::vector<int> idx(lambda);
        std::iota(idx.begin(), idx.end(), 0);
        std::sort(idx.begin(), idx.end(), [&](int a, int b){ return F[a] < F[b]; });

        Vec yw{};
        for (int i = 0; i < mu; ++i)
            for (int d = 0; d < D; ++d) yw[d] += wts[i] * Y[idx[i]][d];
        for (int d = 0; d < D; ++d) m[d] += sigma * yw[d];

        Vec zw = solve_lower(A, yw);
        for (int d = 0; d < D; ++d) ps[d] = (1 - cs) * ps[d] + std::sqrt(cs * (2 - cs) * mueff) * zw[d];
        double ps_norm = norm(ps);
        bool hs = ps_norm / std::sqrt(1 - std::pow(1 - cs, 2 * (g + 1))) < (1.4 + 2 / (n + 1)) * chiN;
        for (int d = 0; d < D; ++d) pc[d] = (1 - cc) * pc[d] + (hs ? std::sqrt(cc * (2 - cc) * mueff) : 0.0) * yw[d];

        for (int i = 0; i < D; ++i){
            for (int j = 0; j < D; ++j){
                double rank_mu = 0.0;
                for (int k = 0; k < mu; ++k) rank_mu += wts[k] * Y[idx[k]][i] * Y[idx[k]][j];
                C[i][j] = (1 - c1 - cmu) * C[i][j]
                        + c1 * (pc[i] * pc[j] + (hs ? 0.0 : cc * (2 - cc) * C[i][j]))
                        + cmu * rank_mu;
            }
        }

        sigma *= std::exp((cs / ds) * (ps_norm / chiN - 1));

        if (g % 10 == 9){
            double v = fitness(m, graphs, val_set);
            std::cout << "  validation fitness of mean: " << v << std::endl;
            if (v < best_val){ best_val = v; best_m = m; }
        }
        std::cout << "gen " << g << "  best " << F[idx[0]] << "  median " << F[idx[lambda / 2]]
                  << "  sigma " << sigma << "  mean";
        for (double v : m) std::cout << " " << v;
        std::cout << std::endl;
    }

    std::cout << "best validation fitness: " << best_val << "\n";
    std::cout << "best weights: ";
    for (int d = 0; d < D; ++d) std::cout << best_m[d] << ",";
    std::cout << "0\n";
}
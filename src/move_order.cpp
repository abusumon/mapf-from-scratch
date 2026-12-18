#include "move_order.hpp"
#include<algorithm>
#include<tuple>
#include<utility>

void DistanceOrder::order(const MoveContext& ctx, std::vector<int>& C, std::mt19937& rng){
    std::uniform_real_distribution<double> U(0.0, 1.0);

    using Key = std::tuple<int, int, double>;
    std::vector<std::pair<Key, int>> keyed;
    keyed.reserve(C.size());

    for(int v: C){
        int occupied = (ctx.occupied_now[v] != NIL) ? 1 : 0;
        keyed.push_back({Key{ctx.dist_to_goal[v], occupied, U(rng)}, v});
    }
    std::sort(keyed.begin(), keyed.end(), [](const auto& a, const auto& b){return a.first < b.first;});
    for (size_t i = 0; i < C.size(); ++i) C[i] = keyed[i].second;
}
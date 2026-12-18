#include "instance_gen.hpp"
#include "types.hpp"
#include <algorithm>
#include <queue>
#include <stdexcept>

// Label every free vertex with the id of its connected component.
static std::vector<int> components(const Graph& g){
    std::vector<int> comp(g.size(), NIL);
    int next_id = 0;
    for (int s = 0; s < g.size(); ++s){
        if (!g.is_free(s) || comp[s] != NIL) continue;
        std::queue<int> q;
        comp[s] = next_id;
        q.push(s);
        while (!q.empty()){
            int u = q.front(); q.pop();
            for (int w : g.neighbours[u]){
                if (comp[w] != NIL) continue;
                comp[w] = next_id;
                q.push(w);
            }
        }
        ++next_id;
    }
    return comp;
}

Instance random_instance(const Graph& g, int k, std::mt19937& rng){
    std::vector<int> comp = components(g);

    std::vector<int> cells;
    for (int v = 0; v < g.size(); ++v) if (g.is_free(v)) cells.push_back(v);
    if ((int)cells.size() < k) throw std::runtime_error("map has fewer free cells than agents");

    std::vector<int> starts_pool = cells, goals_pool = cells;
    std::shuffle(starts_pool.begin(), starts_pool.end(), rng);
    std::shuffle(goals_pool.begin(), goals_pool.end(), rng);

    std::vector<char> goal_used(g.size(), 0);
    Instance ins;
    for (int s : starts_pool){
        if ((int)ins.starts.size() == k) break;
        for (int t : goals_pool){
            if (goal_used[t] || comp[t] != comp[s]) continue;
            goal_used[t] = 1;
            ins.starts.push_back(s);
            ins.goals.push_back(t);
            ins.optimal.push_back(-1);
            break;
        }
    }
    if ((int)ins.starts.size() < k) throw std::runtime_error("could not place all agents");
    return ins;
}
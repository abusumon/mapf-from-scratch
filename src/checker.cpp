#include "checker.hpp"
#include<algorithm>
using namespace std;

string check_solution(const Graph& g, const Instance& ins, const Solution& sol){
    if (sol.empty()) return "empty solution";
    if (sol.front() != ins.starts) return "first config is not the starts";
    int k = ins.starts.size();

    vector<int> who(g.size(), -1);
    for (size_t t = 0; t < sol.size();  ++t){
        for (int i = 0; i < k; ++i){
            int v = sol[t][i];
            if (who[v] != -1)
                return "vertex conflict at t=" + to_string(t) + " between agents " + to_string(who[v]) + " and " + to_string(i);
            who[v] = i;
        }
        for (int i = 0; i < k; ++i) who[sol[t][i]] = -1;
    }
    for (size_t t = 0; t + 1 < sol.size(); ++t){
        for (int i = 0; i < k; ++i){
            int u = sol[t][i], v = sol[t+1][i];
            if (u == v) continue;
            const auto& nb = g.neighbours[u];
            if (find(nb.begin(), nb.end(), v) == nb.end())
                return "agent " + to_string(i) + " jumps at t=" + to_string(t);
        }
        for (int i = 0; i < k; ++i) who[sol[t][i]] = i;
        for (int i = 0; i < k; ++i){
            int u = sol[t][i], v = sol[t+1][i];
            int j = who[v];
            if (u != v && j != -1 && j != i && sol[t+1][j] == u)
                return "swap conflict at t=" + to_string(t) + " between agents " + to_string(i) + " and " + to_string(j);
        }
        for (int i = 0; i < k; ++i) who[sol[t][i]] = -1;
    }
    if (sol.back() != ins.goals) return "last config is not the goals";
    return "";
}

int sum_of_costs(const Instance& ins, const Solution& sol){
    int soc = 0;
    for(size_t i = 0; i < ins.goals.size(); ++i){
        for(int t = (int)sol.size() - 1; t >= 0; --t){
            if(sol[t][i] != ins.goals[i]){
                soc += t+1;
                break;
            }else{
                soc += 0;
            }
        }
    }
    return soc;
}
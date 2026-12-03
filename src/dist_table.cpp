#include "dist_table.hpp"
#include<queue>
using namespace std;

DistTable build_dist_table(const Graph& g, const Instance& ins){
    DistTable dt;
    int k = ins.goals.size();
    dt.d.assign(k, vector<int>(g.size(), INF));

    for (int i = 0; i < k; ++i){
        vector<int>& dist = dt.d[i];
        queue<int> q;
        dist[ins.goals[i]] = 0;
        q.push(ins.goals[i]);
        while (!q.empty()){
            int v = q.front(); q.pop();
            for (int u : g.neighbours[v]){
                if(dist[u] == INF){
                    dist[u] = dist[v] + 1;
                    q.push(u);
                }
            }
        }
    }
    return dt;
}
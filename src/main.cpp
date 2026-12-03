#include "graph.hpp"
#include "dist_table.hpp"
#include "checker.hpp"
#include<iostream>

using namespace std;

int main(int argc, char* argv[]){
    Graph g = load_map(argv[1]);
    Instance ins = load_scen(argv[2], g, 5);

    int free_count = 0;
    for (int v = 0; v < g.size(); ++v) free_count += g.is_free(v);
    cout << g.width << " x " << g.height << ", free: " << free_count << endl;

    for (int i = 0; i < 5; ++i) 
        cout << "agent " << i << ": (" << g.x_of(ins.starts[i]) << "," << g.y_of(ins.starts[i]) << ") -> (" << g.x_of(ins.goals[i]) << "," << g.y_of(ins.goals[i]) << ")\n";

    DistTable dt = build_dist_table(g, ins);
    for (int i = 0; i < 5; ++i){
        cout << "agent " << i << ": bfs " << dt.get(i, ins.starts[i]) << ", scen optimal " << ins.optimal[i] << endl;
    }

    Solution bad = {ins.starts, ins.starts};
    cout << "check: " << check_solution(g, ins, bad) << endl;
}

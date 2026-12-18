#include "graph.hpp"
#include "pibt.hpp"
#include "features.hpp"
#include <iostream>

int main(){
    Graph g = load_map("maps/t.map");
    Instance ins = load_scen("scen/t.scen", g, 2);
    PIBT solver(g, ins, 0);

    for (int a = 0; a < (int)ins.starts.size(); ++a){
        int from = solver.Q_from[a];
        std::vector<int> C = g.neighbours[from];
        C.push_back(from);
        MoveContext ctx{a, from, solver.dist.d[a], solver.occupied_now, g, solver.priority, ins.goals};

        std::cout << "agent " << a << " at (" << g.x_of(from) << "," << g.y_of(from) << ")\n";
        for (int v : C){
            Features f = compute_features(ctx, v);
            std::cout << "  -> (" << g.x_of(v) << "," << g.y_of(v) << "):";
            for (double x : f) std::cout << " " << x;
            std::cout << "\n";
        }
    }
}
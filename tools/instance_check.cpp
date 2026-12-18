#include "graph.hpp"
#include "instance_gen.hpp"
#include "dist_table.hpp"
#include "lacam.hpp"
#include "checker.hpp"
#include <iostream>
#include <set>

int main(){
    Graph g = load_map("maps/warehouse-20-40-10-2-1.map");
    std::mt19937 rng(12345);

    for (int r = 0; r < 3; ++r){
        Instance ins = random_instance(g, 200, rng);
        DistTable d = build_dist_table(g, ins);

        std::set<int> s(ins.starts.begin(), ins.starts.end());
        std::set<int> t(ins.goals.begin(), ins.goals.end());
        bool reachable = true;
        for (int a = 0; a < 200; ++a) if (d.get(a, ins.starts[a]) >= INF) reachable = false;

        LaCAM L(g, ins, r);
        Solution sol;
        bool ok = L.solve(sol, 10000);

        std::cout << "instance " << r
                  << "  starts distinct=" << (s.size() == 200)
                  << "  goals distinct=" << (t.size() == 200)
                  << "  reachable=" << reachable
                  << "  first start=" << ins.starts[0] << " goal=" << ins.goals[0]
                  << "  lacam=" << L.status
                  << "  valid=" << (ok ? check_solution(g, ins, sol).empty() : false) << "\n";
    }
}
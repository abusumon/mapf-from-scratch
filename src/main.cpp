#include "graph.hpp"
#include "dist_table.hpp"
#include "checker.hpp"
#include "pibt.hpp"
#include <iostream>

using namespace std;

int main(int argc, char* argv[]){
    Graph r = load_map("maps/test-ring.map");

    Instance swap_ins;
    swap_ins.starts = {r.id(0,0), r.id(1,0)};
    swap_ins.goals  = {r.id(1,0), r.id(0,0)};
    Solution swap_sol = {swap_ins.starts, swap_ins.goals};
    cout << "swap test: " << check_solution(r, swap_ins, swap_sol) << endl;

    Instance vtx_ins;
    vtx_ins.starts = {r.id(0,0), r.id(2,0)};
    vtx_ins.goals  = {r.id(1,0), r.id(1,0)};
    Solution vtx_sol = {vtx_ins.starts, vtx_ins.goals};
    cout << "vertex test: " << check_solution(r, vtx_ins, vtx_sol) << endl;

    Instance p_ins;
    p_ins.starts = {r.id(0, 0), r.id(2, 0)};
    p_ins.goals = {r.id(2, 0), r.id(0, 0)};

    Solution p_sol;
    bool ok = pibt(r, p_ins, p_sol, 20);

    cout << "pibt reached goals: " << ok << ", timesteps: " << p_sol.size() - 1 << endl;
    cout << "pibt valid: " << check_solution(r, p_ins, p_sol) << endl;

    Graph g = load_map("maps/random-32-32-10.map");
    for (int k : {10, 50, 100, 200}){
        Instance ins = load_scen("scen/random-32-32-10-random-1.scen", g, k);
        Solution sol;
        bool solved = pibt(g, ins, sol, 1000);
        cout << "agents=" << k
             << " solved=" << solved
             << " timesteps=" << sol.size() - 1
             << " check='" << check_solution(g, ins, sol) << "'" << endl;
    }
}
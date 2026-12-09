#include "graph.hpp"
#include "checker.hpp"
#include "pibt.hpp"
#include "lacam.hpp"
#include "solution_io.hpp"
#include <iostream>
#include <chrono>
#include <fstream>

using namespace std;

int main(){

    {
        // const int K = 3;
        // Graph g = load_map("maps/tiny-pocket.map");
        // Instance ins = load_scen("scen/tiny-pocket.scen", g, K);

        const int K = 2;
        Graph g = load_map("maps/t.map");
        Instance ins = load_scen("scen/t.scen", g, K);

        Solution sol_p;
        bool ok_p = pibt(g, ins, sol_p, 1000, 1);
        cout << "pibt solved:  " << ok_p << "\n";

        LaCAM solver(g, ins);
        Solution sol;
        bool ok = solver.solve(sol, 5000);
        cout << "lacam solved: " << ok << "\n";
        string err = check_solution(g, ins, sol);
        cout << "valid: " << (err.empty() ? "yes" : err) << "\n";
        for (size_t t = 0; t < sol.size(); ++t){
            cout << "t=" << t << ":";
            for (int v : sol[t]) cout << " " << v;
            cout << "\n";
        }
        return 0;
    }

    ofstream csv("results/v2_tiebreak.csv");
    csv << "map,scen,agents,success,valid,soc,makespan,runtime_ms\n";

    vector<string> maps = {"random-32-32-10", "random-64-64-20", "warehouse-20-40-10-2-1", "warehouse-20-40-10-2-2"};
    vector<int> counts = {25, 50, 100, 200, 400};

    for (const string& m : maps){
        Graph g = load_map("maps/" + m + ".map");

        for (int s = 1; s <= 10; ++s){
            string scen = "scen/" + m + "-random-" + to_string(s) + ".scen";
            for (int k : counts){
                Instance ins;
                try{
                    ins = load_scen(scen, g, k);
                }catch(const exception& e){
                    break;
                }
                Solution sol;
                auto t_0 = chrono::steady_clock::now();
                bool solved = pibt(g, ins, sol, 1000, s);
                auto t_1 = chrono::steady_clock::now();
                double ms = chrono::duration<double, milli>(t_1 - t_0).count();

                string err = check_solution(g, ins, sol);
                bool valid = err.empty() || (!solved && err == "last config is not the goals");
                bool success = solved && valid;

                int soc = success ? sum_of_costs(ins, sol) : -1;
                int makespan = success ? (int)sol.size() - 1 : -1;
                csv << m << "," << s << "," << k << "," << success << "," << valid << "," << soc << "," << makespan << "," << ms << "\n";

                if (!success){
                    write_solution("results/fails/fail_" + m + "_s" + to_string(s) + "_k" + to_string(k) + ".txt", m + ".map", g, ins, sol, solved);
                }
            }
        }
    }
}
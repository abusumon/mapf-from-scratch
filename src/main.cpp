#include "graph.hpp"
#include "checker.hpp"
#include "pibt.hpp"
#include "lacam.hpp"
#include "solution_io.hpp"
#include <iostream>
#include <chrono>
#include <fstream>
#include <filesystem>

using namespace std;

int main(){
    std::filesystem::create_directories("results/fails");
    ofstream csv("results/v5_lacam_tiebreak.csv");
    csv << "solver,map,scen,agents,success,valid,status,soc,makespan,runtime_ms\n";

    vector<string> maps = {"random-32-32-10", "random-64-64-20", "warehouse-20-40-10-2-1", "warehouse-20-40-10-2-2"};
    vector<int> counts = {25, 50, 100, 200, 400};
    vector<string> solvers = {"pibt", "lacam", "lacam_ri"};
    const double LACAM_LIMIT_MS = 10000;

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

                for (const string& solver : solvers){
                    Solution sol;
                    bool solved;
                    string status;
                    auto t_0 = chrono::steady_clock::now();
                    if (solver == "pibt"){
                        solved = pibt(g, ins, sol, 1000, s);
                        status = solved ? "solved" : "fail";
                    } else {
                        LaCAM L(g, ins, s);
                        L.reinsert = (solver == "lacam_ri");
                        solved = L.solve(sol, LACAM_LIMIT_MS);
                        status = L.status;
                    }
                    auto t_1 = chrono::steady_clock::now();
                    double ms = chrono::duration<double, milli>(t_1 - t_0).count();

                    bool valid;
                    if (solver == "pibt"){
                        string err = check_solution(g, ins, sol);
                        valid = err.empty() || (!solved && err == "last config is not the goals");
                    } else {
                        valid = solved ? check_solution(g, ins, sol).empty() : true;
                    }
                    bool success = solved && valid;

                    int soc = success ? sum_of_costs(ins, sol) : -1;
                    int makespan = success ? (int)sol.size() - 1 : -1;
                    csv << solver << "," << m << "," << s << "," << k << "," << success << "," << valid << "," << status << "," << soc << "," << makespan << "," << ms << endl;
                    cout << solver << " " << m << " s" << s << " k" << k << " " << status << " valid=" << valid << " " << (int)ms << "ms" << endl;

                    if (!success && solver == "pibt"){
                        write_solution("results/fails/fail_" + m + "_s" + to_string(s) + "_k" + to_string(k) + ".txt", m + ".map", g, ins, sol, solved);
                    }
                }
            }
        }
    }
}
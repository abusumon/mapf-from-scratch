#include "graph.hpp"
#include "checker.hpp"
#include "pibt.hpp"
#include "lacam.hpp"
#include "solution_io.hpp"
#include "linear_order.hpp"

#include <iostream>
#include <chrono>
#include <fstream>
#include <filesystem>
#include <sstream>

using namespace std;

struct Args {
    string out = "results/run.csv";
    vector<string> solvers = {"pibt", "lacam", "lacam_ri"};
    vector<string> maps = {"random-32-32-10", "random-64-64-20",
                           "warehouse-20-40-10-2-1", "warehouse-20-40-10-2-2"};
    vector<int> agents = {25, 50, 100, 200, 400};
    int n_scens = 10;
    int n_seeds = 1;
    double limit_ms = 10000;
    bool force = false;
    long long budget = -1;
    bool use_weights = false;
    Weights weights{};
};

static vector<string> split(const string& s, char sep){
    vector<string> parts;
    stringstream ss(s);
    string item;
    while (getline(ss, item, sep)) if (!item.empty()) parts.push_back(item);
    return parts;
}

static void usage(){
    cerr << "usage: ./mapf [--out FILE] [--solvers pibt,lacam,lacam_ri] [--maps m1,m2]\n"
            "              [--agents 25,50] [--scens N] [--seeds N] [--limit MS] [--force]\n"
            "              [--agents 25,50] [--scens N] [--seeds N] [--limit MS] [--force]\n"
            "              [--weights w0,w1,w2,w3,w4,w5,w6,w7]\n"
            "              [--weights w0,w1,w2,w3,w4,w5,w6,w7] [--budget GEN_CALLS]\n";;
}

static Args parse_args(int argc, char** argv){
    Args a;
    for (int i = 1; i < argc; ++i){
        string key = argv[i];
        auto value = [&]() -> string {
            if (i + 1 >= argc){ cerr << "missing value for " << key << "\n"; usage(); exit(1); }
            return argv[++i];
        };
        if      (key == "--out")     a.out = value();
        else if (key == "--solvers") a.solvers = split(value(), ',');
        else if (key == "--maps")    a.maps = split(value(), ',');
        else if (key == "--agents"){ a.agents.clear(); for (auto& x : split(value(), ',')) a.agents.push_back(stoi(x)); }
        else if (key == "--scens")   a.n_scens = stoi(value());
        else if (key == "--seeds")   a.n_seeds = stoi(value());
        else if (key == "--limit")   a.limit_ms = stod(value());
        else if (key == "--force")   a.force = true;
        else if (key == "--budget") a.budget = stoll(value());
        else if (key == "--weights"){
            vector<string> parts = split(value(), ',');
            if ((int)parts.size() != N_FEATURES) { cerr << "--weights needs " << N_FEATURES << " numbers\n"; exit(1);}
            for (int j = 0; j < N_FEATURES; ++j) a.weights[j] = stod(parts[j]);
            a.use_weights = true;
        }
        else { cerr << "unknown option " << key << "\n"; usage(); exit(1); }
    }
    return a;
}

int main(int argc, char** argv){
    Args a = parse_args(argc, argv);

    if (filesystem::exists(a.out) && !a.force){
        cerr << a.out << " already exists; use --force to overwrite\n";
        return 1;
    }
    filesystem::create_directories("results/fails");

    ofstream csv(a.out);
    LinearOrder linear;
    linear.w = a.weights;
    MoveOrder* mover = a.use_weights ? &linear : nullptr;
    csv << "solver,map,scen,agents,seed,success,valid,status,soc,makespan,runtime_ms,"
           "hnodes,lnodes,gen_calls,gen_fails\n";

    for (const string& m : a.maps){
        Graph g = load_map("maps/" + m + ".map");

        for (int s = 1; s <= a.n_scens; ++s){
            string scen = "scen/" + m + "-random-" + to_string(s) + ".scen";
            for (int k : a.agents){
                Instance ins;
                try{
                    ins = load_scen(scen, g, k);
                }catch(const exception& e){
                    break;
                }

                for (int r = 0; r < a.n_seeds; ++r){
                    int seed = 1000 * s + r;   // different seed for every (scen, run)

                    for (const string& solver : a.solvers){
                        Solution sol;
                        bool solved;
                        string status;
                        long long hnodes = -1, lnodes = -1, gen_calls = -1, gen_fails = -1;

                        auto t_0 = chrono::steady_clock::now();
                        if (solver == "pibt"){
                            solved = pibt(g, ins, sol, 1000, seed, mover);
                            status = solved ? "solved" : "fail";
                        } else if (solver == "lacam" || solver == "lacam_ri"){
                            LaCAM L(g, ins, seed);
                            L.reinsert = (solver == "lacam_ri");
                            if (mover != nullptr) L.mover = mover;
                            L.max_gen_calls = a.budget;
                            solved = L.solve(sol, a.limit_ms);
                            status = L.status;
                            hnodes = L.n_hnodes; lnodes = L.n_lnodes;
                            gen_calls = L.n_gen_calls; gen_fails = L.n_gen_fails;
                        } else {
                            cerr << "unknown solver " << solver << "\n";
                            return 1;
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
                        csv << solver << "," << m << "," << s << "," << k << "," << seed << ","
                            << success << "," << valid << "," << status << "," << soc << ","
                            << makespan << "," << ms << ","
                            << hnodes << "," << lnodes << "," << gen_calls << "," << gen_fails << endl;
                        cout << solver << " " << m << " s" << s << " k" << k << " seed" << seed << " "
                             << status << " valid=" << valid << " " << (int)ms << "ms" << endl;

                        if (!success && solver == "pibt"){
                            write_solution("results/fails/fail_" + m + "_s" + to_string(s) + "_k" + to_string(k)
                                           + "_seed" + to_string(seed) + ".txt",
                                           m + ".map", g, ins, sol, solved);
                        }
                    }
                }
            }
        }
    }
}
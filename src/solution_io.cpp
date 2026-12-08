#include "solution_io.hpp"
#include <fstream>
#include <stdexcept>

static void write_config(std::ofstream& out, const Graph& g, const Config& c){
    for (int v : c) out << "(" << g.x_of(v) << "," << g.y_of(v) << "),";
    out << "\n";
}

void write_solution(const std::string& path, const std::string& map_file,
                    const Graph& g, const Instance& ins,
                    const Solution& sol, bool solved){
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write: " + path);

    out << "map_file=" << map_file << "\n";
    out << "agents=" << ins.starts.size() << "\n";
    out << "solved=" << solved << "\n";
    out << "makespan=" << sol.size() - 1 << "\n";
    out << "starts=";  write_config(out, g, ins.starts);
    out << "goals=";   write_config(out, g, ins.goals);
    out << "solution=\n";
    for (size_t t = 0; t < sol.size(); ++t){
        out << t << ":";
        write_config(out, g, sol[t]);
    }
}
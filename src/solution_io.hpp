#pragma once
#include <string>
#include "graph.hpp"
#include "types.hpp"

void write_solution(const std::string& path, const std::string& map_file,
                    const Graph& g, const Instance& ins,
                    const Solution& sol, bool solved);
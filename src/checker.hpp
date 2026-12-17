#pragma once
#include<string>
#include<vector>
#include "graph.hpp"
#include "types.hpp"

std::string check_solution(const Graph& g, const Instance& ins, const Solution& sol);
int sum_of_costs(const Instance& ins, const Solution& sol);
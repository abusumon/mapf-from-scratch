#pragma once
#include<string>
#include<vector>
#include "graph.hpp"

using namespace std;
using Config = vector<int>;
using Solution = vector<Config>;

string check_solution(const Graph& g, const Instance& ins, const Solution& sol);
int sum_of_costs(const Instance& ins, const Solution& sol);
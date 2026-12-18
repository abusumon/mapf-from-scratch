#pragma once 
#include<array>
#include "move_order.hpp"

constexpr int N_FEATURES = 8;
using Features = std::array<double, N_FEATURES>;

Features compute_features(const MoveContext& ctx, int v);
using Weights = std::array<double, N_FEATURES>;
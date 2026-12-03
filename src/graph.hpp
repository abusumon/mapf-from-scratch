#pragma once
#include<string>
#include<vector>
using namespace std;

struct Graph{
    int width = 0;
    int height = 0;

    vector<char> free_cell;
    vector<vector<int>> neighbours;

    int size() const {
        return width * height;
    }
    int id(int x, int y) const {
        return y * width + x;
    }
    int x_of(int v) const {
        return v % width;
    }
    int y_of(int v) const {
        return v / width;
    }

    bool is_free(int v) const {
        return free_cell[v] == 1;
    }
    bool inside(int x, int y) const {
        return x >= 0 && x < width && y >= 0 && y < height;
    }
};

struct Instance{
    vector<int> starts;
    vector<int> goals;
    vector<double> optimal;
};

Graph load_map(const string& path);
Instance load_scen(const string& path, const Graph& g, int k);
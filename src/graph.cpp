#include "graph.hpp"
#include<fstream>
#include<stdexcept>
using namespace std;

Graph load_map(const string& path){
    Graph g;
    ifstream file(path);
    if (!file) throw runtime_error("cannot open map: " + path);

    string key;
    // storing height and width in g and every other in skip variable
    while(file >> key && key != "map"){
        if (key == "height") file >> g.height;
        else if (key == "width") file >> g.width;
        else {
            string skip;
            file >> skip;
        }
    }
    g.free_cell.assign(g.size(), 0);
    for (int y = 0; y < g.height; ++y){
        string row;
        file >> row;
        for (int x = 0; x < g.width; ++x){
            char c = row[x];
            if (c == '.' || c == 'G' || c == 'S') g.free_cell[g.id(x, y)] = 1; // common free_cell symbols
        }
    }

    g.neighbours.assign(g.size(), {});
    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};
    for (int v = 0; v < g.size(); ++v){
        if (!g.is_free(v)) continue;
        int x = g.x_of(v), y = g.y_of(v);
        for (int d = 0; d < 4; ++d){
            int nx = x + dx[d], ny = y + dy[d];
            if (g.inside(nx, ny) && g.is_free(g.id(nx, ny)))
                g.neighbours[v].push_back(g.id(nx, ny));
        }
    }
    return g;
}

Instance load_scen(const string& path, const Graph& g, int k){
    Instance ins;
    ifstream file(path);
    if (!file) throw runtime_error("cannot open scen: " + path);
    string line;
    getline(file, line);

    for (int i = 0; i < k; ++i){
        int bucket, w, h, sx, sy, gx, gy;
        string map_name;
        double opt;
        if (!(file >> bucket >> map_name >> w >> h >> sx >> sy >> gx >> gy >> opt))
            throw runtime_error("scen has fewer than k agents: " + path);
        int s = g.id(sx, sy), t = g.id(gx, gy);
        if (!g.is_free(s) || !g.is_free(t))
            throw runtime_error("start or goal on a blocked cell");
        ins.starts.push_back(s);
        ins.goals.push_back(t);
        ins.optimal.push_back(opt);
    }
    return ins;
}
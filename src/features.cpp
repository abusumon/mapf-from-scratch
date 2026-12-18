#include "features.hpp"

Features compute_features(const MoveContext& ctx, int v){
    Features f{};
    
    int me = ctx.agent;
    int ak = ctx.occupied_now[v];
    bool other_here = (ak != NIL && ak != me);

    f[0] = ctx.dist_to_goal[v] - ctx.dist_to_goal[ctx.from];
    f[1] = (v == ctx.from) ? 1.0 : 0.0;
    f[2] = other_here ? 1.0 : 0.0;
    f[3] = (other_here && ctx.priority[ak] > ctx.priority[me]) ? 1.0 : 0.0;
    f[4] = (other_here && ctx.goals[ak] == v) ? 1.0 : 0.0;
    f[5] = ctx.G.neighbours[v].size() / 4.0;

    int busy = 0;
    for (int u : ctx.G.neighbours[v]){
        int a = ctx.occupied_now[u];
        if (a != NIL && a != me) ++busy;
    }
    f[6] = busy / 4.0;
    f[7] = 1.0;
    return f;
}
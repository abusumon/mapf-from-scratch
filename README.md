# mapf-from-scratch

C++ implementations of two multi-agent pathfinding (MAPF) algorithms, written from their papers:

- **PIBT**: Okumura et al., "Priority Inheritance with Backtracking for Iterative Multi-agent Path Finding", AIJ 2022
- **LaCAM**: Okumura, "LaCAM: Search-Based Algorithm for Quick Multi-Agent Pathfinding", AAAI 2023

I wrote this to understand both algorithms properly, including where each one fails.

## What's here

| File | Contents |
|---|---|
| `src/graph.*` | MovingAI `.map` / `.scen` loader, 4-connected grid |
| `src/checker.*` | Solution checker: starts, goals, moves, vertex and swap conflicts |
| `src/pibt.*` | PIBT |
| `src/lacam.*` | LaCAM (Algorithm 1) with PIBT as the configuration generator |
| `src/main.cpp` | Benchmark: PIBT vs LaCAM vs LaCAM with reinsert |

LaCAM details: depth-first high-level search with an `Explored` hash table, breadth-first constraint tree, PIBT priorities carried across high-level nodes, random tie-breaking among equal-distance moves, optional reinsert (paper §3.3), 10 s time limit.

## Small examples

| Instance | PIBT | LaCAM |
|---|---|---|
| T-shaped map from Fig. 1 of the LaCAM paper | loops forever | solved in 4 steps (one agent waits in the side pocket) |
| Small pocket map, 3 agents (unsolvable) | loops forever | reports that no solution exists |

## Benchmark

4 MovingAI maps × 10 random scenarios × {25, 50, 100, 200, 400} agents, 10 s limit per run. Every returned solution passed the checker. Number solved out of 10:

| Map | Agents | PIBT | LaCAM | LaCAM + reinsert |
|---|---|---|---|---|
| random-32-32-10 | 400 | 1 | 10 | 10 |
| random-64-64-20 | 400 | 2 | 10 | 10 |
| warehouse-20-40-10-2-1 | 200 | 5 | 8 | 6 |
| warehouse-20-40-10-2-1 | 400 | 0 | 2 | 0 |
| warehouse-20-40-10-2-2 | 400 | 10 | 10 | 10 |
| **All 200 runs** | | **162** | **187** | **184** |

Full results: `results/v5_lacam_tiebreak.csv`.
![Success rate by map and number of agents](results/v5_success_rate.png)

## Observations

- LaCAM solves many instances that PIBT cannot, especially dense ones.
- The warehouse map with width-1 corridors (2-1) is much harder than the width-2 version (2-2), as reported in the LaCAM paper (§4.4).
- My first LaCAM version broke ties between equal-distance moves deterministically. It failed every 400-agent instance on warehouse-2-2, which PIBT alone solves, because the search kept generating new configurations without making progress. Random tie-breaking fixed this (0/10 → 10/10). Earlier results: `results/v3_lacam.csv`.
- Reinsert did not improve success rate in my runs. I have not yet compared solution cost, which is what the paper reports reinsert improves.

## Build and run

```bash
g++ -std=c++17 -O2 src/*.cpp -o mapf
./mapf
```

Maps and scenarios are from the MovingAI MAPF benchmark (https://movingai.com/benchmarks/mapf.html), placed in `maps/` and `scen/`.

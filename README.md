# mapf-from-scratch

My own C++ implementation of PIBT (Priority Inheritance with Backtracking) for multi-agent pathfinding, written from the paper to learn how the algorithm works. It is tested on standard MovingAI benchmark maps. LaCAM is the next step.

## Build and run

Run from the repository root (the program reads `maps/` and `scen/` with relative paths):

```bash
mkdir -p results/fails
g++ -O2 -std=c++17 src/main.cpp src/graph.cpp src/pibt.cpp src/checker.cpp src/solution_io.cpp -o bench
./bench
```

This writes one CSV row per run to `results/`, and saves the full trajectory of every failed run to `results/fails/`. The summary tables and plots come from `scripts/summarize.ipynb`.

## Layout

| Path | Contents |
|---|---|
| `src/graph.*` | Map and scenario loading (4-connected grid) |
| `src/pibt.*` | PIBT solver |
| `src/checker.*` | Solution checker and sum-of-costs |
| `src/solution_io.*` | Writes trajectories to text files |
| `src/main.cpp` | Benchmark runner |
| `maps/`, `scen/` | MovingAI benchmark maps and random scenarios |
| `results/` | CSV results and plots |
| `scripts/summarize.ipynb` | Analysis notebook |

## Setup

- Maps: random-32-32-10, random-64-64-20, warehouse-20-40-10-2-1, warehouse-20-40-10-2-2
- Scenarios 1 to 10 for each map; a run with k agents uses the first k lines of the scenario file
- Agent counts: 25, 50, 100, 200, 400
- A run succeeds if every agent is at its goal within 1000 timesteps and the checker accepts the solution
- The checker rejects vertex conflicts, swap conflicts, moves to non-neighbouring cells, and wrong start or goal configurations. No run in either result file failed this check.
- Each run is seeded with its scenario number, so rerunning gives the same CSV
- SoC (sum of costs) counts, for each agent, the timestep of its final arrival at its goal
- Runtime is wall-clock time of the solver call, including building the BFS distance tables, compiled with `-O2` and run under WSL on my laptop

## Results

10 runs per row. SoC, makespan and runtime are averaged over successful runs only.

| map | agents | success rate | SoC | makespan | runtime (ms) |
|:--|--:|--:|--:|--:|--:|
| random-32-32-10 | 25 | 1.0 | 595 | 48 | 1.2 |
| random-32-32-10 | 50 | 1.0 | 1261 | 49 | 2.4 |
| random-32-32-10 | 100 | 1.0 | 2836 | 55 | 4.4 |
| random-32-32-10 | 200 | 0.9 | 6741 | 64 | 10.1 |
| random-32-32-10 | 400 | 0.1 | 20034 | 75 | 25.1 |
| random-64-64-20 | 25 | 1.0 | 1159 | 84 | 3.4 |
| random-64-64-20 | 50 | 1.0 | 2354 | 92 | 6.8 |
| random-64-64-20 | 100 | 1.0 | 5042 | 100 | 12.8 |
| random-64-64-20 | 200 | 0.8 | 10860 | 106 | 25.9 |
| random-64-64-20 | 400 | 0.2 | 25644 | 114 | 45.0 |
| warehouse-20-40-10-2-1 | 25 | 1.0 | 4689 | 343 | 14.3 |
| warehouse-20-40-10-2-1 | 50 | 0.9 | 8864 | 374 | 26.2 |
| warehouse-20-40-10-2-1 | 100 | 0.8 | 18277 | 376 | 52.6 |
| warehouse-20-40-10-2-1 | 200 | 0.5 | 41153 | 418 | 114.7 |
| warehouse-20-40-10-2-1 | 400 | 0.0 | n/a | n/a | n/a |
| warehouse-20-40-10-2-2 | 25 | 1.0 | 4328 | 390 | 23.2 |
| warehouse-20-40-10-2-2 | 50 | 1.0 | 9370 | 417 | 41.9 |
| warehouse-20-40-10-2-2 | 100 | 1.0 | 19778 | 428 | 80.0 |
| warehouse-20-40-10-2-2 | 200 | 1.0 | 41894 | 440 | 172.1 |
| warehouse-20-40-10-2-2 | 400 | 1.0 | 87034 | 456 | 347.1 |

![Success rate](results/success_rate.png)

## What I found

### Tie-breaking changed the success rate a lot

My first version sorted each agent's candidate cells only by distance to the goal. When two cells were equally close, the order of the neighbour list decided, so agents broke ties the same way every time. It failed at 100 agents on random-32-32-10 in all 10 scenarios.

The results did not match the PIBT paper, so I went back to it. Appendix B lists three rules for sorting candidates: distance to the goal, then cells that are currently unoccupied (to avoid needless priority inheritance), then a random value. Adding the second and third rules gave these results (successful runs out of 10):

| map | agents | v1: distance only | v2: Appendix B rules |
|:--|--:|--:|--:|
| random-32-32-10 | 100 | 0 | 10 |
| random-32-32-10 | 200 | 0 | 9 |
| random-64-64-20 | 200 | 1 | 8 |
| warehouse-20-40-10-2-1 | 100 | 2 | 8 |
| warehouse-20-40-10-2-2 | 200 | 0 | 10 |
| warehouse-20-40-10-2-2 | 400 | 0 | 10 |

![v1 vs v2](results/tiebreak_comparison.png)

### Narrow aisles are where PIBT struggles

The two warehouse maps have the same layout. The aisles in warehouse-20-40-10-2-2 are two cells wide, and in warehouse-20-40-10-2-1 they are one cell wide. With 400 agents, PIBT solved all 10 scenarios on the wider map and none on the narrower one.

In a one-cell aisle, two agents going opposite ways cannot pass each other: one has to back up to the nearest gap between shelves. PIBT plans one step at a time, so it never plans that retreat ahead of time. Its priority inheritance can push an agent backwards, but with many agents in the same aisle the pushes chain into other agents, and agents shuffle back and forth until the step limit runs out. LaCAM addresses this by searching over whole configurations, with PIBT generating successors.

## Notes

- `results/v1_dist_only.csv` was produced before I fixed a bug in sum-of-costs, so only its success column is valid. `results/v2_tiebreak.csv` is correct throughout.
- PIBT is incomplete: a failed run does not mean the instance has no solution.

## Next

- Implement LaCAM, using this PIBT as its successor generator, and compare on the same benchmark
- Look at the failed warehouse-20-40-10-2-1 runs in detail to see where agents get stuck

## References

- K. Okumura, M. Machida, X. Défago, Y. Tamura. Priority Inheritance with Backtracking for Iterative Multi-agent Path Finding. Artificial Intelligence, 2022. [arXiv:1901.11282](https://arxiv.org/abs/1901.11282)
- K. Okumura. LaCAM: Search-Based Algorithm for Quick Multi-Agent Pathfinding. AAAI 2023.
- R. Stern et al. Multi-Agent Pathfinding: Definitions, Variants, and Benchmarks. SoCS 2019. Maps and scenarios from the [MovingAI MAPF benchmark](https://movingai.com/benchmarks/mapf.html).
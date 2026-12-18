import sys
import pandas as pd

base = pd.read_csv(sys.argv[1])
cand = pd.read_csv(sys.argv[2])
keys = ["map", "agents", "scen", "seed"]
m = base.merge(cand, on=keys, suffixes=("_b", "_c"))

for (mp, k), g in m.groupby(["map", "agents"]):
    both = g[(g.success_b == 1) & (g.success_c == 1)]
    ratio = (both.gen_calls_c / both.gen_calls_b).median() if len(both) else float("nan")
    better = (both.gen_calls_c < both.gen_calls_b).sum()
    worse = (both.gen_calls_c > both.gen_calls_b).sum()
    print(f"{mp:24s} k={k:3d}  solved {g.success_b.sum():2d} -> {g.success_c.sum():2d} of {len(g)}"
          f"  | both solved {len(both):2d}: median calls ratio {ratio:.2f},"
          f" fewer calls {better}, more calls {worse}")

ms_b = base.runtime_ms.sum() / base.gen_calls.sum()
ms_c = cand.runtime_ms.sum() / cand.gen_calls.sum()
print(f"time per generator call: {ms_b:.3f} ms -> {ms_c:.3f} ms")
# Code origin and changes

## Source we adapted

**Alessandro Sestini (SestoAle), Parallel-K-Means**

- Repository: https://github.com/SestoAle/Parallel-K-Means
- Exact commit: `6ae0f099f20244f539d0e916943fd5f1f724e26e`
- Source: https://github.com/SestoAle/Parallel-K-Means/tree/6ae0f099f20244f539d0e916943fd5f1f724e26e
- Licence: MIT, copyright (c) 2019 SestoAle.
- The original `main_parallel.cpp`, `Cluster.h`, `Point.h` and `LICENSE` are
  retained unchanged in `third_party/Parallel-K-Means/` for comparison.
  Those reference files are not compiled. Our adapted files are `src/` and `include/`.

## What was reused and modified

| Upstream part | Adapted project part | Changes |
|---|---|---|
| `Cluster.h`: accumulate coordinates/count, then update the mean | `include/cluster.hpp`, class `Cluster` | Generalized two coordinates to a feature vector; private worker totals replace shared atomics; added merge reduction; empty clusters retain their centre; update returns movement magnitude. |
| `main_parallel.cpp`: `compute_distance`, nearest-cluster search and static OpenMP loop | `src/kmeans.cpp`, `KMeans::nearest_centre` and `KMeans::fit` | Squared distance over all features; configurable workers; sequential branch uses the same calculation; local cluster accumulators. |
| `main_parallel.cpp`: repeated assignment and `update_clusters` | `KMeans::fit` | Tracks movement of all centres, rather than only the last update; adds tolerance and iteration cap; seeded initial input rows; final labels and inertia are recomputed. |
| `Point.h`: fixed x/y point representation | `Point` type alias in `include/kmeans.hpp` | Replaced by `vector<double>` to accept any CSV feature count; labels are stored separately. The original Point class is not used. |

## Additions made for this assignment

- `KMeans` class owns configuration; `Cluster` encapsulates totals and centre updates.
- Explicit `using std::name` declarations in source files; no `using namespace std`.
- CSV validation, terminal parameters, fixed seed, concise output and optional JSON.
- Real prepared UCI CoverType data with eleven numeric features.
- Native Windows/MSVC and Linux/GCC build commands.
- One-command sequential/parallel comparisons with warm-ups and repeated timings.
- Speedup, efficiency, raw CSV measurements and Matplotlib graphs.

The initial project version was an original small implementation. This revision
actually adapts the upstream cluster code and assignment/update structure; it is
not simply a new citation attached to the previous version. Archived reports and
old results predate this adaptation and must not be presented as current results.

## How to explain it to the lecturer

“We adapted SestoAle's MIT-licensed C++/OpenMP Parallel-K-Means project. We
generalized it from 2D points to multi-feature CSV data, added reproducible
initialization and a sequential baseline, replaced shared atomic totals with
thread-local accumulators, handled empty clusters, and added terminal controls,
speedup/efficiency calculations and graphs. The original source and licence are
included, and the modifications are documented.”

Development and refactoring were assisted by OpenAI Codex. Follow your course's
disclosure requirements and be ready to explain the code and measurements.

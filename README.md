# CST435 K-means — code, data and one-command comparison

This version runs **natively with C++ and OpenMP. Docker is not required.**

## One command to run all comparisons and draw graphs

Open PowerShell in this project folder:

```powershell
.\scripts\compare.ps1
```

It builds the C++ code, runs the sequential baseline and parallel settings
(2, 4, 8, 16 and 24 threads where available) for all three included inputs,
prints a compact results table, and saves:

- `results/comparison/summary.csv` — median times, speedup and efficiency.
- `results/comparison/raw.csv` — every measured repetition.
- `results/comparison/comparison.png` — runtime, speedup and efficiency graphs.
- `results/comparison/settings.json` — settings, versions and file hashes.

Five repetitions and one warm-up per setting are used. Runs execute one at a
time to avoid CPU competition. Inertia and iteration counts must agree before
performance results are accepted. Files in the output folder are overwritten
on each run; choose a different `--output` folder to keep another experiment.

For a quicker run or different parameters:

```powershell
.\scripts\compare.ps1 --inputs data/covertype_10000.csv --threads 2 4 8 --repeats 3
.\scripts\compare.ps1 --clusters 7 --max-iterations 100 --tolerance 0.0001 --seed 42
.\scripts\compare.ps1 --help
```

## Requirements for the lecturer

**Windows:** Python 3.12 and Visual Studio C++ Build Tools with the
“Desktop development with C++” workload. The build script discovers the compiler
automatically. The first comparison run needs internet to install the pinned
Matplotlib version into `build/venv`; it does not alter system Python packages.
Subsequent runs use that environment. The prepared datasets are already included;
there is no data download or preparation step.

**Linux:** GCC with OpenMP, Python 3 and Matplotlib:

```sh
sh scripts/build.sh
python3 -m venv build/venv
build/venv/bin/python -m pip install -r requirements.txt
build/venv/bin/python scripts/compare.py
```

Use a normal PowerShell terminal if your editor prevents script execution.
Installed compilers and Python are prerequisites; this source project cannot
provide those operating-system tools itself.

## Run one configuration

```powershell
.\scripts\run.ps1 --input data/covertype_10000.csv --clusters 7
.\scripts\run.ps1 --input data/covertype_100000.csv --clusters 7 --mode parallel --threads 8
.\scripts\run.ps1 --help
```

`--input`, `--clusters`, `--mode`, `--threads`, `--max-iterations`, `--tolerance`
and `--seed` are adjustable. `--output PREFIX` optionally saves labels and centres;
`--json` prints a machine-readable summary. Default output is one summary line.
All paths are relative to the project root.

## Clear project structure

```text
src/          C++ algorithm and terminal entry point
include/      KMeans class, Cluster class and data type declarations
data/         Three ready-to-use CoverType CSV inputs and provenance metadata
scripts/      Build, run, comparison and graph code
third_party/  Original GitHub reference files and their MIT licence
results/      New comparison output
build/        Generated executable and isolated graph environment
archive/      Previous documents and results, not needed to run this version
```

## Sources and what changed

Code adapted from [SestoAle/Parallel-K-Means](https://github.com/SestoAle/Parallel-K-Means)
under MIT. See [CODE_ORIGIN.md](CODE_ORIGIN.md) for the pinned commit, exact
adaptations and original files. Our `Cluster` handles any number of dimensions;
our `KMeans` owns settings and coordinates the iterations. The upstream reference
files are not compiled.

Data: Blackard, J. (1998), [UCI CoverType](https://doi.org/10.24432/C50K5N),
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
The first ten numeric fields were selected; aspect became sine/cosine; features
were standardized with full-data population statistics; seed 42 fixed row order.
Labels and binary indicators were excluded. Eleven features are included.
`data/covertype_metadata.json` records the transformations and file hashes.

## Interpreting the comparison

Speedup = sequential median / parallel median.
Efficiency (%) = speedup / thread count * 100.
Sequential efficiency is shown as “-” because it is the baseline, not a
multi-worker result. Ratios are never artificially capped. Warm-ups are excluded.
Runtime includes validation, initialization, iterations and final scoring, but
excludes file I/O and process startup. Runtime graph error bars are min/max
ranges, not confidence intervals.

The outer iterations depend on previous centres. Assignments and local totals
are parallel. Centre reduction, updates and final scoring remain serial by design.
Those latter operations could also be parallelized; they are not inherently
sequential. Each iteration must still wait for assignments and centre updates
before the next iteration can start.
This serial work and synchronization limit efficiency. Clustering uses one
initialization, may reach the iteration limit, and need not recover forest classes.

Results vary with machine load and power settings. Use the same compiler for
repeatable initialization: standard-library shuffle implementations can differ
between Windows/MSVC and Linux/GCC. Archived reports describe an earlier version;
use the newly generated results when discussing this adapted implementation.

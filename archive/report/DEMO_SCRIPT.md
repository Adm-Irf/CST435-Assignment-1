# Three-minute demonstration

Record your terminal and speak in your own voice. The script below is a guide;
do not claim to have recorded a video until an actual recording exists.
Use the existing OBS installation or your preferred screen recorder.
Run `scripts/demo.ps1` from PowerShell after the full reproduction has completed.
Increase the terminal font so commands and output are readable in the recording.

| Time | Show | Suggested explanation |
|---|---|---|
| 0:00-0:20 | Project title and folders | We implemented K-means, an unsupervised machine learning algorithm, in sequential and parallel C++. It learns cluster centres from numeric data. |
| 0:20-0:45 | `--help` and input format | Each CSV row is one point. We use real UCI CoverType observations, prepared with documented standardization. We can change cluster count, seed, iteration limit, tolerance and thread count from the terminal. |
| 0:45-1:10 | Sequential command and output | One worker processes all points. The summary shows sample count, iterations, inertia and algorithm execution time. Inertia measures how close points are to their assigned centres. |
| 1:10-1:40 | Parallel command and output | OpenMP divides the points among eight threads. Each worker keeps its own sums, then we combine them. This avoids workers overwriting one another's results. The inertia should agree with sequential execution. |
| 1:40-2:15 | Benchmark summary | We repeat each setting five times and use medians. Speedup is sequential time divided by parallel time. Efficiency divides speedup by thread count. Read the actual saved values shown in the table. |
| 2:15-2:40 | Report scalability graphs and Chapter 3C | Point assignments can run in parallel, but the next iteration needs the updated centres. Final scoring is serial by design and could be parallelized. These dependencies, serial work and coordination costs prevent ideal efficiency. |
| 2:40-3:00 | Reproduction command and sources | One script rebuilds, tests, regenerates data and benchmarks. Seeds, hashes, raw timings and the container digest are saved. Sources and official GitHub links are in SOURCES.md. |

Before submission: verify the group details copied from the sample, review the report, record/export an MP4
of about three minutes, and submit the report, code and recording together.

# Run the assignment

Start Docker Desktop, then open PowerShell in the project root:

```powershell
.\scripts\run.ps1 --input data/covertype_10000.csv --clusters 7
.\scripts\run.ps1 --input data/covertype_100000.csv --clusters 7 --mode parallel --threads 8
```

The run script builds automatically if needed and prints the program summary.
Use `--help` to see adjustable parameters.

- `src/`: C++ program and K-means implementation.
- `include/`: shared C++ declarations.
- `scripts/run.ps1`: terminal entry point.
- `scripts/build.sh`: compiler command used by the entry point.
- `archive/data/`: three prepared CoverType CSV files and data metadata.
- `archive/build/`: compiled program.

Input paths are relative to archive/. No Python preparation, benchmarking or
report-generation scripts are required. Previously completed report and results
remain in archive/ for reference. They describe the original experiment; the
full reproduction tooling has been removed at your request.

CoverType: Blackard, J. (1998), UCI Machine Learning Repository,
https://doi.org/10.24432/C50K5N, CC BY 4.0. See SOURCES.md for attribution and
covertype_metadata.json for the recorded preprocessing details.

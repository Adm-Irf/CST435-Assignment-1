"""Compare sequential and parallel K-means and draw performance graphs."""
import argparse
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import platform
import random
import statistics
import subprocess
from datetime import datetime, timezone

import matplotlib
matplotlib.use('Agg')  # Save images without requiring a desktop window.
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parents[1]


def positive(text):
    value = int(text)
    if value < 1:
        raise argparse.ArgumentTypeError('Must be at least 1.')
    return value


def sha256(path):
    digest = hashlib.sha256()
    with path.open('rb') as file:
        for block in iter(lambda: file.read(1024 * 1024), b''):
            digest.update(block)
    return digest.hexdigest()


class BenchmarkRunner:
    """Own the experiment settings and keep measurement separate from plotting."""

    def __init__(self, settings):
        self.settings = settings
        self.executable = ROOT / 'build' / ('kmeans.exe' if os.name == 'nt' else 'kmeans')
        self.output = ROOT / settings.output
        self.inputs = [ROOT / name for name in settings.inputs]
        self.configurations = [('sequential', 1)] + [('parallel', t) for t in settings.threads]
        if not self.executable.is_file():
            raise ValueError('Build K-means before running comparisons.')
        if any(not path.is_file() for path in self.inputs):
            raise ValueError('Input CSV not found. Paths are relative to the project root.')
        if len({path.name for path in self.inputs}) != len(self.inputs):
            raise ValueError('Input filenames must be distinct.')
        if any(t < 2 for t in settings.threads) or len(set(settings.threads)) != len(settings.threads):
            raise ValueError('Choose distinct parallel thread counts of at least 2.')
        if not math.isfinite(settings.tolerance) or settings.tolerance < 0:
            raise ValueError('Tolerance must be finite and nonnegative.')
        self.output.mkdir(parents=True, exist_ok=True)

    def run_once(self, path, mode, threads):
        s = self.settings
        command = [str(self.executable), '--input', str(path), '--mode', mode,
                   '--threads', str(threads), '--clusters', str(s.clusters),
                   '--seed', str(s.seed), '--max-iterations', str(s.max_iterations),
                   '--tolerance', str(s.tolerance), '--json']
        completed = subprocess.run(command, text=True, capture_output=True)
        if completed.returncode:
            raise RuntimeError(completed.stderr.strip() or 'K-means failed.')
        result = json.loads(completed.stdout)
        if result['threads'] != threads or not math.isfinite(result['seconds']) or result['seconds'] <= 0:
            raise RuntimeError('Invalid timing or requested worker count was not provided.')
        return result

    @staticmethod
    def check_result(result, reference):
        # Floating-point addition order can differ between worker counts.
        if result['iterations'] != reference['iterations'] or not math.isclose(
                result['inertia'], reference['inertia'], rel_tol=1e-9, abs_tol=1e-7):
            raise RuntimeError('Clustering results differ; investigate before comparing speed.')

    def run(self):
        raw, summary = [], []
        order_rng = random.Random(self.settings.seed)
        with (self.output / 'raw.csv').open('w', newline='', encoding='utf-8') as file:
            writer = None
            for path in self.inputs:
                print(f'Comparing {path.name}...', flush=True)
                reference = self.run_once(path, 'sequential', 1)
                # Warm up each configuration; do not include these times in medians.
                for mode, threads in self.configurations[1:]:
                    self.check_result(self.run_once(path, mode, threads), reference)
                for repeat in range(1, self.settings.repeats + 1):
                    order = self.configurations.copy()
                    order_rng.shuffle(order)
                    # Run individually, never concurrently: avoid CPU interference.
                    for mode, threads in order:
                        result = self.run_once(path, mode, threads)
                        self.check_result(result, reference)
                        row = {'dataset': path.name, 'repeat': repeat, **result}
                        if writer is None:
                            writer = csv.DictWriter(file, fieldnames=list(row))
                            writer.writeheader()
                        writer.writerow(row)
                        file.flush()
                        raw.append(row)
                dataset_rows = [r for r in raw if r['dataset'] == path.name]
                baseline = statistics.median(r['seconds'] for r in dataset_rows if r['mode'] == 'sequential')
                print(f"{'Mode':<12}{'Threads':>8}{'Median (s)':>14}{'Speedup':>11}{'Efficiency':>13}")
                for mode, threads in self.configurations:
                    times = [r['seconds'] for r in dataset_rows if r['mode'] == mode and r['threads'] == threads]
                    median = statistics.median(times)
                    speedup = baseline / median
                    # Baseline is not a multi-worker measurement. Never cap ratios.
                    efficiency = None if mode == 'sequential' else 100 * speedup / threads
                    summary.append({'dataset': path.name, 'points': reference['points'],
                                    'mode': mode, 'threads': threads, 'median_seconds': median,
                                    'min_seconds': min(times), 'max_seconds': max(times),
                                    'speedup': speedup, 'efficiency_percent': efficiency,
                                    'iterations': reference['iterations'], 'inertia': reference['inertia']})
                    label = '-' if efficiency is None else f'{efficiency:.1f}%'
                    print(f'{mode:<12}{threads:>8}{median:>14.5f}{speedup:>10.2f}x{label:>13}')
                print(flush=True)
        with (self.output / 'summary.csv').open('w', newline='', encoding='utf-8') as file:
            writer = csv.DictWriter(file, fieldnames=list(summary[0]))
            writer.writeheader()
            writer.writerows(summary)
        metadata = {'timestamp_utc': datetime.now(timezone.utc).isoformat(),
                    'settings': vars(self.settings), 'platform': platform.platform(),
                    'logical_processors': os.cpu_count(), 'python': platform.python_version(),
                    'matplotlib': matplotlib.__version__, 'executable_sha256': sha256(self.executable),
                    'inputs': {path.name: sha256(path) for path in self.inputs},
                    'sources': {str(path.relative_to(ROOT)): sha256(path)
                                for folder in ('src', 'include') for path in sorted((ROOT / folder).glob('*')) if path.is_file()},
                    'timing': 'Algorithm including validation, initialization and final scoring; excludes file I/O and process startup.'}
        (self.output / 'settings.json').write_text(json.dumps(metadata, indent=2), encoding='utf-8')
        save_graphs(summary, self.output / 'comparison.png')
        print(f'Saved raw.csv, summary.csv, settings.json and comparison.png in {self.output}')


def save_graphs(summary, destination):
    """Show medians; runtime error bars show the observed min-to-max range."""
    fig, axes = plt.subplots(1, 3, figsize=(15, 4.8), layout='constrained')
    for dataset in dict.fromkeys(row['dataset'] for row in summary):
        rows = [r for r in summary if r['dataset'] == dataset]
        parallel = sorted([r for r in rows if r['mode'] == 'parallel'], key=lambda r: r['threads'])
        runtime = [next(r for r in rows if r['mode'] == 'sequential'), *parallel]
        label = f"{rows[0]['points']:,} points"
        medians = [r['median_seconds'] for r in runtime]
        errors = [[r['median_seconds']-r['min_seconds'] for r in runtime],
                  [r['max_seconds']-r['median_seconds'] for r in runtime]]
        axes[0].errorbar([r['threads'] for r in runtime], medians, yerr=errors,
                         marker='o', capsize=3, label=label)
        axes[1].plot([r['threads'] for r in parallel], [r['speedup'] for r in parallel], marker='o', label=label)
        axes[2].plot([r['threads'] for r in parallel], [r['efficiency_percent'] for r in parallel], marker='o', label=label)
    axes[0].set_yscale('log')
    axes[0].set_title('Runtime (1 worker = sequential)')
    axes[0].set_ylabel('Seconds, logarithmic scale')
    axes[1].set_title('Speedup versus sequential')
    axes[1].set_ylabel('Sequential median / parallel median')
    axes[1].axhline(1, color='gray', linestyle=':', linewidth=1)
    axes[1].set_ylim(bottom=0)
    axes[2].set_title('Parallel efficiency')
    axes[2].set_ylabel('Speedup / threads (%)')
    axes[2].axhline(100, color='gray', linestyle='--', linewidth=1, label='Ideal 100%')
    efficiencies = [r['efficiency_percent'] for r in summary if r['efficiency_percent'] is not None]
    axes[2].set_ylim(0, max(105, max(efficiencies)*1.1))
    ticks = sorted({r['threads'] for r in summary})
    for index, axis in enumerate(axes):
        axis.set_xlabel('Workers' if index == 0 else 'Parallel threads')
        axis.set_xticks(ticks if index == 0 else [t for t in ticks if t > 1])
        axis.grid(alpha=.25)
        axis.legend(fontsize=8)
    fig.suptitle('K-means performance comparison | median timings', fontsize=14)
    fig.savefig(destination, dpi=180)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--inputs', nargs='+', default=['data/covertype_10000.csv', 'data/covertype_100000.csv', 'data/covertype_581012.csv'])
    parser.add_argument('--threads', nargs='+', type=positive, default=[t for t in (2, 4, 8, 16, 24) if t <= (os.cpu_count() or 2)])
    parser.add_argument('--repeats', type=positive, default=5)
    parser.add_argument('--clusters', type=positive, default=7)
    parser.add_argument('--max-iterations', type=positive, default=100)
    parser.add_argument('--tolerance', type=float, default=1e-4)
    parser.add_argument('--seed', type=int, default=42)
    parser.add_argument('--output', default='results/comparison', help='Output folder relative to the project root.')
    settings = parser.parse_args()
    if not settings.threads:
        parser.error('At least two logical processors are needed for the default comparison.')
    try:
        BenchmarkRunner(settings).run()
    except (ValueError, RuntimeError, OSError) as error:
        parser.exit(1, f'Error: {error}\n')


if __name__ == '__main__':
    main()

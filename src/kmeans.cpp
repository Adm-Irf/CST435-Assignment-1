// Assignment and update flow adapted from SestoAle/Parallel-K-Means (MIT).
// See CODE_ORIGIN.md for the pinned source and our changes.
#include "kmeans.hpp"
#include "cluster.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <numeric>
#include <random>
#include <stdexcept>
#include <limits>
#include <utility>
#include <omp.h>

using std::vector;
using std::size_t;
using std::invalid_argument;
using std::numeric_limits;
using std::iota;
using std::mt19937;
using std::shuffle;
using std::max;
using std::move;
using std::sqrt;
using std::isfinite;
using std::chrono::steady_clock;
using std::chrono::duration;

KMeans::KMeans(const Options& options) : options_(options) {}

double KMeans::squared_distance(const Point& a, const Point& b) {
    double total = 0;
    for (size_t j = 0; j < a.size(); ++j) {
        const double difference = a[j] - b[j];
        total += difference * difference;
    }
    return total;
}
int KMeans::nearest_centre(const Point& point, const Matrix& centres) {
    int best = 0;
    double distance = squared_distance(point, centres[0]);
    for (int c = 1; c < static_cast<int>(centres.size()); ++c) {
        const double candidate = squared_distance(point, centres[c]);
        if (candidate < distance) { distance = candidate; best = c; }
    }
    return best; // Equal distances choose the lowest cluster index.
}
Result KMeans::fit(const Matrix& points) const {
    const Options& options = options_;
    // Timing includes initialization and final scoring, but excludes file I/O.
    const auto start = steady_clock::now();
    if (points.empty() || points[0].empty() || options.clusters < 1 ||
        static_cast<size_t>(options.clusters) > points.size() ||
        options.threads < 1 || options.max_iterations < 1 ||
        !isfinite(options.tolerance) || options.tolerance < 0)
        throw invalid_argument("Invalid data or K-means parameters.");
    if (points.size() > static_cast<size_t>(numeric_limits<int>::max()))
        throw invalid_argument("Too many input rows.");
    for (const Point& point : points) {
        if (point.size() != points[0].size())
            throw invalid_argument("Every point must have the same feature count.");
        for (double value : point)
            if (!isfinite(value)) throw invalid_argument("Features must be finite.");
    }
    const int n = static_cast<int>(points.size());
    const size_t dimensions = points[0].size();
    Result result;
    result.labels.resize(n);
    vector<int> indices(n);
    iota(indices.begin(), indices.end(), 0);
    mt19937 generator(options.seed);
    shuffle(indices.begin(), indices.end(), generator);
    for (int c = 0; c < options.clusters; ++c)
        result.centres.push_back(points[indices[c]]);
    const int workers = options.parallel ? options.threads : 1;
    omp_set_dynamic(0);
    for (int iteration = 0; iteration < options.max_iterations; ++iteration) {
        vector<vector<Cluster>> local;
        for (int t = 0; t < workers; ++t)
            local.emplace_back(options.clusters, Cluster(Point(dimensions, 0)));
        if (options.parallel) {
            // Each worker owns its sums: no two threads update the same data.
            #pragma omp parallel num_threads(workers)
            {
                const int id = omp_get_thread_num();
                #pragma omp single
                result.threads_used = omp_get_num_threads();
                // Static scheduling divides rows into roughly equal chunks.
                #pragma omp for schedule(static)
                for (int i = 0; i < n; ++i)
                    local[id][nearest_centre(points[i], result.centres)].add_point(points[i]);
            } // Implicit barrier: wait until all workers have finished.
        } else {
            for (int i = 0; i < n; ++i)
                local[0][nearest_centre(points[i], result.centres)].add_point(points[i]);
        }
        double largest_shift = 0;
        for (int c = 0; c < options.clusters; ++c) {
            Cluster combined(result.centres[c]);
            // Unlike upstream, each worker has private totals; combine them here.
            for (const auto& worker : local) combined.merge(worker[c]);
            largest_shift = max(largest_shift, combined.update_coords());
            result.centres[c] = combined.centre();
        }
        result.iterations = iteration + 1;
        if (largest_shift <= options.tolerance) break;
    }
    // Reassign to the final centres so saved labels and inertia agree.
    // This common serial scoring pass is included in both runtimes.
    for (int i = 0; i < n; ++i) {
        const int label = nearest_centre(points[i], result.centres);
        result.labels[i] = label;
        result.inertia += squared_distance(points[i], result.centres[label]);
    }
    if (!isfinite(result.inertia))
        throw invalid_argument("Values are too large; rescale the input features.");
    result.seconds = duration<double>(
        steady_clock::now() - start).count();
    return result;
}

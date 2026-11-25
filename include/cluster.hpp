#pragma once
// Adapted from SestoAle/Parallel-K-Means, Cluster.h (MIT, copyright 2019 SestoAle).
// Original source and licence: third_party/Parallel-K-Means/.
// Changes: arbitrary dimensions, safe empty clusters, local rather than atomic
// totals, and movement magnitude instead of an exact-equality boolean.
#include "kmeans.hpp"
#include <cmath>
#include <cstddef>

class Cluster {
public:
    explicit Cluster(const Point& centre)
        : centre_(centre), sums_(centre.size(), 0), count_(0) {}

    // Each worker owns this object, so adding a point needs no shared lock.
    void add_point(const Point& point) {
        for (std::size_t j = 0; j < point.size(); ++j) sums_[j] += point[j];
        ++count_;
    }

    // Reduction: gather another worker's partial totals after the barrier.
    void merge(const Cluster& other) {
        for (std::size_t j = 0; j < sums_.size(); ++j) sums_[j] += other.sums_[j];
        count_ += other.count_;
    }

    double update_coords() {
        if (count_ == 0) return 0; // Keep the old centre instead of dividing by zero.
        double squared_shift = 0;
        for (std::size_t j = 0; j < centre_.size(); ++j) {
            const double next = sums_[j] / static_cast<double>(count_);
            const double delta = next - centre_[j];
            squared_shift += delta * delta;
            centre_[j] = next;
        }
        return std::sqrt(squared_shift);
    }

    const Point& centre() const { return centre_; }

private:
    Point centre_;
    Point sums_;
    std::size_t count_;
};

#pragma once
#include <vector>

// Each row is one sample (data point); each column is a numeric feature.
using Point = std::vector<double>;
using Matrix = std::vector<Point>;
using Labels = std::vector<int>;
struct Options {
    int clusters = 8;
    int threads = 1;
    int max_iterations = 100;
    unsigned seed = 42;
    double tolerance = 1e-4;
    bool parallel = false;
};
struct Result {
    Matrix centres;
    Labels labels;
    int iterations = 0;
    int threads_used = 1;
    double inertia = 0; // Sum of squared distances to the nearest centre.
    double seconds = 0;
};
// A model owns its settings; each fit starts from the same seed.
class KMeans {
public:
    explicit KMeans(const Options& options);
    Result fit(const Matrix& points) const;

private:
    Options options_;
    static double squared_distance(const Point& a, const Point& b);
    static int nearest_centre(const Point& point, const Matrix& centres);
};

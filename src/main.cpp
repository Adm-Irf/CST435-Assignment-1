#include "kmeans.hpp"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

using std::string;
using std::size_t;
using std::stod;
using std::isfinite;
using std::invalid_argument;
using std::numeric_limits;
using std::floor;
using std::ifstream;
using std::runtime_error;
using std::stringstream;
using std::getline;
using std::exception;
using std::to_string;
using std::move;
using std::ofstream;
using std::setprecision;
using std::cout;
using std::fixed;
using std::cerr;

namespace {
const char* help =
    "Usage: kmeans --input FILE [options]\n"
    "  --mode sequential|parallel  Default: sequential\n"
    "  --clusters N               Default: 8\n"
    "  --threads N                Default: 1 (parallel mode only)\n"
    "  --max-iterations N         Default: 100\n"
    "  --tolerance X              Default: 0.0001 (centre movement)\n"
    "  --seed N                   Default: 42\n"
    "  --output PREFIX            Optional labels and centres CSV files\n"
    "  --json                     Machine-readable summary\n"
    "Input: headerless CSV, one point per row, finite numeric features.\n";
double number(const string& text) {
    size_t end = 0;
    const double value = stod(text, &end);
    if (text.find_first_not_of(" \t\r", end) != string::npos || !isfinite(value))
        throw invalid_argument("Expected a finite number: " + text);
    return value;
}
int integer(const string& text, int minimum) {
    const double value = number(text);
    if (value < minimum || value > numeric_limits<int>::max() || floor(value) != value)
        throw invalid_argument("Invalid integer: " + text);
    return static_cast<int>(value);
}
Matrix read_csv(const string& path) {
    ifstream file(path);
    if (!file) throw runtime_error("Cannot open input: " + path);
    Matrix points;
    string line;
    size_t line_number = 0;
    while (getline(file, line)) {
        ++line_number;
        if (line.find_first_not_of(" \t\r") == string::npos) continue;
        Point row;
        stringstream stream(line);
        string cell;
        try {
            if (line.find_last_not_of(" \t\r") == line.find_last_of(','))
                throw invalid_argument("Empty final field");
            while (getline(stream, cell, ',')) row.push_back(number(cell));
            if (row.empty() || (!points.empty() && row.size() != points[0].size()))
                throw invalid_argument("Inconsistent number of columns");
        } catch (const exception& error) {
            throw runtime_error("CSV line " + to_string(line_number) + ": " + error.what());
        }
        points.push_back(move(row));
    }
    if (points.empty() || points.size() > static_cast<size_t>(numeric_limits<int>::max()))
        throw runtime_error("Input must contain 1 to INT_MAX rows.");
    return points;
}
void save_result(const string& prefix, const Result& result) {
    ofstream labels(prefix + "_labels.csv"), centres(prefix + "_centres.csv");
    if (!labels || !centres) throw runtime_error("Cannot create output files: " + prefix);
    labels << "row,cluster\n";
    for (size_t i = 0; i < result.labels.size(); ++i) labels << i << ',' << result.labels[i] << '\n';
    centres << setprecision(17);
    for (const auto& centre : result.centres) {
        for (size_t j = 0; j < centre.size(); ++j) centres << (j ? "," : "") << centre[j];
        centres << '\n';
    }
    if (!labels || !centres) throw runtime_error("Failed while writing output files.");
}
}
int main(int argc, char** argv) {
    try {
        Options options;
        string input, output;
        bool json = false;
        for (int i = 1; i < argc; ++i) {
            const string key = argv[i];
            if (key == "--help") { cout << help; return 0; }
            if (key == "--json") { json = true; continue; }
            if (i + 1 == argc) throw invalid_argument("Missing value for " + key);
            const string value = argv[++i];
            if (key == "--input") input = value;
            else if (key == "--output") output = value;
            else if (key == "--clusters") options.clusters = integer(value, 1);
            else if (key == "--threads") options.threads = integer(value, 1);
            else if (key == "--max-iterations") options.max_iterations = integer(value, 1);
            else if (key == "--seed") options.seed = integer(value, 0);
            else if (key == "--tolerance") options.tolerance = number(value);
            else if (key == "--mode") {
                if (value != "sequential" && value != "parallel")
                    throw invalid_argument("Mode must be sequential or parallel.");
                options.parallel = value == "parallel";
            } else throw invalid_argument("Unknown option: " + key);
        }
        if (input.empty()) throw invalid_argument("--input is required. Use --help.");
        if (!options.parallel && options.threads != 1)
            throw invalid_argument("Use --mode parallel when setting --threads above 1.");
        const Matrix points = read_csv(input);
        const KMeans model(options);
        const Result result = model.fit(points);
        if (!output.empty()) save_result(output, result);
        const char* mode = options.parallel ? "parallel" : "sequential";
        cout << setprecision(12);
        if (json) {
            cout << "{\"mode\":\"" << mode << "\",\"points\":" << points.size()
                << ",\"dimensions\":" << points[0].size() << ",\"clusters\":" << options.clusters
                << ",\"threads\":" << result.threads_used << ",\"iterations\":" << result.iterations
                << ",\"inertia\":" << result.inertia << ",\"seconds\":" << result.seconds << "}\n";
        } else {
            cout << mode << " | points=" << points.size() << " | features=" << points[0].size()
                << " | k=" << options.clusters << " | threads=" << result.threads_used
                << " | iterations=" << result.iterations << " | inertia=" << result.inertia
                << " | time=" << fixed << setprecision(6) << result.seconds << " s\n";
            if (!output.empty()) cout << "Saved: " << output << "_labels.csv and " << output << "_centres.csv\n";
        }
    } catch (const exception& error) {
        cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}

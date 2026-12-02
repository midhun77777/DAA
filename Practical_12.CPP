#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <limits>
#include <random>
#include <utility>
#include <vector>

using Matrix = std::vector<std::vector<double>>;
using Tour = std::vector<int>;

Matrix distanceMatrix(const std::vector<std::pair<double, double>>& p) {
    size_t n = p.size();
    Matrix d(n, std::vector<double>(n, 0.0));
    for (size_t i = 0; i < n; ++i)
        for (size_t j = 0; j < n; ++j)
            d[i][j] = std::hypot(p[i].first - p[j].first, p[i].second - p[j].second);
    return d;
}

double tourLength(const Tour& t, const Matrix& d) {
    double len = 0;
    for (size_t i = 0; i < t.size(); ++i)
        len += d[t[i]][t[(i + 1) % t.size()]];
    return len;
}

// ---------------------------------------------------------------- exact
// Returns {length, tour}. dp[mask][j]: shortest path from city 0 visiting the
// cities in `mask`, ending at j. Cities are 0..n-1; city 0 is the start and
// is not stored in the mask (mask bit i-1 <-> city i).
std::pair<double, Tour> heldKarp(const Matrix& d) {
    int n = (int)d.size();
    if (n == 1) return {0.0, {0}};

    const double INF = std::numeric_limits<double>::infinity();
    int m = n - 1;
    size_t full = (1u << m) - 1;
    std::vector<std::vector<double>> dp(1u << m, std::vector<double>(m, INF));
    std::vector<std::vector<int>> parent(1u << m, std::vector<int>(m, -1));

    for (int j = 0; j < m; ++j) dp[1u << j][j] = d[0][j + 1];

    for (size_t mask = 1; mask <= full; ++mask) {
        for (int j = 0; j < m; ++j) {
            if (!(mask & (1u << j)) || dp[mask][j] == INF) continue;
            for (int k = 0; k < m; ++k) {
                if (mask & (1u << k)) continue;
                size_t next = mask | (1u << k);
                double cost = dp[mask][j] + d[j + 1][k + 1];
                if (cost < dp[next][k]) {
                    dp[next][k] = cost;
                    parent[next][k] = j;
                }
            }
        }
    }

    double best = INF;
    int last = -1;
    for (int j = 0; j < m; ++j) {
        double c = dp[full][j] + d[j + 1][0];
        if (c < best) { best = c; last = j; }
    }

    Tour tour = {0};
    size_t mask = full;
    while (last != -1) {
        tour.push_back(last + 1);
        int p = parent[mask][last];
        mask &= ~(1u << last);
        last = p;
    }
    return {best, tour};
}

// ------------------------------------------------------------ heuristics
Tour nearestNeighbour(const Matrix& d, int start = 0) {
    int n = (int)d.size();
    std::vector<bool> seen(n, false);
    Tour t = {start};
    seen[start] = true;
    for (int step = 1; step < n; ++step) {
        int cur = t.back(), nxt = -1;
        double best = std::numeric_limits<double>::infinity();
        for (int c = 0; c < n; ++c)
            if (!seen[c] && d[cur][c] < best) { best = d[cur][c]; nxt = c; }
        t.push_back(nxt);
        seen[nxt] = true;
    }
    return t;
}

void twoOpt(Tour& t, const Matrix& d) {
    int n = (int)t.size();
    bool improved = true;
    while (improved) {
        improved = false;
        for (int i = 0; i < n - 1; ++i) {
            for (int j = i + 2; j < n; ++j) {
                if (i == 0 && j == n - 1) continue;  // same edge pair on a loop
                int a = t[i], b = t[i + 1], c = t[j], e = t[(j + 1) % n];
                if (d[a][c] + d[b][e] < d[a][b] + d[c][e] - 1e-12) {
                    std::reverse(t.begin() + i + 1, t.begin() + j + 1);
                    improved = true;
                }
            }
        }
    }
}

// Best of nearest neighbour + 2-opt from every starting city.
std::pair<double, Tour> solveHeuristic(const Matrix& d) {
    double bestLen = std::numeric_limits<double>::infinity();
    Tour bestTour;
    for (int s = 0; s < (int)d.size(); ++s) {
        Tour t = nearestNeighbour(d, s);
        twoOpt(t, d);
        double len = tourLength(t, d);
        if (len < bestLen) { bestLen = len; bestTour = t; }
    }
    return {bestLen, bestTour};
}

void printTour(const char* label, double len, const Tour& t) {
    std::cout << std::left << std::setw(18) << label << ": "
              << std::fixed << std::setprecision(2) << std::setw(8) << len << "  [";
    for (size_t i = 0; i < t.size(); ++i)
        std::cout << t[i] << (i + 1 < t.size() ? ", " : "");
    std::cout << "]\n";
}

int main(int argc, char** argv) {
    int n = argc > 1 ? std::atoi(argv[1]) : 10;
    if (n < 1) { std::cerr << "Number of cities must be >= 1\n"; return 1; }

    std::mt19937 rng(42);
    std::uniform_real_distribution<double> coord(0.0, 100.0);
    std::vector<std::pair<double, double>> pts(n);
    for (auto& p : pts) p = {coord(rng), coord(rng)};

    Matrix d = distanceMatrix(pts);
    std::cout << "Cities: " << n << "\n";

    Tour nn = nearestNeighbour(d);
    printTour("Nearest neighbour", tourLength(nn, d), nn);

    auto [hLen, hTour] = solveHeuristic(d);
    printTour("NN + 2-opt", hLen, hTour);

    if (n <= 20) {
        auto [eLen, eTour] = heldKarp(d);
        printTour("Exact (Held-Karp)", eLen, eTour);
        std::cout << "Heuristic gap     : " << std::setprecision(2)
                  << (eLen > 0 ? 100.0 * (hLen - eLen) / eLen : 0.0) << "%\n";
    } else {
        std::cout << "Exact solver skipped (too many cities).\n";
    }
    return 0;
}

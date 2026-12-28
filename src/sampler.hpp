#pragma once

#include <random>
#include <vector>

struct spot {
    double x;
    double y;
};

inline std::vector<spot> make_spots(std::size_t size) {
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> random01(0.0, 1.0);
    std::vector<spot> output;

    for (std::size_t i = 0; i < size; i++) {
        for (std::size_t j = 0; j < size; j++) {
            double r1 = random01(rng);
            double r2 = random01(rng);

            output.push_back({(i + r1) / size, (j + r2) / size});
        }
    }

    return output;
}
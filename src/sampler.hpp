#pragma once

#include <cstddef>
#include <random>
#include <vector>

// Fixed, so the same command always gives the same picture.
constexpr unsigned int SEED = 42;

// A position inside a pixel, with x and y from 0 to 1.
struct spot {
    double x;
    double y;
};

// Splits the pixel into size x size cells and picks a random spot in each. This
// spreads the rays more evenly than picking spots anywhere in the pixel.
inline std::vector<spot> make_spots(std::size_t size) {
    std::mt19937 rng(SEED);
    std::uniform_real_distribution<double> random01(0.0, 1.0);
    std::vector<spot> output;

    for (std::size_t i = 0; i < size; i++) {
        for (std::size_t j = 0; j < size; j++) {
            double r1 = random01(rng);
            double r2 = random01(rng);

            output.push_back({(i + r1) / size, (j + r2) / size});
        }
    }

    // Move the four corner cells to the front. pixel_color stops early if its first
    // rays agree, and the corners are furthest apart, so they are the most likely to
    // notice an edge crossing the pixel.
    if (size >= 2) {
        spot temp = output[1];
        output[1] = output[size - 1];
        output[size - 1] = temp;

        temp = output[2];
        output[2] = output[size * (size - 1)];
        output[size * (size - 1)] = temp;

        temp = output[3];
        output[3] = output[size * size - 1];
        output[size * size - 1] = temp;
    }

    return output;
}

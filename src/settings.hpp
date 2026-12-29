#pragma once

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>

#include "vec3.hpp"

struct settings {
    std::size_t size_x = 640;
    std::size_t size_y = 400;
    vec3 from = vec3(1.5, 1.5, 5.0);
    vec3 at = vec3(0.0, 0.0, 0.0);
    vec3 light = normalize(vec3(3, 4, 2));
    std::size_t samples = 4;
    unsigned int threads = std::thread::hardware_concurrency();
    double zoom = 1.0;
    bool fit = true;
    bool at_entered = false;
};

inline void valid_size(int i) {
    if (i < 1) {
        printf("Sizes can't be negative\n");
        std::exit(1);
    }
}

inline void check(std::size_t i, std::size_t argc, char* argv[], std::size_t needed) {
    if (i + needed >= argc) {
        std::cout << argv[i] << " needs " << needed << " numbers." << "\n";
        std::exit(1);
    }
}

inline vec3 stov3(int i, int argc, char* argv[]) {
    check(i, argc, argv, 3);
    vec3 output(std::stod(argv[i + 1]), std::stod(argv[i + 2]), std::stod(argv[i + 3]));
    return output;
}

inline settings fill(int argc, char* argv[]) {
    settings output;
    for (int i = 3; i < argc;) {
        std::string option = argv[i];

        if (option == "--size") {
            check(i, argc, argv, 2);
            valid_size(std::stoi(argv[i + 1]));
            valid_size(std::stoi(argv[i + 2]));

            output.size_x = std::stoi(argv[i + 1]);
            output.size_y = std::stoi(argv[i + 2]);
            i += 3;
        }
        else if (option == "--from") {
            output.from = stov3(i, argc, argv);
            i += 4;
        }
        else if (option == "--at") {
            output.at = stov3(i, argc, argv);
            output.at_entered = true;
            i += 4;
        }
        else if (option == "--light") {
            output.light = normalize(stov3(i, argc, argv));
            i += 4;
        }
        else if (option == "--samples") {
            check(i, argc, argv, 1);
            valid_size(std::stoi(argv[i + 1]));
            output.samples = std::stoi(argv[i + 1]);
            i += 2;
        }
        else if (option == "--threads") {
            check(i, argc, argv, 1);
            valid_size(std::stoi(argv[i + 1]));
            output.threads = static_cast<unsigned int>(std::stoi(argv[i + 1]));
            i += 2;
        }
        else if (option == "--zoom") {
            check(i, argc, argv, 1);
            if (std::stod(argv[i + 1]) <= 0) {
                printf("Zoom cant be 0.0 or negative\n");
                std::exit(1);
            }
            output.zoom = std::stod(argv[i + 1]);
            output.fit = false;
            i += 2;
        }
        else {
            std::cout << "Erroneous inputs: " << option << "?" << "\n";
            std::exit(1);
        }
    }

    return output;
}

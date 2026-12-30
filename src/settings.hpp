#pragma once

#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>

#include "vec3.hpp"
#include "parse.hpp"

// Everything the command-line options can change, with the defaults.
struct settings {
    std::size_t size_x = 640;
    std::size_t size_y = 400;
    vec3 from = vec3(1.5, 1.5, 5.0);
    vec3 at = vec3(0.0, 0.0, 0.0);
    vec3 light = normalize(vec3(3, 4, 2));
    std::size_t samples = 4;
    unsigned int threads = std::thread::hardware_concurrency();
    double zoom = 1.0;
    bool fit = true;            // work out the zoom from the model; --zoom turns this off
    bool at_entered = false;    // if not, the camera looks at the middle of the model
};

inline void print_usage() {
    std::cerr << "Usage: ./raytracer model.obj output.ppm [options]\n"
              << "--size W H      image size (default 640 400)\n"
              << "--from X Y Z    camera position (default 1.5 1.5 5)\n"
              << "--at X Y Z      point to look at (default: middle of the model)\n"
              << "--zoom N        zoom level (default: fit the model)\n"
              << "--light X Y Z   direction towards the light (default 3 4 2)\n"
              << "--samples N     N x N rays per pixel (default 4)\n"
              << "--threads N     number of threads (default: all)\n";
}

// Exits with an error if the value is below 1.
inline void need_at_least_one(const std::string& option, int value) {
    if (value < 1) {
        std::cerr << option << " must be at least 1, but got " << value << "\n";
        std::exit(1);
    }
}

// Exits with an error if fewer than needed arguments follow the option at argv[i].
inline void need_values(std::size_t i, std::size_t argc, char* argv[], std::size_t needed) {
    if (i + needed >= argc) {
        std::cerr << argv[i] << " needs " << needed << (needed == 1 ? " number" : " numbers") << " after it\n";
        std::exit(1);
    }
}

// Reads the three numbers after the option at argv[i].
inline vec3 read_vec3(int i, int argc, char* argv[]) {
    need_values(i, argc, argv, 3);
    vec3 output(stodcheck(argv[i + 1]), stodcheck(argv[i + 2]), stodcheck(argv[i + 3]));
    return output;
}

// Reads the options, which start after the program name and the two filenames.
inline settings parse_settings(int argc, char* argv[]) {
    settings output;
    for (int i = 3; i < argc;) {
        std::string option = argv[i];

        if (option == "--size") {
            need_values(i, argc, argv, 2);
            need_at_least_one(option, stoicheck(argv[i + 1]));
            need_at_least_one(option, stoicheck(argv[i + 2]));

            output.size_x = stoicheck(argv[i + 1]);
            output.size_y = stoicheck(argv[i + 2]);
            i += 3;
        }
        else if (option == "--from") {
            output.from = read_vec3(i, argc, argv);
            i += 4;
        }
        else if (option == "--at") {
            output.at = read_vec3(i, argc, argv);
            output.at_entered = true;
            i += 4;
        }
        else if (option == "--light") {
            vec3 light = read_vec3(i, argc, argv);
            if (length(light) < 1e-9) {
                std::cerr << "Light cannot be zero vector\n";
                std::exit(1);
            }
            output.light = normalize(read_vec3(i, argc, argv));
            i += 4;
        }
        else if (option == "--samples") {
            need_values(i, argc, argv, 1);
            need_at_least_one(option, stoicheck(argv[i + 1]));
            output.samples = stoicheck(argv[i + 1]);
            i += 2;
        }
        else if (option == "--threads") {
            need_values(i, argc, argv, 1);
            need_at_least_one(option, stoicheck(argv[i + 1]));
            output.threads = static_cast<unsigned int>(stoicheck(argv[i + 1]));
            i += 2;
        }
        else if (option == "--zoom") {
            need_values(i, argc, argv, 1);
            if (stodcheck(argv[i + 1]) <= 0) {
                std::cerr << option << " must be more than 0, but got " << argv[i + 1] << "\n";
                std::exit(1);
            }
            output.zoom = stodcheck(argv[i + 1]);
            output.fit = false;
            i += 2;
        }
        else {
            std::cerr << "Unknown option: " << option << "\n";
            print_usage();
            std::exit(1);
        }
    }

    return output;
}

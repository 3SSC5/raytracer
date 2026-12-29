#include <fstream>
#include <iostream>
#include <vector>
#include <cmath>
#include <limits>
#include <algorithm>
#include <thread>
#include <atomic>
#include <cstdlib>

#include "ray.hpp"
#include "triangle.hpp"
#include "objLoader.hpp"
#include "bvh.hpp"
#include "sampler.hpp"
#include "camera.hpp"

struct settings {
    size_t size_x = 640;
    size_t size_y = 400;
    vec3 from = vec3(1.5, 1.5, 5.0);
    vec3 at = vec3(0.0, 0.0, 0.0);
    vec3 light = normalize(vec3(3, 4, 2));
    size_t samples = 4;
    unsigned int threads = std::thread::hardware_concurrency();
};

const int MAX_VALUE = 255;

// Colour seen along a ray, each channel from 0 to 1. L points towards the light.
vec3 ray_color(const ray& rayc, const BVH& bvh, const vec3& L) {
    hit_record record = bvh.hit(rayc);

    // Diffuse (Lambertian) shading: a surface is brightest when it faces the
    // light and gets darker with the cosine of the angle away from it.
    double brightness = std::max(0.0, dot(record.shading_normal, L));
    vec3 color(1, 1, 1);

    if (record.hit) {
        vec3 hitpoint = rayc.at(record.t) + (1e-4 * record.normal);

        if (bvh.hit(ray(hitpoint, L)).hit) {
            return 0.1 * color;
        }
        return (0.1 + 0.9 * brightness) * color;
    }

    // Nothing was hit, so show the sky. dir().y goes from -1 (down) to 1 (up);
    // squaring keeps it whiter near the horizon.
    double percentBlue = std::pow((rayc.dir().y + 1) / 2.0, 2.0);
    vec3 white(1.0, 1.0, 1.0);
    vec3 lightBlue(0.5, 0.7, 1.0);

    return ((1.0 - percentBlue) * white) + (percentBlue * lightBlue);
}

vec3 pixel_color(const std::vector<spot>& grid, const std::size_t pixel_x, const std::size_t pixel_y,
                 const double aspect, const Camera& camera, const vec3& L, const BVH& bvh, const settings& set) {
    vec3 sum;

    for (const spot& sp : grid) {
        const double x_window = ((2.0 * (pixel_x + sp.x) / set.size_x) - 1.0) * aspect;
        const double y_window = -2.0 * (pixel_y + sp.y) / set.size_y + 1.0;

        const ray casted = camera.get_ray(x_window, y_window);
        vec3 color_t = ray_color(casted, bvh, L);
        sum = sum + (color_t * MAX_VALUE);
    }

    return (1.0 / grid.size()) * sum;
}

void valid_size(int i) {
    if (i < 1) {
        printf("Sizes can't be negative\n");
        std::exit(1);
    }
}

void check(size_t i, int argc, char* argv[], size_t needed) {
    if (i + needed >= argc) {
        std::cout << argv[i] << " needs " << needed << " numbers." << "\n";
        std::exit(1);
    }
}

vec3 stov3(int i, int argc, char* argv[]) {
    check(i, argc, argv, 3);
    vec3 output(std::stod(argv[i + 1]), std::stod(argv[i + 2]), std::stod(argv[i + 3]));
    return output;
}

settings fill(int argc, char* argv[]) {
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
        else {
            printf("Erroneous inputs\n");
            std::exit(1);
        }
    }

    return output;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: ./raytracer file_name.obj output_name.ppm\n";
        return 1;
    }

    settings set = fill(argc, argv);

    std::vector<Triangle> triangles;
    triangles = load_obj(argv[1]);
    std::cout << triangles.size() << " triangles\n";

    if (triangles.size() == 0) {
        return 1;
    }

    BVH bvh(triangles);

    std::ofstream file(argv[2]);

    if (!file.is_open()) {
        std::cerr << "Error creating file\n";
        return 1;
    }

    // PPM header: plain-text format, image size, maximum channel value.
    file << "P3\n";
    file << set.size_x << " " << set.size_y << "\n";
    file << MAX_VALUE << "\n";

    // Scale x by this so pixels come out square.
    const double aspect = static_cast<double>(set.size_x) / set.size_y;
    std::vector<vec3> image(set.size_x * set.size_y);
    std::vector<spot> grid = make_spots(set.samples);

    std::atomic<int> next_row = 0;

    Camera camera(set.from, set.at);

    auto job = [&]() {
        while (true) {
            unsigned int i = next_row++;
            if (i >= set.size_y) return;
            for (std::size_t j = 0; j < set.size_x; j++) {
                image[i * set.size_x + j] = pixel_color(grid, j, i, aspect, camera, set.light, bvh, set);
            }
        }
    };

    std::vector<std::thread> workers;
    std::size_t max_workers = std::max(1u, set.threads);
    for (std::size_t i = 0; i < max_workers; i++) {
        workers.emplace_back(job);
    }

    for (std::thread& w : workers) {
        w.join();
    }

    for (int i = 0; i < set.size_y; i++) {
        for (int j = 0; j < set.size_x; j++) {
            vec3 color = image[i * set.size_x + j];
            file << static_cast<int>(color.x) << " "
            << static_cast<int>(color.y) << " " <<
            static_cast<int>(color.z) <<  " ";
        }

        file << "\n";
    }

    file.close();

    return 0;
}
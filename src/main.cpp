#include <fstream>
#include <iostream>
#include <vector>
#include <cmath>
#include <limits>
#include <algorithm>
#include <thread>
#include <atomic>

#include "ray.hpp"
#include "triangle.hpp"
#include "objLoader.hpp"
#include "bvh.hpp"
#include "sampler.hpp"

const int MAX_VALUE = 255;
const int WIDTH = 2560;
const int HEIGHT = 1600;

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
                 const double aspect, const vec3& camera, const vec3& L, const BVH& bvh) {
    vec3 sum;

    for (const spot& sp : grid) {
        const double x_window = ((2.0 * (pixel_x + sp.x) / WIDTH) - 1.0) * aspect;
        const double y_window = -2.0 * (pixel_y + sp.y) / HEIGHT + 1.0;
        const double z_window = -1.0;

        const vec3 windowPos = camera + vec3(x_window, y_window, z_window);
        const ray casted(camera, windowPos - camera);
        vec3 color_t = ray_color(casted, bvh, L);
        sum = sum + (color_t * MAX_VALUE);
    }

    return (1.0 / grid.size()) * sum;
}

int main(int argc, char* argv[]) {
    const vec3 camera(1.5, 1.5, 5);
    vec3 L = normalize(vec3(3, 4, 2));

    if (argc < 3) {
        std::cerr << "Usage: ./raytracer file_name.obj output_name.ppm\n";
        return 1;
    }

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
    file << WIDTH << " " << HEIGHT << "\n";
    file << MAX_VALUE << "\n";

    // Scale x by this so pixels come out square.
    const double aspect = static_cast<double>(WIDTH) / HEIGHT;
    std::vector<vec3> image(WIDTH * HEIGHT);
    std::vector<spot> grid = make_spots(4);

    std::atomic<int> next_row = 0;

    auto job = [&]() {
        while (true) {
            unsigned int i = next_row++;
            if (i >= HEIGHT) return;
            for (std::size_t j = 0; j < WIDTH; j++) {
                image[i * WIDTH + j] = pixel_color(grid, j, i, aspect, camera, L, bvh);
            }
        }
    };

    std::vector<std::thread> workers;
    std::size_t max_workers = std::max(1u, std::thread::hardware_concurrency());
    for (std::size_t i = 0; i < max_workers; i++) {
        workers.emplace_back(job);
    }

    for (std::thread& w : workers) {
        w.join();
    }

    for (int i = 0; i < HEIGHT; i++) {
        for (int j = 0; j < WIDTH; j++) {
            vec3 color = image[i * WIDTH + j];
            file << static_cast<int>(color.x) << " "
            << static_cast<int>(color.y) << " " <<
            static_cast<int>(color.z) <<  " ";
        }

        file << "\n";
    }

    file.close();

    return 0;
}
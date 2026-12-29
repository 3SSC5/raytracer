#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <thread>
#include <vector>

#include "aabb.hpp"
#include "bvh.hpp"
#include "camera.hpp"
#include "objLoader.hpp"
#include "ray.hpp"
#include "sampler.hpp"
#include "settings.hpp"
#include "triangle.hpp"
#include "vec3.hpp"

const int MAX_VALUE = 255;

// Colour seen along a ray, each channel from 0 to 1. L points towards the light.
vec3 ray_color(const ray& rayc, const BVH& bvh, const vec3& L) {
    hit_record record = bvh.hit(rayc);

    double brightness = std::max(0.0, dot(record.shading_normal, L));
    vec3 color(1, 1, 1);

    if (record.hit) {
        vec3 hitpoint = rayc.at(record.t) + (1e-4 * record.normal);

        if (bvh.hit(ray(hitpoint, L)).hit) {
            return 0.1 * color;
        }
        return (0.1 + 0.9 * brightness) * color;
    }

    double percentBlue = std::pow((rayc.dir().y + 1) / 2.0, 2.0);
    vec3 white(1.0, 1.0, 1.0);
    vec3 lightBlue(0.5, 0.7, 1.0);

    return ((1.0 - percentBlue) * white) + (percentBlue * lightBlue);
}

vec3 pixel_color(const std::vector<spot>& grid, const std::size_t pixel_x, const std::size_t pixel_y,
                 const double aspect, const Camera& camera, const vec3& L, const BVH& bvh, const settings& set) {
    vec3 sum;
    aabb spread;
    std::size_t start = 0;

    auto re_color = [&](const spot& sp) {
        const double x_window = ((2.0 * (pixel_x + sp.x) / set.size_x) - 1.0) * aspect;
        const double y_window = -2.0 * (pixel_y + sp.y) / set.size_y + 1.0;

        return ray_color(camera.get_ray(x_window, y_window), bvh, L);
    };

    if (grid.size() >= 4) {
        for (; start < 4; start++) {
            vec3 color_t = re_color(grid[start]);
            sum = sum + (color_t * MAX_VALUE);
            spread.grow(color_t);
        }

        vec3 distances = spread.hi - spread.lo;
        double axis = std::max({distances.x, distances.y, distances.z});

        if (axis < 0.02) {
            return (1.0 / 4.0) * sum;
        }
    }

    for (; start < grid.size(); start++) {
        vec3 color_t = re_color(grid[start]);
        sum = sum + (color_t * MAX_VALUE);
    }

    return (1.0 / grid.size()) * sum;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: ./raytracer model.obj output.ppm [options]\n"
                  << "--size W H      image size (default 640 400)\n"
                  << "--from X Y Z    camera position (default 1.5 1.5 5)\n"
                  << "--at X Y Z      point to look at (default: middle of the model)\n"
                  << "--zoom N        zoom level (default: fit the model)\n"
                  << "--light X Y Z   direction towards the light (default 3 4 2)\n"
                  << "--samples N     N x N rays per pixel (default 4)\n"
                  << "--threads N     number of threads (default: all)\n";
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

    const double aspect = static_cast<double>(set.size_x) / set.size_y;

    if (!set.at_entered) {
        set.at = 0.5 * (bvh.object().hi + bvh.object().lo);
    }

    Camera camera(set.from, set.at, set.zoom);

    if (set.fit) {
        camera.fit(bvh.object(), aspect);
    }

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
    std::vector<vec3> image(set.size_x * set.size_y);
    std::vector<spot> grid = make_spots(set.samples);

    std::atomic<int> next_row = 0;

    auto job = [&]() {
        while (true) {
            unsigned int i = next_row++;
            if (i >= set.size_y) {
                return;
            }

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

    for (std::size_t i = 0; i < set.size_y; i++) {
        for (std::size_t j = 0; j < set.size_x; j++) {
            vec3 color = image[i * set.size_x + j];
            file << static_cast<int>(color.x) << " "
                 << static_cast<int>(color.y) << " "
                 << static_cast<int>(color.z) << " ";
        }

        file << "\n";
    }

    file.close();

    return 0;
}

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <thread>
#include <vector>
#include <cstdlib>

#include "aabb.hpp"
#include "bvh.hpp"
#include "camera.hpp"
#include "objLoader.hpp"
#include "ray.hpp"
#include "sampler.hpp"
#include "settings.hpp"
#include "triangle.hpp"
#include "vec3.hpp"

// Largest value of a colour channel in the output image.
constexpr int MAX_VALUE = 255;

// Share of the light that reaches every surface, even in shadow. The rest is diffuse.
constexpr double AMBIENT = 0.1;
constexpr double DIFFUSE = 0.9;

// How far a shadow ray's start is moved off the surface.
constexpr double SHADOW_NUDGE = 1e-4;

// Above 1, so the blue builds up slowly towards the top of the sky.
constexpr double SKY_POWER = 2.0;

// Rays tried first in each pixel, and how close their colours (0 to 1) must be to stop there.
constexpr std::size_t FIRST_RAYS = 4;
constexpr double COLOR_TOLERANCE = 0.02;

double to_screen(const double channel) {
    double scale = (1.0 / MAX_VALUE) * channel;
    scale = std::pow(scale, 1.0 / 2.2);
    return scale * MAX_VALUE;
}

vec3 sky_color(const ray& rayc) {
    // The ray hit nothing, so show the sky: white low down, blue higher up.
    double percentBlue = std::pow((rayc.dir().y + 1) / 2.0, SKY_POWER);
    vec3 white(1.0, 1.0, 1.0);
    vec3 lightBlue(pow(0.5, 2.2), pow(0.7, 2.2), 1.0);

    return ((1.0 - percentBlue) * white) + (percentBlue * lightBlue);
}

// Colour seen along a ray, each channel from 0 to 1. L points towards the light.
vec3 ray_color(const ray& rayc, const BVH& bvh, const vec3& L, const vec3& floor_center, const double model_diameter) {
    hit_record record = bvh.hit(rayc);

    double brightness = AMBIENT;
    vec3 color(1, 1, 1);

    if (record.hit) {
        // Rounding can put the hit point just below the surface, where the surface
        // would shadow itself. Nudging it out along the normal prevents that.
        vec3 hitpoint = rayc.at(record.t) + (SHADOW_NUDGE * record.normal);

        double distance = length(vec3(hitpoint.x, 0.0, hitpoint.z) - vec3(floor_center.x, 0.0, floor_center.z)) - model_diameter;
        double ratio = 0.0;

        if (distance >= 0) {
            ratio = std::min(distance / (5.0 * model_diameter), 1.0);
        }

        if (!bvh.hit(ray(hitpoint, L)).hit) {
            brightness += DIFFUSE * std::max(0.0, dot(record.shading_normal, L));
        }

        // Lambertian shading: surfaces get brighter the more directly they face the
        // light. Ambient stands in for bounced light, so nothing is fully black.
        return ((1 - ratio) * brightness * color) + ratio * sky_color(rayc);
    }

    return sky_color(rayc);
}

// Average colour of a pixel, each channel from 0 to MAX_VALUE.
vec3 pixel_color(const std::vector<spot>& grid, const std::size_t pixel_x, const std::size_t pixel_y,
                 const double aspect, const Camera& camera, const vec3& L, const BVH& bvh, const settings& set,
                 const vec3& floor_center, const double model_diameter) {
    vec3 sum;
    aabb spread;
    std::size_t start = 0;

    // Traces a ray through one spot in the pixel. y is flipped because rows count
    // down from the top of the image, but the camera's y points up.
    auto spot_color = [&](const spot& sp) {
        const double x_window = ((2.0 * (pixel_x + sp.x) / set.size_x) - 1.0) * aspect;
        const double y_window = -2.0 * (pixel_y + sp.y) / set.size_y + 1.0;

        return ray_color(camera.get_ray(x_window, y_window), bvh, L, floor_center, model_diameter);
    };

    // If the first few rays nearly agree, the pixel is probably plain, so more rays
    // would cost time without changing it much. Otherwise, carry on with the rest.
    if (grid.size() >= FIRST_RAYS) {
        for (; start < FIRST_RAYS; start++) {
            vec3 color_t = spot_color(grid[start]);
            sum = sum + (color_t * MAX_VALUE);
            spread.grow(color_t);
        }

        vec3 distances = spread.hi - spread.lo;
        double biggest_gap = std::max({distances.x, distances.y, distances.z});

        if (biggest_gap < COLOR_TOLERANCE) {
            return (1.0 / FIRST_RAYS) * sum;
        }
    }

    for (; start < grid.size(); start++) {
        vec3 color_t = spot_color(grid[start]);
        sum = sum + (color_t * MAX_VALUE);
    }

    return (1.0 / grid.size()) * sum;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        print_usage();
        return 1;
    }

    settings set = parse_settings(argc, argv);

    std::vector<Triangle> triangles;
    triangles = load_obj(argv[1]);
    std::cout << triangles.size() << " triangles\n";

    if (triangles.size() == 0) {
        return 1;
    }

    aabb model_box;

    for (const Triangle& tri : triangles) {
        model_box.grow(tri.box());
    }

    double model_diameter = std::max((model_box.hi - model_box.lo).x, (model_box.hi - model_box.lo).z);

    double FLOOR_SIZE = 10.0 * model_diameter;

    // Scale x by this so pixels come out square.
    const double aspect = static_cast<double>(set.size_x) / set.size_y;

    if (!set.at_entered) {
        set.at = 0.5 * (model_box.hi + model_box.lo);
    }

    if (set.at.x == set.from.x && set.at.y == set.from.y && set.at.z == set.from.z) {
        std::cerr << "--at cannot be the same as --from.\n";
        return 1;
    }

    Camera camera(set.from, set.at, set.zoom);

    if (set.fit) {
        camera.fit(model_box, aspect);
    }

    vec3 floor_center(0.5 * (model_box.hi.x + model_box.lo.x), model_box.lo.y, 0.5 * (model_box.hi.z + model_box.lo.z));

    triangles.emplace_back(floor_center + vec3(-1 * FLOOR_SIZE, 0.0, -1 * FLOOR_SIZE),
                            floor_center + vec3(-1 * FLOOR_SIZE, 0.0, FLOOR_SIZE),
                            floor_center + vec3(FLOOR_SIZE, 0, FLOOR_SIZE));

    triangles.emplace_back(floor_center + vec3(FLOOR_SIZE, 0.0, FLOOR_SIZE),
                        floor_center + vec3(FLOOR_SIZE, 0.0, -1 * FLOOR_SIZE),
                        floor_center + vec3(-1 * FLOOR_SIZE, 0.0, -1 * FLOOR_SIZE));

    BVH bvh(triangles);

    std::ofstream file(argv[2]);

    if (!file.is_open()) {
        std::cerr << "Could not create " << argv[2] << "\n";
        return 1;
    }

    // PPM header: plain-text format, image size, maximum channel value.
    file << "P3\n";
    file << set.size_x << " " << set.size_y << "\n";
    file << MAX_VALUE << "\n";

    std::vector<vec3> image(set.size_x * set.size_y);
    std::vector<spot> grid = make_spots(set.samples);

    // Each thread takes the next row from this counter when it finishes one, so none
    // sit idle while others do harder rows. It is atomic so no row is taken twice.
    std::atomic<int> next_row = 0;

    // Threads never write to the same pixel, so the image needs no lock.
    auto job = [&]() {
        while (true) {
            unsigned int i = next_row++;
            if (i >= set.size_y) {
                return;
            }

            for (std::size_t j = 0; j < set.size_x; j++) {
                image[i * set.size_x + j] = pixel_color(grid, j, i, aspect, camera, set.light, bvh, set, floor_center, model_diameter);
            }
        }
    };

    std::vector<std::thread> workers;

    // The default thread count is 0 if the system can't tell how many cores it has.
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
            file << static_cast<int>(to_screen(color.x)) << " "
                 << static_cast<int>(to_screen(color.y)) << " "
                 << static_cast<int>(to_screen(color.z)) << " ";
        }

        file << "\n";
    }

    file.close();

    return 0;
}

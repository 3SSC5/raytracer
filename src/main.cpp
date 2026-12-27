#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <limits>
#include <vector>

#include "ray.hpp"
#include "triangle.hpp"
#include "objLoader.hpp"

const int MAX_VALUE = 255;
const int WIDTH = 640;
const int HEIGHT = 400;

// Returns the hit closest to the ray's origin, or a record with hit == false.
hit_record closest_hit(const ray& rayc, const std::vector<Triangle>& triangles) {
    const double EPSILON = 1e-9;

    hit_record record;
    record.t = std::numeric_limits<double>::max();

    for (const Triangle& tri : triangles) {
        hit_record temp = tri.hit(rayc);

        if (!temp.hit) {
            continue;
        }

        // When two triangles are hit at the same distance (the ray lands on a
        // shared edge), keep the one that faces the ray more directly, so the
        // result doesn't depend on the order of the triangles.
        bool closer = temp.t < record.t - EPSILON;
        bool tied = std::fabs(temp.t - record.t) <= EPSILON;
        bool facesMore = dot(temp.normal, rayc.dir()) < dot(record.normal, rayc.dir()) - EPSILON;

        if (closer || (tied && facesMore)) {
            record = temp;
        }
    }

    return record;
}

// Background colour: fades from white at the horizon to light blue overhead.
vec3 sky_color(const ray& rayc) {
    double percentBlue = std::pow((rayc.dir().y + 1) / 2.0, 2.0);
    vec3 white(1.0, 1.0, 1.0);
    vec3 lightBlue(0.5, 0.7, 1.0);

    return ((1.0 - percentBlue) * white) + (percentBlue * lightBlue);
}

// Colour seen along a ray, with each channel from 0 to 1.
// L is the unit direction towards the light.
vec3 ray_color(const ray& rayc, const std::vector<Triangle>& triangles, const vec3& L) {
    hit_record record = closest_hit(rayc, triangles);

    if (!record.hit) {
        return sky_color(rayc);
    }

    // Diffuse (Lambertian) shading.
    double brightness = std::max(0.0, dot(record.normal, L));
    vec3 surfaceColor(1, 1, 1);

    return brightness * surfaceColor;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: ./raytracer file_name.obj output_name.ppm\n";
        return 1;
    }

    std::vector<Triangle> triangles = load_obj(argv[1]);
    std::cout << triangles.size() << " triangles\n";

    if (triangles.empty()) {
        return 1;
    }

    std::ofstream file(argv[2]);

    if (!file.is_open()) {
        std::cerr << "Error creating file\n";
        return 1;
    }

    const vec3 camera(1.5, 1.5, 5);
    const vec3 L = normalize(vec3(1, 2, 3));

    // PPM header: plain-text format, image size, maximum channel value.
    file << "P3\n";
    file << WIDTH << " " << HEIGHT << "\n";
    file << MAX_VALUE << "\n";

    const double aspect = static_cast<double>(WIDTH) / HEIGHT;

    for (int i = 0; i < HEIGHT; i++) {
        for (int j = 0; j < WIDTH; j++) {
            // Centre of pixel (i, j) on a window one unit in front of the
            // camera. x runs from -aspect to aspect, y from 1 (top) to -1.
            const double x_window = ((2.0 * (j + 0.5) / WIDTH) - 1.0) * aspect;
            const double y_window = 1.0 - (2.0 * (i + 0.5) / HEIGHT);
            const double z_window = -1.0;

            const vec3 windowPos = camera + vec3(x_window, y_window, z_window);
            const ray casted(camera, windowPos - camera);

            vec3 color = ray_color(casted, triangles, L) * MAX_VALUE;

            file << static_cast<int>(color.x) << " "
                 << static_cast<int>(color.y) << " "
                 << static_cast<int>(color.z) << " ";
        }

        file << "\n";
    }

    return 0;
}

#include <fstream>
#include <iostream>
#include <vector>
#include <cmath>
#include <limits>
#include <algorithm>

#include "ray.hpp"
#include "triangle.hpp"
#include "objLoader.hpp"

#define MAX_VALUE 255
#define WIDTH 640
#define HEIGHT 400

vec3 ray_color(const ray& rayc, const std::vector<Triangle>& triangles, const vec3& L) {
    hit_record record;
    record.t = std::numeric_limits<double>::max();

    for (const Triangle& tri : triangles) {
        hit_record temp = tri.hit(rayc);

        const double eps = 1e-9;

        if (temp.hit) {
            bool closer = temp.t < record.t - eps;
            bool tied = std::fabs(temp.t - record.t) <= eps;
            bool facesMore = dot(temp.normal, rayc.dir()) < dot(record.normal, rayc.dir()) - eps;

            if (closer || (tied && facesMore)) {
                record = temp;
            }
        }
    }

    double brightness = std::max(0.0, dot(record.normal, L));
    vec3 color(1, 1, 1);

    if (record.hit) {
        return brightness * color;
    }

    double percentBlue = std::pow((rayc.dir().y + 1) / 2.0, 2.0);
    vec3 white(1.0, 1.0, 1.0);
    vec3 lightBlue(0.5, 0.7, 1.0);

    return ((1.0 - percentBlue) * white) + (percentBlue * lightBlue);
}

int main(int argc, char* argv[]) {
    const vec3 camera(1.5, 1.5, 5);
    vec3 L = normalize(vec3(1, 2, 3));

    if (argc < 3) {
        printf("Usage: ./raytracer file_name.obj output_name.ppm\n");
        return 1;
    }

    std::vector<Triangle> triangles;
    triangles = load_obj(argv[1]);
    std::cout << triangles.size() << " triangles\n";

    if (triangles.size() == 0) {
        return 1;
    }

    std::ofstream file(argv[2]);

    if (!file.is_open()) {
        std::cout << "Error creating file\n";
        return 1;
    }

    file << "P3\n";
    file << WIDTH << " " << HEIGHT << "\n";
    file << MAX_VALUE << "\n";

    const double aspect = static_cast<double>(WIDTH) / HEIGHT;

    for (int i = 0; i < HEIGHT; i++) {
        for (int j = 0; j < WIDTH; j++) {
            const double x_window = ((2.0 * (j + 0.5) / WIDTH) - 1.0) * aspect;
            const double y_window = -2.0 * (i + 0.5) / HEIGHT + 1.0;
            const double z_window = -1.0;

            const vec3 windowPos = camera + vec3(x_window, y_window, z_window);
            const ray casted(camera, windowPos - camera);
            vec3 color = ray_color(casted, triangles, L);
            color = color * MAX_VALUE;

            file << static_cast<int>(color.x) << " "
                 << static_cast<int>(color.y) << " "
                 << static_cast<int>(color.z) << " ";
        }

        file << "\n";
    }

    file.close();

    return 0;
}

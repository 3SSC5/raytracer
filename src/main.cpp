#include <fstream>
#include <iostream>
#include <vector>
#include <cmath>
#include <limits>
#include <algorithm>

#include "ray.hpp"
#include "triangle.hpp"

#define MAX_VALUE 255
#define WIDTH 256
#define HEIGHT 256

vec3 ray_color(const ray& rayc, const std::vector<Triangle>& triangles, vec3& L) {
    hit_record record;
    record.t = std::numeric_limits<double>::max();

    for (const Triangle& tri : triangles ) {
        hit_record temp = tri.hit(rayc);

        if (temp.hit && temp.t < record.t) {
            record = temp;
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

int main() {
    const vec3 camera(0,0,0);
    vec3 A1(-1, -1, -3);
    vec3 B1(1, -1, -3);
    vec3 C1(0, 1, -3);

    Triangle triangle1(A1, B1, C1);
    std::vector<Triangle> triangles;

    vec3 L = normalize(vec3(1, 1, 2));

    triangles.push_back(Triangle(vec3(-1, -1, -4), vec3(0, -1, -3), vec3(0, 1, -3)));
    triangles.push_back(Triangle(vec3(0, -1, -3), vec3(1, -1, -4), vec3(0, 1, -3)));
    
    std::ofstream file("sky.ppm");
    
    if(!file.is_open()) {
        std::cout << "Error creating file";
        return 1;
    }

    file << "P3\n";
    file << WIDTH << " " << HEIGHT << "\n";
    file << MAX_VALUE << "\n";

    for (int i = 0; i < HEIGHT; i++) {
        for (int j = 0; j < WIDTH; j++) {
            const double aspect = static_cast<double>(WIDTH) / HEIGHT;
            const double x_window = ((2.0 * j / WIDTH) - 1.0) * aspect;
            const double y_window = -2.0 * i / HEIGHT + 1.0;
            const double z_window = -1.0;


            const vec3 windowPos(x_window, y_window, z_window);
            const ray casted(camera, windowPos - camera);
            vec3 color = ray_color(casted, triangles, L);
            color = color * MAX_VALUE;

            file << static_cast<int>(color.x) << " " << static_cast<int>(color.y) << " " << static_cast<int>(color.z) << " ";
        }

        file << "\n";
    }

    file.close();

    return 0;
}
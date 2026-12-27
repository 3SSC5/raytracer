#pragma once

#include "triangle.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// Reads the vertices ("v") and faces ("f") of an OBJ file and returns the
// faces as triangles. Every other kind of line is ignored.
inline std::vector<Triangle> load_obj(const std::string& file_name) {
    std::vector<Triangle> output;
    std::vector<vec3> vertices;

    std::ifstream file(file_name);

    if (!file.is_open()) {
        std::cerr << "Could not open " << file_name << "\n";
        return output;
    }

    std::string line;

    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string type;
        iss >> type;

        if (type == "v") {
            double x, y, z;
            iss >> x >> y >> z;
            vertices.push_back(vec3(x, y, z));
        }
        else if (type == "f") {
            // Each corner looks like "v", "v/vt" or "v/vt/vn". std::stoi
            // stops at the first '/', so this reads only the vertex index.
            std::vector<int> shape;
            std::string point;

            while (iss >> point) {
                shape.push_back(std::stoi(point));
            }

            // Split a face with n corners into a fan of n - 2 triangles,
            // all sharing the first corner. OBJ indices start at 1.
            for (std::size_t i = 1; i + 1 < shape.size(); i++) {
                output.emplace_back(
                    vertices[shape[0] - 1],
                    vertices[shape[i] - 1],
                    vertices[shape[i + 1] - 1]);
            }
        }
    }

    return output;
}

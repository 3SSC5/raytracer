#pragma once

#include "triangle.hpp"

#include <fstream>
#include <vector>
#include <sstream>
#include <iostream>
#include <string>

// Reads the vertices ("v") and faces ("f") of an OBJ file as triangles.
// Other line types are ignored. Returns an empty list if the file can't be opened.
inline std::vector<Triangle> load_obj(const std::string& file_name) {
    std::ifstream file(file_name);
    std::string line;
    std::vector<Triangle> output;
    std::vector<vec3> vertices;

    if (!file.is_open()) {
        std::cerr << "Could not open " << file_name << "\n";
        return output;
    }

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
            std::vector<int> shape;
            std::string point;

            // A corner can be written "v", "v/vt" or "v/vt/vn". std::stoi stops
            // at the first '/', so this keeps just the vertex index.
            while (iss >> point) {
                shape.push_back(std::stoi(point));
            }

            // Split a face with n corners into a fan of n - 2 triangles that
            // share the first corner. OBJ indices start at 1, hence the - 1.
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

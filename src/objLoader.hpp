#pragma once

#include <cstddef>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "triangle.hpp"
#include "vec3.hpp"

// Reads the vertices ("v"), normals ("vn") and faces ("f") of an OBJ file as triangles.
// Other line types are ignored. Returns an empty list if the file can't be opened.
inline std::vector<Triangle> load_obj(const std::string& file_name) {
    std::ifstream file(file_name);
    std::string line;
    std::vector<Triangle> output;
    std::vector<vec3> vertices;
    std::vector<vec3> normals;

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
        else if (type == "vn") {
            double x, y, z;
            iss >> x >> y >> z;
            normals.push_back(vec3(x, y, z));
        }
        else if (type == "f") {
            std::vector<int> shape;
            std::vector<int> c_normals;
            std::string point;

            // A corner can be written "v", "v/vt", "v//vn" or "v/vt/vn". std::stoi
            // stops at the first '/', which gives the vertex. Two slashes mean there
            // is also a normal, after the last one.
            while (iss >> point) {
                shape.push_back(std::stoi(point));
                if (point.rfind('/') != point.find('/')) {
                    c_normals.push_back(std::stoi(point.substr(point.rfind('/') + 1)));
                }
            }

            // Split a face with n corners into a fan of n - 2 triangles that
            // share the first corner. OBJ indices start at 1, hence the - 1. The
            // normals are only used if every corner has one.
            if (c_normals.size() == shape.size()) {
                for (std::size_t i = 1; i + 1 < shape.size(); i++) {
                    output.emplace_back(
                        vertices[shape[0] - 1],
                        normals[c_normals[0] - 1],
                        vertices[shape[i] - 1],
                        normals[c_normals[i] - 1],
                        vertices[shape[i + 1] - 1],
                        normals[c_normals[i + 1] - 1]);
                }
            }
            else {
                for (std::size_t i = 1; i + 1 < shape.size(); i++) {
                    output.emplace_back(
                        vertices[shape[0] - 1],
                        vertices[shape[i] - 1],
                        vertices[shape[i + 1] - 1]);
                }
            }
        }
    }

    return output;
}

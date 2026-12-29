#pragma once

#include <cmath>

// A 3D vector. Used for points, directions and RGB colours (x, y, z = r, g, b).
class vec3 {
    public:
        double x;
        double y;
        double z;

        vec3() : x {0}, y {0}, z {0} {}

        vec3(double x_t, double y_t, double z_t) : x {x_t}, y {y_t}, z {z_t} {}
};

inline vec3 operator+(const vec3& v1, const vec3& v2) {
    return vec3(v1.x + v2.x, v1.y + v2.y, v1.z + v2.z);
}

inline vec3 operator-(const vec3& v1, const vec3& v2) {
    return vec3(v1.x - v2.x, v1.y - v2.y, v1.z - v2.z);
}

// Points at right angles to both vectors. Its length is twice the area of the
// triangle they form, or zero if they are parallel.
inline vec3 cross(const vec3& v1, const vec3& v2) {
    return vec3(
        (v1.y * v2.z) - (v1.z * v2.y),
        (v1.z * v2.x) - (v1.x * v2.z),
        (v1.x * v2.y) - (v1.y * v2.x));
}

inline vec3 operator*(const double k, const vec3& v) {
    return vec3(k * v.x, k * v.y, k * v.z);
}

inline vec3 operator*(const vec3& v, const double k) {
    return vec3(v.x * k, v.y * k, v.z * k);
}

// For unit vectors, this is the cosine of the angle between them.
inline double dot(const vec3& v1, const vec3& v2) {
    return (v1.x * v2.x) + (v1.y * v2.y) + (v1.z * v2.z);
}

inline double length(const vec3& v) {
    return std::sqrt(dot(v, v));
}

// Same direction with length 1. A zero vector has no direction and gives NaNs.
inline vec3 normalize(const vec3& v) {
    double l = length(v);
    return vec3(v.x / l, v.y / l, v.z / l);
}

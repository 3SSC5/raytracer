#pragma once

#include "vec3.hpp"
#include "ray.hpp"

// Result of testing a ray against a triangle.
struct hit_record {
    bool hit = false;
    double t = 0.0;  // distance along the ray to the hit point
    vec3 normal;     // unit normal of the triangle that was hit
    double u = 0.0;  // barycentric weight of corner B
    double w = 0.0;  // barycentric weight of corner C
};

class Triangle {
    public:
        Triangle(const vec3& a, const vec3& b, const vec3& c) : A {a}, B {b}, C {c} {}

        hit_record hit(const ray& casted) const {
            const double EPSILON = 1e-9;

            hit_record output;
            vec3 e1 = B - A;
            vec3 e2 = C - A;
            vec3 N = cross(e1, e2);

            // Backface culling: skip triangles that face away from the ray
            // (or are edge-on to it).
            if (dot(N, casted.dir()) > -EPSILON) {
                return output;
            }

            // Where the ray meets the triangle's plane.
            output.t = dot(A - casted.origin, N) / dot(casted.dir(), N);

            if (output.t < EPSILON) {
                return output;  // plane is behind the camera
            }

            // Barycentric coordinates of the hit point. It is inside the
            // triangle only if all three weights (u, w, 1 - u - w) are >= 0.
            vec3 P = casted.at(output.t);

            output.u = dot(cross(P - A, e2), N) / dot(N, N);
            output.w = dot(cross(e1, P - A), N) / dot(N, N);

            bool outside = output.u < -EPSILON
                        || output.w < -EPSILON
                        || output.u + output.w > 1.0 + EPSILON;

            if (outside) {
                return output;
            }

            output.normal = normalize(N);
            output.hit = true;

            return output;
        }

    private:
        vec3 A;
        vec3 B;
        vec3 C;
};

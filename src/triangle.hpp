#pragma once

#include "vec3.hpp"
#include "ray.hpp"
#include <cmath>

struct hit_record {
    bool hit = false;
    double t = 0.0;
    vec3 normal;
    double u = 0.0;
    double w = 0.0;
};

class Triangle {
    private:
        vec3 A;
        vec3 B;
        vec3 C;

    public:
        Triangle(const vec3& a, const vec3& b, const vec3& c) : A {a}, B {b}, C {c} {}

        hit_record hit(const ray& casted) const {
            hit_record output;
            vec3 e1 = B - A;
            vec3 e2 = C - A;
            vec3 N = cross(e1, e2);

            if (dot(N, casted.dir()) > -1e-9) {
                return output;
            }

            output.t = dot(A - casted.origin, N) / dot(casted.dir(), N);

            if (output.t < 1e-9) {
                return output;
            }

            vec3 P = casted.at(output.t);

            output.u = dot(cross(P - A, e2), N) / dot(N, N);
            output.w = dot(cross(e1, P - A), N) / dot(N, N);

            if (output.u < -1e-9 || output.w < -1e-9 || output.u + output.w > 1.0 + 1e-9) {
                return output;
            }

            output.normal = normalize(N);
            output.hit = true;

            return output;
        }
};

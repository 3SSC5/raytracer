#pragma once

#include "aabb.hpp"
#include "ray.hpp"
#include "vec3.hpp"

// What a ray hit, if anything.
struct hit_record {
    bool hit = false;
    double t = 0.0;         // distance along the ray
    vec3 normal;            // unit normal of the flat triangle
    double u = 0.0;         // barycentric weight of corner B
    double w = 0.0;         // barycentric weight of corner C
    vec3 shading_normal;    // blend of the corner normals, used for lighting
};

// A triangle with corners A, B, C. Corners listed counter-clockwise (as seen
// from the front) give a normal that points out of the front face.
class Triangle {
    private:
        // Allows for rounding in the checks below.
        static constexpr double EPSILON = 1e-9;

        vec3 A;
        vec3 normalA;
        vec3 B;
        vec3 normalB;
        vec3 C;
        vec3 normalC;

    public:
        // Without corner normals, every corner uses the flat one, so shading is flat too.
        Triangle(const vec3& a, const vec3& b, const vec3& c) : A {a}, B {b}, C {c} {
            normalA = normalB = normalC = normalize(cross(b - a, c - a));
        }

        // With corner normals, shading blends between them so the surface looks curved.
        Triangle(const vec3& a, const vec3& an,
                 const vec3& b, const vec3& bn,
                 const vec3& c, const vec3& cn)
            : A {a}, normalA {normalize(an)},
              B {b}, normalB {normalize(bn)},
              C {c}, normalC {normalize(cn)} {}

        // Tests the ray against the triangle. Only hits on the front face count.
        hit_record hit(const ray& casted) const {
            hit_record output;
            vec3 e1 = B - A;
            vec3 e2 = C - A;
            vec3 N = cross(e1, e2);

            // Backface culling: if the ray isn't heading against the normal, it is
            // hitting the back face or running parallel to the plane. Skipping that
            // also avoids dividing by a value near zero below.
            if (dot(N, casted.dir()) > -EPSILON) {
                return output;
            }

            // Every point X on the plane has (X - A) . N = 0. Putting the ray
            // X = O + tD into that and solving gives t = ((A - O) . N) / (D . N).
            output.t = dot(A - casted.origin, N) / dot(casted.dir(), N);

            // The plane is behind the ray's origin (or the origin is on it).
            if (output.t < EPSILON) {
                return output;
            }

            vec3 P = casted.at(output.t);

            // Barycentric weights: P = A + u * e1 + w * e2. Each cross product is
            // a sub-triangle's area times its normal, so dividing by N . N gives
            // that area as a share of the whole triangle.
            output.u = dot(cross(P - A, e2), N) / dot(N, N);
            output.w = dot(cross(e1, P - A), N) / dot(N, N);

            // P is inside when u, w and 1 - u - w are all non-negative. The small
            // tolerance lets points exactly on an edge count, so there are no
            // cracks between neighbouring triangles.
            if (output.u < -EPSILON || output.w < -EPSILON || output.u + output.w > 1.0 + EPSILON) {
                return output;
            }

            output.normal = normalize(N);
            output.shading_normal = normalize(
                (1 - output.u - output.w) * normalA + output.u * normalB + output.w * normalC);
            output.hit = true;

            return output;
        }

        // Smallest box around the triangle.
        aabb box() const {
            aabb output;
            output.grow(A);
            output.grow(B);
            output.grow(C);

            return output;
        }

        // Average of the corners. The BVH sorts triangles by this.
        vec3 center() const {
            return (1.0 / 3.0) * (A + B + C);
        }
};

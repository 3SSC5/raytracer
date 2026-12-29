#pragma once

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

#include "aabb.hpp"
#include "ray.hpp"
#include "vec3.hpp"

class Camera {
    private:
        // How much of the image a fitted model can fill, leaving a small border.
        static constexpr double FIT_MARGIN = 0.9;

        vec3 position;
        vec3 forward;
        vec3 right;
        vec3 up;
        double zoom;

    public:
        Camera(const vec3& pos, const vec3& target, const double z)
            : position {pos},
              forward {normalize(target - pos)},
              right {normalize(cross(forward, vec3(0.0, 1.0, 0.0)))},
              up {cross(right, forward)},
              zoom {z} {}

        ray get_ray(double x, double y) const {
            return ray(position, forward + ((1.0 / zoom) * x * right) + ((1.0 / zoom) * y * up));
        }

        void fit(const aabb& box, const double aspect) {
            double max_x = 0;
            double max_y = 0;

            for (double cx : {box.lo.x, box.hi.x}) {
                for (double cy : {box.lo.y, box.hi.y}) {
                    for (double cz : {box.lo.z, box.hi.z}) {
                        vec3 corner(cx, cy, cz);

                        vec3 v = corner - position;
                        double depth = dot(v, forward);

                        if (depth <= 0.0) {
                            std::cerr << "Can't fit the model: part of it is level with or behind the camera. "
                                      << "Move the camera with --from, or set --zoom\n";
                            std::exit(1);
                        }

                        max_x = std::max(max_x, std::fabs(dot(v, right)) / depth);
                        max_y = std::max(max_y, std::fabs(dot(v, up)) / depth);
                    }
                }
            }

            zoom = FIT_MARGIN * std::min(aspect / max_x, 1 / max_y);
        }
};

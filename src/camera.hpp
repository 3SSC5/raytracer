#pragma once

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

#include "aabb.hpp"
#include "ray.hpp"
#include "vec3.hpp"

// Turns positions on the image into rays. y runs from -1 to 1 up the image, and x
// from -aspect to aspect across it.
class Camera {
    private:
        // How much of the image a fitted model can fill, leaving a small border.
        static constexpr double FIT_MARGIN = 0.9;

        vec3 position;
        vec3 forward;
        vec3 right;
        vec3 up;
        double zoom;

        static vec3 choose_up(const vec3& forward) {
            if (std::fabs(forward.y) > 0.999) {
                return vec3(0, 0, -1);
            }

            return vec3(0, 1, 0);
        }
    public:
        // Builds three directions at right angles: forward, right and up. Right comes from
        // crossing forward with the world's up (0, 1, 0). Looking straight up or down makes
        // those two parallel, so the cross product is zero and has no direction to use.
        Camera(const vec3& pos, const vec3& target, const double z)
            : position {pos},
              forward {normalize(target - pos)},
              right {normalize(cross(forward, choose_up(forward)))},
              up {cross(right, forward)},
              zoom {z} {}

        // Ray through a point on the image. A higher zoom bends rays less, so less is seen.
        ray get_ray(double x, double y) const {
            return ray(position, forward + ((1.0 / zoom) * x * right) + ((1.0 / zoom) * y * up));
        }

        // Sets the zoom so the whole box is in view.
        void fit(const aabb& box, const double aspect) {
            double max_x = 0;
            double max_y = 0;

            for (double cx : {box.lo.x, box.hi.x}) {
                for (double cy : {box.lo.y, box.hi.y}) {
                    for (double cz : {box.lo.z, box.hi.z}) {
                        vec3 corner(cx, cy, cz);

                        // Dividing by depth gives where the corner lands on the image at zoom 1,
                        // as things twice as far away look half the size.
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

            // Zoom scales those positions, so edge / position is the zoom that puts the
            // furthest corner exactly on the edge. Use the smaller one so both ways fit.
            zoom = FIT_MARGIN * std::min(aspect / max_x, 1 / max_y);
        }
};

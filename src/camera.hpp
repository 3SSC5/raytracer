#pragma once

#include "vec3.hpp"
#include "ray.hpp"

class Camera {
    private:
        vec3 position;
        vec3 forward;
        vec3 right;
        vec3 up;
        double zoom;

    public:
        Camera (const vec3& pos, const vec3& target, const double z): position {pos}, forward {normalize(target - pos)}, 
            right {normalize(cross(forward, vec3(0.0, 1.0, 0.0)))}, up {cross(right, forward)}, zoom {z} {}

        ray get_ray(double x, double y) const {
            return ray(position, forward + ((1.0 / zoom) * x * right) + ((1.0 / zoom) * y * up));
        }
};